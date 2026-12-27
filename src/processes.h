#ifndef PROCESSES_H
#define PROCESSES_H

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

/**
 * Print a process label, PID and PPID, and flush the output before another fork.
 * @param label NUL-terminated label identifying this process.
 * @return 0 on success or -1 on an output error (errno is set).
 */
static inline int print_process(const char *label)
{
    if (printf("%s: pid=%jd ppid=%jd\n", label,
               (intmax_t)getpid(), (intmax_t)getppid()) < 0) {
        return -1;
    }
    return fflush(stdout);
}

/**
 * Wait for a specific child, retrying after interruption by a signal.
 * @param child PID returned by fork in the parent.
 * @param status Pointer to storage for the encoded child status.
 * @return 0 on success or -1 if waitpid fails (details printed to stderr).
 */
static inline int wait_for_child(pid_t child, int *status)
{
    pid_t result;
    do {
        result = waitpid(child, status, 0);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        perror("waitpid");
        return -1;
    }
    return 0;
}

#endif
