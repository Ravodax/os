#include "processes.h"

#include <stdlib.h>

/**
 * Start one child, print both process identities, and report how the child ended.
 * @return EXIT_SUCCESS after reaping the child, EXIT_FAILURE on a system or
 *         output error. A child terminated by a signal is reported and fails.
 */
int main(void)
{
    if (print_process("parent") == -1) {
        perror("stdout");
        return EXIT_FAILURE;
    }

    pid_t child = fork();
    if (child == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }
    if (child == 0) {
        if (print_process("child") == -1) {
            perror("stdout");
            _exit(EXIT_FAILURE);
        }
        _exit(42);
    }

    int status;
    if (wait_for_child(child, &status) == -1) {
        return EXIT_FAILURE;
    }
    if (WIFEXITED(status)) {
        printf("child exited with status=%d\n", WEXITSTATUS(status));
        return WEXITSTATUS(status) == 42 ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (WIFSIGNALED(status)) {
        printf("child terminated by signal=%d\n", WTERMSIG(status));
    }
    return EXIT_FAILURE;
}
