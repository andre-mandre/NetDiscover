#include "scan.h"
#include <main.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>

int main(void) {
  NetworkInfo *head = scan(); // Scan for available interfaces on the host
  NetworkInfo *selected = selectNetwork(head);
  runEngineOnNetwork(selected);
}
