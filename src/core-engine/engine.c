#include "main.h"
#include <stdio.h>
#include <string.h>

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

void runEngineOnNetwork(NetworkInfo *network) {
  printf("Running Passive Scanning on selected Network");
  int fd;
  for (int i = 0; i < 255; i++) {
    char *bsp_str = create_bsp(i); // eg /etc/bsp(i)
    // Tries to open a Berkley Packet Filter since im developing on mac..
    // meh
    printf("BSP: %s\n", bsp_str);
    if (0 < (fd = open(bsp_str, O_RDONLY)))
      break;
    printf("FD: %d", fd);
    free(bsp_str);
  }
  printf("FD: %d", fd);
  char buf[BUFFER_SIZE];
  for (;;) {
    read(fd, buf, BUFFER_SIZE);
    printf("%s", buf);
  }
}
