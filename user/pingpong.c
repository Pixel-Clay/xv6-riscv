#include "kernel/types.h"
#include "user/user.h"

static void
receive(int fd, char *message, int length)
{
  while (length > 0) {
    int n = read(fd, message, length);
    if (n <= 0) {
      fprintf(2, "pingpong: incomplete message\n");
      exit(1);
    }
    message += n;
    length -= n;
  }
}

int
main(void)
{
  int request[2], response[2];
  char message[5];

  if (pipe(request) < 0 || pipe(response) < 0)
    exit(1);

  int pid = fork();
  if (pid < 0)
    exit(1);

  if (pid == 0) {
    close(request[1]);
    close(response[0]);

    receive(request[0], message, sizeof(message));
    printf("%d: got %s\n", getpid(), message);
    exit(write(response[1], "pong", sizeof(message)) != sizeof(message));
  }

  close(request[0]);
  close(response[1]);

  if (write(request[1], "ping", sizeof(message)) != sizeof(message))
    exit(1);

  receive(response[0], message, sizeof(message));
  printf("%d: got %s\n", getpid(), message);

  int status;
  if (wait(&status) < 0)
    exit(1);
  exit(status);
}