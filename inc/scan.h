#pragma once

#define MAX_INTERFACE_NAME_LENGTH 32

// Generatlization of the Network Interface Classification
// Without this, we would have to check for specific interface names like en0,
// utun0, llw0, awdl0, etc. This is not a good idea because the interface names
// can change in the future.
// Since my first Version is on Mac i iclude LLW and AWDL ifact type
typedef enum e_interface_type {
  IFACE_EN,
  IFACE_UTUN,
  IFACE_LLW,
  IFACE_AWDL,
  IFACE_LO, // Loopback is not really important for this project
  IFACE_OTHER
} InterfaceType;

typedef struct s_interface {
  InterfaceType type;
  int num; // for examplel 0 for en0
} NetworkInterface;

typedef struct s_network_info {
  NetworkInterface interface; // General Network Interface Abstraction
  char interfaceName[MAX_INTERFACE_NAME_LENGTH]; // Mostly for debugging!
  struct sockaddr *ipAddress;
  struct sockaddr *subnetMask;
  struct sockaddr *networkAddress;
  struct sockaddr *broadcastAddress;
  struct s_network_info *next;
} NetworkInfo;

// scan.c
NetworkInfo *scan(void);

// select-engine/tui.c
NetworkInfo *selectNetwork(NetworkInfo *head);

// parser.c
NetworkInterface getInterfaceType(const char *interfaceName);
void printInterfaceType(const NetworkInterface *iface);
int cleanNetworkInfo(NetworkInfo *head);

struct sockaddr *calculateNetworkAddress(struct sockaddr *ipAddress,
                                         struct sockaddr *subnetMask);
struct sockaddr *calculateBroadcastAddress(struct sockaddr *ipAddress,
                                           struct sockaddr *subnetMask);

// core-engine/engine.c
void runEngineOnNetwork(NetworkInfo *network);
