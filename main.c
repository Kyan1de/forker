#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <string.h>
#include <time.h>

void printUsage(int argc, char** argv, char** envp);

int main(int argc, char** argv, char** envp) {
    pid_t pid;
    // expects at least one arg
    if (argc < 2) {
        printUsage(argc, argv, envp);
        exit(-1);
    }

    switch (pid = fork()) {
        case -1:
            fprintf(stderr, "failed to fork!\n");
            exit(-1);
        case 0:
            FILE* childout_fd;
            int argv_offset;
            const char* cmd;
            // may also take a log file, which will be truncated and all output will be sent to there (including stderr)
            if (argc >= 4 && !strcmp(argv[1],"-L")) {
                // we assume the next arg is the log file
                if (!(childout_fd = fopen(argv[2], "w"))) {
                    fprintf(stderr, "%s: failed to open %s: ", argv[0], argv[2]);
                    perror(NULL);
                    fflush(stderr);
                    exit(-1);
                }
                argv_offset = 3;
            } else if (argc >= 3 && !strcmp(argv[1], "-l")) {
                // variant to generate the log file as ${pwd}/log-${forked-cmd}-${timestamp of creation}.txt
                // note: forked-cmd is just the name of the command, NOT the full invocation
                char fname[1024] = "./log-"; // maybe overkill, idk.
                strcat(fname, argv[2]);
                time_t now = time(NULL);
                char now_str[100];
                strftime(now_str, 100, "-%d-%b-%Y-%X.txt", localtime(&now));
                strcat(fname, now_str);
                if (!(childout_fd = fopen(fname, "w"))) {
                    fprintf(stderr, "%s: failed to create and open %s: ", argv[0], fname);
                    perror(NULL);
                    fflush(stderr);
                    exit(-1);
                }
                fflush(childout_fd);
                argv_offset = 2;
            } else {
                // pipe all output to /dev/null
                if (!(childout_fd = fopen("/dev/null", "w"))) {
                    fprintf(stderr, "%s: failed to open /dev/null, somehow:", argv[0]);
                    perror(NULL);
                    fflush(stderr);
                    exit(-1);
                }
                argv_offset = 1;
            }
            int errfd = memfd_create("stderr_copy", 0);
            dup2(STDERR_FILENO, errfd);
            FILE* errf = fdopen(errfd, "w+");
            if (dup2(fileno(childout_fd), STDOUT_FILENO) == -1 || dup2(fileno(childout_fd), STDERR_FILENO) == -1) {
                fputs("dup2 failed!\n", errf);
                perror(NULL);
                fflush(errf);
                exit(-1);
            }
            execvp(argv[argv_offset], &argv[argv_offset]);
            fputs("execvp failed!\n", errf);
            perror(NULL);
            fflush(errf);
            exit(-1);
        default:
            printf("Child is PID %d\n", pid);
            exit(0);
    }
}

void printUsage(int argc, char** argv, char** envp) {
    fprintf(stderr,
    "%s - start a process entirely seperate from the current shell\n"
    "examples:\n"
    "    %s cmd [args]*              - starts a process with the given command and args\n"
    "    %s -l cmd [args]*           - as above, with all output meant to go to stdout and stderr redirected to an auto-generated log file\n"
    "    %s -L logfile cmd [args]*   - as above, with a given named logfile\n",
    argv[0],argv[0],argv[0],argv[0]);
}
