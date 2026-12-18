#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/param.h"

#define TRUE  1
#define FALSE 0

static void
find_path_suffix(char *full_path, char *buf)
{
    int len = strlen(full_path);
    int i = len - 1;
    for (; i >= 0; i--) {
        if (full_path[i] == '/') {
            break;
        }
    }

    memcpy(buf, &full_path[i + 1], len - i);
}

/**
* root_path contains the full path that we are currently at
*/
static void
find(char *root_path, char *target_name, int out_fd)
{
    int fd;
    char name_buf[512];
    struct dirent de;
    char *p;

    if ((fd = open(root_path, O_RDONLY)) < 0) {
        fprintf(2, "find: cannot open %s\n", root_path);
        return;
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
        fprintf(2, "find: cannot open root file %s\n", root_path);
        close(fd);
        return;
    }

    switch (st.type) {
    case T_DEVICE:
    case T_FILE: {
        find_path_suffix(root_path, name_buf);
        if (strcmp(name_buf, target_name) == 0) {
            fprintf(out_fd, "%s\n", root_path);
            printf("from find: %s\n", root_path);
        }
        break;
    }
    case T_DIR: {
        strcpy(name_buf, root_path);
        p = name_buf + strlen(name_buf);
        *p++ = '/';
        while (read(fd, &de, sizeof(de)) == sizeof(de)) {
            if (de.inum == 0 || strcmp(de.name, ".") == 0 ||
                strcmp(de.name, "..") == 0) {
                continue;
            }

            int len = strlen(de.name);
            memmove(p, de.name, len);
            p[len] = '\0';

            if (stat(name_buf, &st) < 0) {
                printf("find: cannot stat %s, %d\n", name_buf,
                       strlen(name_buf));
                continue;
            }

            find(name_buf, target_name, out_fd);
        }
        break;
    }
    }
    close(fd);
}

int
main(int argc, char *argv[])
{
    if (argc < 3) {
        fprintf(2, "Usage: find directory file_substring\n");
        exit(1);
    }

    char *root_path = argv[1];
    char *target_name = argv[2];

    int is_exec = FALSE;
    if (argc > 3 && strcmp(argv[3], "-exec") == 0) {
        is_exec = TRUE;
    }

    int pipe_fds[2];
    if (pipe(pipe_fds) < 0) {
        fprintf(2, "Error opening pipe\n");
        exit(1);
    }

    if (is_exec) {
        int pid = fork();
        if (pid == 0) {
            close(pipe_fds[1]);

            char buf[MAXARG * 64];
            char *arg_vec[MAXARG + 1];

            int n;
            int m = 0;
            int arg_count = 0;

            for (; arg_count < argc - 4; arg_count++) {
                arg_vec[arg_count] = argv[4 + arg_count];
            }

            char *p = buf;
            while ((n = read(pipe_fds[0], p, MAXARG * 64 - m - 1)) > 0) {
                p[n] = '\0';
                printf("Buf is %s\n", p);
                arg_vec[arg_count++] = p;

                // to handle multiple newlines in the same buffer
                int set_next = FALSE;
                for (int i = 0; i < n; i++) {
                    if (p[i] == '\n') {
                        p[i] = '\0';
                        set_next = TRUE;
                    } else if (set_next) {
                        arg_vec[arg_count++] = &p[i];
                    }
                }

                m += n;
                p += n;
            }
            arg_vec[arg_count] = 0;
            close(pipe_fds[0]);

            exec(arg_vec[0], arg_vec);
            fprintf(2, "find: exec failed\n");
            exit(1);
        } else if (pid > 0) {
            close(pipe_fds[0]);
            find(root_path, target_name, pipe_fds[1]);
            close(pipe_fds[1]);

            int child_ret;
            wait(&child_ret);

            if (child_ret != 0) {
                fprintf(2, "find: exec child exited with exit code %d\n",
                        child_ret);
            }
        }
    } else {
        find(root_path, target_name, 1);
    }
}