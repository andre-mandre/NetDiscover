#include "scan.h"
#include <_stdio.h>
#include <main.h>
#include <stdio.h>
#include <sys/socket.h>

#define BUFFER_SIZE 1024

int main(void) {
  char buf_1[BUFFER_SIZE];

  printf("Starting!");
  NetworkInfo *head = scan(); // Scan for available interfaces on the host

  struct sockaddr *net = NULL;
  const char *select[4];
  int i = 0;
  for (NetworkInfo *it = head; it != NULL; it = it->next) {

    if ((net = calculateNetworkAddress(it->ipAddress, it->subnetMask)) &&
        it->interface.type == IFACE_EN) {
      const char *tmp = convert_sockaddr(net, buf_1, BUFFER_SIZE);
      select[i++] = tmp;
      if (i == 4)
        break;
    }
  }
  for (int i = 0; i < 4; i++) {
    printf("Test: %s\n", select[i]);
  }
}
