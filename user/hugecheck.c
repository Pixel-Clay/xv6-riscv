#include "kernel/types.h"
#include "user/user.h"

#define LARGE (2 * 1024 * 1024)
#define SMALL 4096

static void
check(int ok, const char *message)
{
  if (!ok) {
    fprintf(2, "hugecheck: %s\n", message);
    exit(1);
  }
}

int
main(void)
{
  char *base = sbrk(0);
  int padding = -(uint64)base & (LARGE - 1);
  check(sbrk(padding) == base, "align heap");

  char *page = sbrk(LARGE);
  check(page == base + padding, "grow heap");
  page[0] = 17;
  page[LARGE - SMALL - 1] = 42;
  page[LARGE - 1] = 99;

  int child = fork();
  check(child >= 0, "fork");
  if (child == 0) {
    check(page[0] == 17 && page[LARGE - SMALL - 1] == 42 &&
            page[LARGE - 1] == 99,
          "child data");
    page[0] = 13;
    exit(0);
  }

  int status;
  check(wait(&status) == child && status == 0, "wait for child");
  check(page[0] == 17, "parent data changed");

  check(sbrk(-SMALL) == page + LARGE, "shrink heap");
  check(page[0] == 17 && page[LARGE - SMALL - 1] == 42,
        "retained data changed");
  check(sbrk(SMALL) == page + LARGE - SMALL, "regrow heap");
  check(page[LARGE - 1] == 0, "regrown memory was not cleared");
  check(sbrk(-LARGE) == page + LARGE, "release test allocation");

  printf("hugecheck: OK\n");
  exit(0);
}
