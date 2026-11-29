#include "scan.h"
#include <ifaddrs.h>
#include <main.h>
#include <stdio.h>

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
