#include "threads.h"

static int output_error;

/**
 * Print this worker's POSIX thread identifier on Linux.
 * @param context Unused argument, passed as NULL.
 * @return NULL on success or a non-NULL marker for an output error.
 */
static void *print_thread_id(void *context)
{
    (void)context;
    if (printf("thread id=%lu\n", (unsigned long)pthread_self()) < 0) {
        perror("stdout");
        return &output_error;
    }
    return NULL;
}

/**
 * Start five workers and wait for their identifiers to be printed.
 * @return EXIT_SUCCESS on completion or EXIT_FAILURE on a thread or output error.
 */
int main(void)
{
    return run_threads(print_thread_id, NULL);
}
