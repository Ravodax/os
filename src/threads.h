#ifndef THREADS_H
#define THREADS_H

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

enum { THREAD_COUNT = 5, INCREMENTS_PER_THREAD = 200000 };

/**
 * Report a nonzero pthread error code.
 * @param operation NUL-terminated name of the failed pthread operation.
 * @param error Error number returned directly by the pthread function.
 * @return None.
 */
static inline void report_thread_error(const char *operation, int error)
{
    fprintf(stderr, "%s: pthread error %d\n", operation, error);
}

/**
 * Start five joinable threads and join all successfully started threads.
 * @param worker Thread entry point returning NULL on success, non-NULL on error.
 * @param context Borrowed argument passed to each worker and kept alive until join.
 * @return EXIT_SUCCESS or EXIT_FAILURE for a creation or worker error.
 *         On a join error, exits the process to avoid returning with live workers.
 */
static inline int run_threads(void *(*worker)(void *), void *context)
{
    pthread_t threads[THREAD_COUNT];
    size_t started = 0;
    int result = EXIT_SUCCESS;

    for (; started < THREAD_COUNT; ++started) {
        int error = pthread_create(&threads[started], NULL, worker, context);
        if (error != 0) {
            report_thread_error("pthread_create", error);
            result = EXIT_FAILURE;
            break;
        }
    }

    for (size_t i = 0; i < started; ++i) {
        void *worker_result;
        int error = pthread_join(threads[i], &worker_result);
        if (error != 0) {
            report_thread_error("pthread_join", error);
            exit(EXIT_FAILURE);
        }
        if (worker_result != NULL) {
            result = EXIT_FAILURE;
        }
    }
    return result;
}

#endif
