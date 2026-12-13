#include <main.h>

// Helper function to convert a sockaddr structure
// to a human-readable IP or MAC address string
const char *convert_sockaddr(const struct sockaddr *sa, char *buf,
                             size_t buflen) {
  if (!sa)
    return NULL;
  switch (sa->sa_family) {
  case AF_INET:
    return inet_ntop(AF_INET, &((const struct sockaddr_in *)sa)->sin_addr, buf,
                     buflen);
  case AF_INET6:
    return inet_ntop(AF_INET6, &((const struct sockaddr_in6 *)sa)->sin6_addr,
                     buf, buflen);
  default:
    return NULL;
  }
}

static int get_length(int n) {
  int i;

  i = 0;
  if (n == 0)
    return (1);
  if (n < 0) {
    i = 1;
    n *= -1;
  }
  while (n != 0) {
    n /= 10;
    i++;
  }
  return (i);
}

char *ft_itoa(int n) {
  char *array;
  int i;
  long num;

  num = ((long)n);
  i = get_length(n);
  array = (char *)malloc(sizeof(char) * (i + 1));
  if (!array)
    return (NULL);
  if (num < 0) {
    num *= -1;
    array[0] = '-';
  }
  array[i] = '\0';
  while (0 <= i && num != 0) {
    i--;
    array[i] = (num % 10) + '0';
    num /= 10;
  }
  if (0 == n)
    array[0] = '0';
  return (array);
}
