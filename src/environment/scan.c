#include "scan.h"
#include <main.h>
#include <string.h>
#include <sys/socket.h>

NetworkInfo *scan(void) {
  struct ifaddrs *ifap;
  NetworkInfo *head = NULL;
  NetworkInfo *next = NULL;

  char buffer[BUFFER_SIZE];
  char netmask_buffer[BUFFER_SIZE];
  getifaddrs(&ifap);
  for (struct ifaddrs *it = ifap; it != NULL; it = it->ifa_next) {
    if (it->ifa_addr == NULL)
      continue;

    const char *addr_str =
        convert_sockaddr(it->ifa_addr, buffer, sizeof(buffer));
    const char *sub_netmask = convert_sockaddr(it->ifa_netmask, netmask_buffer,
                                               sizeof(netmask_buffer));
    if (addr_str != NULL) {
      NetworkInfo *info = malloc(sizeof(NetworkInfo));
      if (head != NULL) {
        next->next = info;
        next = info;
      } else {
        head = info;
        next = info;
      }
      info->interface = getInterfaceType(it->ifa_name);
      strncpy(info->interfaceName, it->ifa_name,
              sizeof(info->interfaceName) - 1);
      info->interfaceName[sizeof(info->interfaceName) - 1] = '\0';
      info->ipAddress = it->ifa_addr;
      info->subnetMask = it->ifa_netmask;
      info->networkAddress =
          calculateNetworkAddress(info->ipAddress, info->subnetMask);
      info->broadcastAddress =
          calculateBroadcastAddress(info->ipAddress, info->subnetMask);
    }
  }
  next->next = NULL;
  freeifaddrs(ifap);
  printf("\n-----------------------\n");
  return head;
}
