/* bsp_capture.c — parse BPF (macOS) device output into logical packets.
 *
 * A BPF fd does not hand you a byte stream of packets: it writes a sequence
 * of *records*. Each record is:
 *
 *     +----------------+---------------------------+
 *     | BpfHdr (fixed) | bh_caplen bytes of packet |
 *     +----------------+---------------------------+
 *
 * so "parse the read loop into a logical struct" means walking those
 * records, decoding each header, and handing the payload to the engine.
 */

#include "main.h"
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <net/bpf.h> /* BIOCSETD/BIOCSETF, struct bpf_program/insn.
                        * If your SDK lacks it, try <sys/bpf.h>. */
#endif

/* Find the first free BSP device and open it. */
static int bspOpenFirstFree(BspSource *src) {
  for (int i = 0; i < BSP_MAX; i++) {
    snprintf(src->path, sizeof src->path, BSP_PATH_FMT, i);
    int fd = open(src->path, O_RDONLY);
    if (fd < 0)
      continue;
    src->fd = fd;
    return fd;
  }
  return -1;
}

/* Same alignment libpcap applies on Darwin (4 bytes). Adjust if your
 * driver pads records differently — the header is already a multiple of
 * this, so records stay contiguous. */
/* ------------------------------------------------------------------ */
/* macOS BPF wants the device configured before the first read:        */
/* pick a datalink and install a filter program. Without these,        */
/* read() can come back -1 / EINVAL. (libpcap's pcap-bpf.c does the    */
/* same two ioctls.)                                                   */
/* ------------------------------------------------------------------ */
static int bspConfigure(int fd) {
  int dlt = 1; /* DLT_EN10MB: Ethernet */
  if (ioctl(fd, BIOCSETD, &dlt) < 0) {
    fprintf(stderr, "bsp: BIOCSETD: %s\n", strerror(errno));
    return -1;
  }

  /* Minimal filter: one statement, "return the whole packet". */
  struct bpf_insn insn = {.code = BPF_RET | BPF_K, .k = 0xffffffffu};
  struct bpf_program prog = {.bf_len = 1, .bf_insns = &insn};
  if (ioctl(fd, BIOCSETF, &prog) < 0) {
    fprintf(stderr, "bsp: BIOCSETF: %s\n", strerror(errno));
    return -1;
  }
  return 0;
}

#define BPF_WORDALIGN(x) (((x) + 3) & ~(size_t)3)

/* The sink gets the packet plus whatever context the engine needs
 * (e.g. the NetworkInfo it was scanning). */
typedef void (*PacketSink)(const Packet *, void *ctx);

/* ------------------------------------------------------------------ */
/* The read loop, parsed.                                              */
/*                                                                     */
/* - Handles records split across reads: whatever tail is left over    */
/*   is memmove'd to the front of the buffer and parsed next round.    */
/* - read() errors: EINTR retries, anything else ends the pump.        */
/* - read() == 0 means the device closed.                              */
/* ------------------------------------------------------------------ */
static int bspPump(int fd, PacketSink sink, void *ctx) {
  static uint8_t buf[BUFFER_SIZE];
  size_t have = 0; /* valid bytes currently in buf */

  for (;;) {
    ssize_t n = read(fd, buf + have, sizeof buf - have);
    if (n < 0) {
      if (errno == EINTR)
        continue;
      return -1;
    }
    if (n == 0)
      return 0; /* device closed */
    have += (size_t)n;

    size_t off = 0;
    while (off + sizeof(BpfHdr) <= have) {
      const BpfHdr *h = (const BpfHdr *)(buf + off);

      if (h->bh_hdrlen != sizeof(BpfHdr)) { /* unexpected layout */
        fprintf(stderr, "bsp: bad hdrlen %u, dropping buffer\n", h->bh_hdrlen);
        break;
      }

      size_t rec = (size_t)h->bh_hdrlen + h->bh_caplen;
      if (off + rec > have)
        break; /* packet spans this read — keep the tail */

      Packet p = {
          .ts_sec = (int64_t)h->bh_tstamp.tv_sec,
          .ts_usec = h->bh_tstamp.tv_usec,
          .caplen = h->bh_caplen,
          .wirelen = h->bh_datalen,
          .bytes = buf + off + h->bh_hdrlen,
      };
      sink(&p, ctx);

      off += BPF_WORDALIGN(rec);
    }

    /* Keep any unparsed tail for the next read. */
    if (off < have)
      memmove(buf, buf + off, have - off);
    have -= off;
  }
}

/* ------------------------------------------------------------------ */

/* Example sink: decode the Ethernet header that follows the BPF record
 * (DLT_EN10MB). Swap in your own DLT decoder. `ctx` is whatever
 * runEngineOnNetwork passed — here, the NetworkInfo. */
static void handlePacket(const Packet *p, void *ctx) {
  NetworkInfo *net = (NetworkInfo *)ctx;
  (void)net;
  printf("pkt ts=%lld.%06lld cap=%u wire=%u\n", (long long)p->ts_sec,
         (long long)p->ts_usec, p->caplen, p->wirelen);
  /* const uint8_t *eth = p->bytes; ... */
}

void runEngineOnNetwork(NetworkInfo *network) {
  printf("Running Passive Scanning on selected Network\n");

  /* 1. Grab the first free BSP device. */
  BspSource src = {.fd = -1};
  int fd = bspOpenFirstFree(&src);
  if (fd < 0) {
    fprintf(stderr, "no free BSP device\n");
    return;
  }
  printf("BSP: %s (fd %d)\n", src.path, fd);

  /* Configure before reading, or read() gives -1/EINVAL on macOS. */
  if (bspConfigure(fd) < 0) {
    close(fd);
    return;
  }

  /* 2. Pump: read -> parse records -> handlePacket, until the device
   *    closes or a read error. Blocks while packets flow; returns on
   *    EOF/error. The NetworkInfo travels as the sink's context. */
  int rc = bspPump(fd, handlePacket, network);
  if (rc < 0)
    perror("bsp read");

  /* 3. Always release the device. */
  close(fd);
}
