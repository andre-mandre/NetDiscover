#include "main.h"
#include <stdio.h>
#include <string.h>

typedef struct {
  struct timeval bh_tstamp; /* capture time */
  uint32_t bh_caplen;       /* bytes captured (<= wirelen) */
  uint32_t bh_datalen;      /* bytes on the wire */
  uint16_t bh_hdrlen;       /* == sizeof(BpfHdr) */
} BpfHdr;

/* the logical packet the engine works on */
typedef struct {
  int64_t ts_sec, ts_usec;
  uint32_t caplen; /* bytes valid in `bytes` */
  uint32_t wirelen;
  const uint8_t *bytes; /* points into the read buffer */
} Packet;

char *concat(const char *s1, const char *s2) {
  char *result =
      malloc(strlen(s1) + strlen(s2) + 1); // +1 for the null-terminator
  // in real code you would check for errors in malloc here
  strcpy(result, s1);
  strcat(result, s2);
  return result;
}

char *create_bsp(int i) {
  char *buf = "/dev/bpf";
  char *num = ft_itoa(i);
  return concat(buf, num);
}

static int bspPump(int fd, PacketSink sink) {
  static uint8_t buf[BUFFER_SIZE];
  size_t have = 0;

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
      size_t rec = h->bh_hdrlen + h->bh_caplen;
      if (off + rec > have)
        break; /* packet split across reads: keep tail */

      sink(&(Packet){
          .ts_sec = h->bh_tstamp.tv_sec,
          .ts_usec = h->bh_tstamp.tv_usec,
          .caplen = h->bh_caplen,
          .wirelen = h->bh_datalen,
          .bytes = buf + off + h->bh_hdrlen,
      });
      off += BPF_WORDALIGN(rec); /* libpcap aligns records to 4 on Darwin */
    }

    if (off < have)
      memmove(buf, buf + off, have - off); /* reassemble split packets */
    have -= off;
  }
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

  /* 2. Pump: read -> parse records -> handlePacket, until the device
   *    closes or a read error. Blocks while packets flow; returns on
   *    EOF/error. The NetworkInfo travels as the sink's context. */
  int rc = bspPump(fd, handlePacket, network);
  if (rc < 0)
    perror("bsp read");

  /* 3. Always release the device. */
  close(fd);
}
