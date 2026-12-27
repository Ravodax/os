#include "threads.h"

enum lock_kind { USE_MUTEX, USE_SPINLOCK, USE_RWLOCK };

struct experiment {
    enum lock_kind kind;
    unsigned long counter;
};

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_spinlock_t spinlock;
static pthread_rwlock_t rwlock = PTHREAD_RWLOCK_INITIALIZER;

/**
 * Acquire the selected lock or release it if the worker already holds it.
 * @param kind Synchronization primitive used by the current experiment.
 * @param acquire Nonzero to acquire exclusive access, zero to release it.
 * @return 0 on success or a pthread error number. Invalid kinds terminate.
 */
static int change_lock(enum lock_kind kind, int acquire)
{
    switch (kind) {
    case USE_MUTEX:
        return acquire ? pthread_mutex_lock(&mutex) : pthread_mutex_unlock(&mutex);
    case USE_SPINLOCK:
        return acquire ? pthread_spin_lock(&spinlock) : pthread_spin_unlock(&spinlock);
    case USE_RWLOCK:
        return acquire ? pthread_rwlock_wrlock(&rwlock) : pthread_rwlock_unlock(&rwlock);
    }
    abort();
}

/**
 * Increment the shared counter under the lock selected for this run.
 * @param context Pointer to the experiment shared by all workers.
 * @return NULL on success or context after reporting a lock error.
 */
static void *increment_safely(void *context)
{
    struct experiment *run = context;
    for (int i = 0; i < INCREMENTS_PER_THREAD; ++i) {
        int error = change_lock(run->kind, 1);
        if (error != 0) {
            report_thread_error("lock", error);
            return context;
        }

        ++run->counter;

        error = change_lock(run->kind, 0);
        if (error != 0) {
            report_thread_error("unlock", error);
            exit(EXIT_FAILURE);
        }
    }
    return NULL;
}

/**
 * Run a counter experiment using one lock and check its final value.
 * @param kind Lock to use for all increments in this run.
 * @param label NUL-terminated name printed with the count.
 * @return EXIT_SUCCESS for an exact count or EXIT_FAILURE on a thread or count error.
 */
static int run_experiment(enum lock_kind kind, const char *label)
{
    struct experiment run = { .kind = kind, .counter = 0 };
    if (run_threads(increment_safely, &run) != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }

    unsigned long expected = (unsigned long)THREAD_COUNT * INCREMENTS_PER_THREAD;
    printf("%s: actual=%lu expected=%lu\n", label, run.counter, expected);
    return run.counter == expected ? EXIT_SUCCESS : EXIT_FAILURE;
}

/**
 * Compare mutex, spin lock and write-lock protection in three independent runs.
 * @return EXIT_SUCCESS if all three runs match the expected count and cleanup
 *         succeeds, or EXIT_FAILURE on a thread, lock or count error.
 */
int main(void)
{
    int error = pthread_spin_init(&spinlock, PTHREAD_PROCESS_PRIVATE);
    if (error != 0) {
        report_thread_error("pthread_spin_init", error);
        return EXIT_FAILURE;
    }

    int result = EXIT_SUCCESS;
    result |= run_experiment(USE_MUTEX, "mutex");
    result |= run_experiment(USE_SPINLOCK, "spinlock");
    result |= run_experiment(USE_RWLOCK, "rwlock");

    int mutex_error = pthread_mutex_destroy(&mutex);
    int spin_error = pthread_spin_destroy(&spinlock);
    int rwlock_error = pthread_rwlock_destroy(&rwlock);
    if (mutex_error != 0 || spin_error != 0 || rwlock_error != 0) {
        fprintf(stderr, "lock destruction errors: mutex=%d spinlock=%d rwlock=%d\n",
                mutex_error, spin_error, rwlock_error);
        result = EXIT_FAILURE;
    }
    return result;
}
