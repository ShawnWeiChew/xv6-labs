#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define FALSE 0
#define TRUE  1

void
print_buf_if_sixfive(char *buf)
{
    if (strlen(buf) == 0) {
        return;
    }

    int current_number_to_int = atoi(buf);
    // printf("Debug: Number under consideration: %s | %d\n", buf, current_number_to_int);
    if (current_number_to_int % 5 == 0 || current_number_to_int % 6 == 0) {
        printf("%d\n", current_number_to_int);
    }
}

int
is_valid_separator(char c)
{
    if (c == ' ' || c == '-' || c == '\r' || c == '\t' || c == '\n' ||
        c == '.' || c == '/' || c == ',') {
        return 1;
    }

    return 0;
}

int
main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(2, "Usage: sixfive file1 file2\n");
        exit(1);
    }

    for (int i = 1; i < argc; i++) {
        int input_fd = open(argv[i], O_RDONLY);
        if (input_fd < 0) {
            fprintf(2, "Error reading file %s", argv[i]);
            exit(1);
        }

        //   for now we assume that each line cannot be more than 1024 btyes
        char read_buf[1024];
        int n = 0;
        int num = 0;
        int is_valid_number = TRUE;

        // if the read buffer is already full, continue
        while ((n = read(input_fd, read_buf, sizeof(read_buf))) > 0) {
            for (int j = 0; j < n; j++) {
                if (is_valid_separator(read_buf[j])) {
                    if (is_valid_number && num > 0 &&
                        (num % 5 == 0 || num % 6 == 0)) {
                        printf("%d\n", num);
                    }

                    num = 0;
                    is_valid_number = TRUE;
                } else if (read_buf[j] >= '0' && read_buf[j] <= '9') {
                    num = num * 10 + (read_buf[j] - '0');
                } else {
                    is_valid_number = FALSE;
                }
            }

            if (is_valid_number && num > 0 && (num % 5 == 0 || num % 6 == 0)) {
                printf("%d\n", num);
            }

            num = 0;
        }

        close(input_fd);
    }

    exit(0);
}