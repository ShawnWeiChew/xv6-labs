#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc != 2) {
    fprintf(2, "Usage: sleep seconds...\n");
    exit(1);
  }

  // will return 0 if it is an invalid string
  // which is okay, since we can just sleep for 0 seconds
  int ticks_to_sleep = atoi(argv[1]);
  if (pause(ticks_to_sleep) != 0) {
    fprintf(2, "Error from calling pause()");
  }

  exit(0);
}