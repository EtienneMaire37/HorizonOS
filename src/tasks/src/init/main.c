#include <abi-bits/wait.h>
#include <errno.h>
#include <stdbool.h>
#include <abi-bits/fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <assert.h>
#include <sys/ioctl.h>

int main(int argc, char** argv)
{
    setsid();

    // Console initialization

    if (open("/dev/stdin", O_RDONLY) != 0) abort();
    if (open("/dev/stdout", O_WRONLY) != 1) abort();
    if (open("/dev/stdout", O_WRONLY) != 2) abort();

    printf("Loaded console file descriptors\n");

    tcsetpgrp(STDIN_FILENO, getpgrp());

    setenv("PATH", "/sbin:/bin:/usr/bin", 0);
    setenv("HOME", "/root", 0);

    setenv("TERM", "hterm", 0);
    setenv("TERMINFO", "/usr/share/terminfo", 0);

    chdir(getenv("HOME"));

    struct winsize size;
    ioctl(STDIN_FILENO, TIOCGWINSZ, &size);

    char row[64];
    char col[64];
    snprintf(row, sizeof(row), "%d", size.ws_row);
    snprintf(col, sizeof(col), "%d", size.ws_col);

    setenv("LINES", row, 0);
    setenv("COLUMNS", col, 0);

    ////////

    printf("Starting bash...\n");
    pid_t bash_pid = fork();
    if (bash_pid == 0)
    {
        execvp("bash", (char*[]){"bash", (char*)NULL});
        goto bash_error;
    }
    if (bash_pid == -1)
        goto bash_error;

    // TODO: Add a log syscall and use it to print init messages
    while (true)
    {
        // Allow unparented processes to be reaped
        int status;
        pid_t pid = wait(&status);
        if (pid == -1)
        {
            if (errno == ECHILD)
            {
                // No children anymore
                break;
            }
            perror("init: Error when waiting for children");
            continue;
        }
        fprintf(stderr, "init: Child with pid %d ", pid);
        if (WIFEXITED(status))
            fprintf(stderr, "exited with return code %d\n", WEXITSTATUS(status));
        else if (WIFSIGNALED(status))
        {
            fprintf(stderr, "was terminated by signal %d", WTERMSIG(status));
            if (WCOREDUMP(status))
                fprintf(stderr, " an produced a core dump");
            putchar('\n');
        }
        else if (WIFSIGNALED(status))
            fprintf(stderr, "was terminated by signal %d\n", WTERMSIG(status));
        else
            fprintf(stderr, "died for some unknown reason (status = %d)\n", status);
    }
    
    return 0;

bash_error:
    perror("init: Couldn't run `bash`");
}
