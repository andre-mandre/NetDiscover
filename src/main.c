#include "scan.h"
#include <_stdio.h>
#include <main.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>

#define BUFFER_SIZE 1024

int main(void) {
  NetworkInfo *head = scan(); // Scan for available interfaces on the host
  NetworkInfo *selected = selectNetwork(head);
  runEngineOnNetwork(selected);
}
