#pragma once

#define BSP_PATH_FMT                                                           \
  "/dev/bpf%d" /* rename to /dev/bpf%d if that's the real name */
#define BSP_MAX 256

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

/* ------------------------------------------------------------------ */
/* One BPF record, exactly as the device writes it.                    */
/* On 64-bit macOS: sizeof(BpfHdr) == 32 — timeval is 16 bytes there,  */
/* plus 2 bytes of struct padding and 6 bytes tail padding to keep     */
/* records aligned. (On Linux it would be 16.)                         */
/* ------------------------------------------------------------------ */
typedef struct {
  struct timeval bh_tstamp; /* capture timestamp */
  uint32_t bh_caplen;       /* bytes captured (<= wirelen) */
  uint32_t bh_datalen;      /* bytes seen on the wire */
  uint16_t bh_hdrlen;       /* == sizeof(BpfHdr) */
} BpfHdr;

/* ------------------------------------------------------------------ */
/* The logical packet the rest of the engine works on.                 */
/* `bytes` points into the read buffer: valid until the next read.     */
/* ------------------------------------------------------------------ */
typedef struct {
  int64_t ts_sec;
  int32_t ts_usec;
  uint32_t caplen;  /* bytes valid in `bytes` */
  uint32_t wirelen; /* original on-wire length */
  const uint8_t *bytes;
} Packet;

/* The device the engine grabbed. */
typedef struct {
  int fd;
  char path[64];
} BspSource;
