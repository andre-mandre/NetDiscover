#include "scan.h"
#include <ifaddrs.h>
#include <main.h>
#include <stdio.h>

// Calculates the Networkaddress for a ip Address and a subnet mask combination
// IP:      192.168.  2.129  →  11000000.10101000.00000010.10000001
// Mask:    255.255.240.  0  →  11111111.11111111.11110000.00000000
// AND:                         11000000.10101000.00000000.00000000
// Network: 192.168.0.0
struct sockaddr *calculateNetworkAddress(struct sockaddr *ipAddress,
                                         struct sockaddr *subnetMask) {
  if (!ipAddress || !subnetMask)
    return NULL;

  struct sockaddr *networkAddress = calloc(1, sizeof(struct sockaddr_storage));
  if (!networkAddress)
    return NULL;

  if (ipAddress->sa_family == AF_INET && subnetMask->sa_family == AF_INET) {
    struct sockaddr_in *ip4 = (struct sockaddr_in *)ipAddress;
    struct sockaddr_in *mask4 = (struct sockaddr_in *)subnetMask;
    struct sockaddr_in *network4 = (struct sockaddr_in *)networkAddress;

    network4->sin_family = AF_INET;
    network4->sin_addr.s_addr = ip4->sin_addr.s_addr & mask4->sin_addr.s_addr;
  } else if (ipAddress->sa_family == AF_INET6 &&
             subnetMask->sa_family == AF_INET6) {
    struct sockaddr_in6 *ip6 = (struct sockaddr_in6 *)ipAddress;
    struct sockaddr_in6 *mask6 = (struct sockaddr_in6 *)subnetMask;
    struct sockaddr_in6 *network6 = (struct sockaddr_in6 *)networkAddress;

    network6->sin6_family = AF_INET6;
    for (int i = 0; i < 16; i++) {
      network6->sin6_addr.s6_addr[i] =
          ip6->sin6_addr.s6_addr[i] & mask6->sin6_addr.s6_addr[i];
    }
  } else {
    free(networkAddress);
    return NULL;
  }
  return networkAddress;
}

// Calculates the Brodcast address for a given IP Address and subnet mask
struct sockaddr *calculateBroadcastAddress(struct sockaddr *ipAddress,
                                           struct sockaddr *subnetMask) {
  if (!ipAddress || !subnetMask)
    return NULL;

  struct sockaddr *broadcastAddress =
      calloc(1, sizeof(struct sockaddr_storage));
  if (!broadcastAddress)
    return NULL;

  if (ipAddress->sa_family == AF_INET && subnetMask->sa_family == AF_INET) {
    struct sockaddr_in *ip4 = (struct sockaddr_in *)ipAddress;
    struct sockaddr_in *mask4 = (struct sockaddr_in *)subnetMask;
    struct sockaddr_in *broadcast4 = (struct sockaddr_in *)broadcastAddress;

    broadcast4->sin_family = AF_INET;
    broadcast4->sin_addr.s_addr =
        ip4->sin_addr.s_addr | ~mask4->sin_addr.s_addr;
  } else if (ipAddress->sa_family == AF_INET6 &&
             subnetMask->sa_family == AF_INET6) {
    struct sockaddr_in6 *ip6 = (struct sockaddr_in6 *)ipAddress;
    struct sockaddr_in6 *mask6 = (struct sockaddr_in6 *)subnetMask;
    struct sockaddr_in6 *broadcast6 = (struct sockaddr_in6 *)broadcastAddress;

    broadcast6->sin6_family = AF_INET6;
    for (int i = 0; i < 16; i++) {
      broadcast6->sin6_addr.s6_addr[i] =
          ip6->sin6_addr.s6_addr[i] | ~mask6->sin6_addr.s6_addr[i];
    }
  } else {
    free(broadcastAddress);
    return NULL;
  }
  return broadcastAddress;
}

// Parses the Network Interface Abstaction
NetworkInterface getInterfaceType(const char *interfaceName) {
  NetworkInterface rtn;

  if (strncmp(interfaceName, "en", 2) == 0) {
    rtn.type = IFACE_EN;
    rtn.num = atoi(interfaceName + 2);
  } else if (strncmp(interfaceName, "utun", 4) == 0) {
    rtn.type = IFACE_UTUN;
    rtn.num = atoi(interfaceName + 4);
  } else if (strncmp(interfaceName, "llw", 3) == 0) {
    rtn.type = IFACE_LLW;
    rtn.num = atoi(interfaceName + 3);
  } else if (strncmp(interfaceName, "awdl", 4) == 0) {
    rtn.type = IFACE_AWDL;
    rtn.num = atoi(interfaceName + 4);
  } else if (strncmp(interfaceName, "lo", 2) == 0) {
    rtn.type = IFACE_LO;
    rtn.num = atoi(interfaceName + 2);
  } else {
    rtn.type = IFACE_OTHER;
    rtn.num = -1; // Unknown interface number
  }
  return rtn;
}

char *ifaceEnumToString(const InterfaceType iface_type) {
  switch (iface_type) {
  case IFACE_EN:
    return "en";
  case IFACE_UTUN:
    return "utun";
  case IFACE_LLW:
    return "llw";
  case IFACE_AWDL:
    return "awdl";
  case IFACE_LO:
    return "lo";
  case IFACE_OTHER:
    return "other/not known";
  }
  return NULL;
}

void printInterfaceType(const NetworkInterface *iface) {
  printf("Iface-Type: %s\n", ifaceEnumToString(iface->type));
  printf("Iface-Num: %d\n", iface->num);
}

void freeNetworkInfo(NetworkInfo *info) {
  free(info);
}

// Frees all the memory allocated within
// Network Info struct
int cleanNetworkInfo(NetworkInfo *head) {
  NetworkInfo *runner = head;
  for (NetworkInfo *it = runner->next; it != NULL; it = it->next) {
    freeNetworkInfo(runner);
  }
  return 0;
}
