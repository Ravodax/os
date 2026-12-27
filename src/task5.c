#include "threads.h"

/**
 * Repeatedly increment a shared counter without synchronization.
 * @param context Pointer to the shared volatile unsigned long counter.
 * @return NULL after the loop. The intentional data race is undefined behavior.
 */
static void *increment_unsafely(void *context)
{
    volatile unsigned long *counter = context;
    for (int i = 0; i < INCREMENTS_PER_THREAD; ++i) {
        ++*counter;
    }
    return NULL;
}

/**
 * Run the data race demonstration and print observed and expected counts.
 * @return EXIT_SUCCESS when all workers finish or EXIT_FAILURE on a thread error.
 *         The result of the intentional data race is not guaranteed by C.
 */
int main(void)
{
    volatile unsigned long counter = 0;
    if (run_threads(increment_unsafely, (void *)&counter) != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }

    printf("unsafe: actual=%lu expected=%lu\n", counter,
           (unsigned long)THREAD_COUNT * INCREMENTS_PER_THREAD);
    return EXIT_SUCCESS;
}
