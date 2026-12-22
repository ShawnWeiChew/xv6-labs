#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"
#include "kernel/riscv.h"

// I know that the goal is to gain access to the same pages that the previous program was writing out to
// and maybe the way to do that is to ensure that we also allocate the same pages?
#define DATASIZE          (8 * 4096)
#define SEQ_START_STR     "This may help."
#define SEQ_START_STR_LEN 14
#define TRUE              1
#define FALSE             0

char data[DATASIZE];

static int
is_seq_start_str(char *candidate)
{
  for (int i = 0; i < SEQ_START_STR_LEN; i++) {
    if (candidate[i] != SEQ_START_STR[i]) {
      return FALSE;
    }
  }

  return TRUE;
}

static int
next_character_is_alphanumeric(char *c)
{
  c += 16;
  return (*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') ||
         (*c >= '0' && *c <= '9');
}

int
main(int argc, char *argv[])
{
  // Your code here.
  char *p = 0;
  int found = FALSE;
  for (int i = 0; i < DATASIZE - SEQ_START_STR_LEN - 1; i++) {
    if (is_seq_start_str(&data[i]) &&
        next_character_is_alphanumeric(&data[i])) {
      p = &data[i];
      found = TRUE;
      break;
    }
  }

  if (found) {
    // +1 to get past the null terminator
    // +16 since that is when they copy the new string
    char *z = p + 16;
    printf("%s\n", z);
  }

  exit(1);
}
