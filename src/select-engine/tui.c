#include "main.h"
#include <termios.h>

static size_t networkCount(NetworkInfo *head) {
  size_t count = 0;

  for (NetworkInfo *it = head; it != NULL; it = it->next) {
    if (it->networkAddress != NULL)
      count++;
  }
  return count;
}

static NetworkInfo *networkAt(NetworkInfo *head, size_t index) {
  for (NetworkInfo *it = head; it != NULL; it = it->next) {
    if (it->networkAddress == NULL)
      continue;
    if (index-- == 0)
      return it;
  }
  return NULL;
}

static void renderNetworks(NetworkInfo *head, size_t selected) {
  char address[INET6_ADDRSTRLEN];
  size_t index = 0;

  printf("\033[H\033[JSelect a network (Up/Down, Enter; q to cancel)\n\n");
  for (NetworkInfo *it = head; it != NULL; it = it->next) {
    if (it->networkAddress == NULL)
      continue;

    const char *network =
        convert_sockaddr(it->networkAddress, address, sizeof(address));
    printf("%s %-15s  %s\n", index == selected ? ">" : " ", it->interfaceName,
           network != NULL ? network : "unavailable");
    index++;
  }
  fflush(stdout);
}

static NetworkInfo *selectByNumber(NetworkInfo *head, size_t count) {
  char input[64];
  char *end;

  for (size_t index = 0; index < count; index++) {
    NetworkInfo *network = networkAt(head, index);
    char address[INET6_ADDRSTRLEN];
    const char *text =
        convert_sockaddr(network->networkAddress, address, sizeof(address));

    printf("%zu) %-15s  %s\n", index + 1, network->interfaceName,
           text != NULL ? text : "unavailable");
  }

  for (;;) {
    long choice;

    printf("Select a network [1-%zu]: ", count);
    fflush(stdout);
    if (fgets(input, sizeof(input), stdin) == NULL)
      return NULL;
    choice = strtol(input, &end, 10);
    if (end != input && (*end == '\n' || *end == '\0') && choice >= 1 &&
        (size_t)choice <= count)
      return networkAt(head, (size_t)choice - 1);
    printf("Invalid selection.\n");
  }
}

NetworkInfo *selectNetwork(NetworkInfo *head) {
  struct termios original;
  struct termios raw;
  size_t count = networkCount(head);
  size_t selected = 0;

  if (count == 0) {
    fprintf(stderr, "No networks available.\n");
    return NULL;
  }
  if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO))
    return selectByNumber(head, count);
  if (tcgetattr(STDIN_FILENO, &original) == -1)
    return selectByNumber(head, count);

  raw = original;
  raw.c_lflag &= (tcflag_t) ~(ICANON | ECHO | ISIG);
  raw.c_cc[VMIN] = 1;
  raw.c_cc[VTIME] = 0;
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1)
    return selectByNumber(head, count);

  for (;;) {
    unsigned char key;

    renderNetworks(head, selected);
    if (read(STDIN_FILENO, &key, 1) != 1) {
      selected = count;
      break;
    }
    if (key == '\r' || key == '\n')
      break;
    if (key == 'q' || key == 'Q' || key == 3 || key == 4) {
      selected = count;
      break;
    }
    if (key == 27) {
      unsigned char sequence[2];

      if (read(STDIN_FILENO, &sequence[0], 1) != 1 ||
          read(STDIN_FILENO, &sequence[1], 1) != 1)
        continue;
      if (sequence[0] == '[' && sequence[1] == 'A')
        selected = selected == 0 ? count - 1 : selected - 1;
      else if (sequence[0] == '[' && sequence[1] == 'B')
        selected = (selected + 1) % count;
    }
  }

  tcsetattr(STDIN_FILENO, TCSAFLUSH, &original);
  printf("\033[H\033[J");
  return selected < count ? networkAt(head, selected) : NULL;
}
