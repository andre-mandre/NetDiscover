#pragma once

#define BUFFER_SIZE (64 * 1024)

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Network Specific
#include <arpa/inet.h>
#include <ifaddrs.h>
// #include <net/if_dl.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>

// Own
#include "bsp-capture.h"
#include "scan.h"

const char *convert_sockaddr(const struct sockaddr *sa, char *buf,
                             size_t buflen);

char *ft_itoa(int n);
