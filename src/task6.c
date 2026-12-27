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
 * Захватывает выбранную блокировку или освобождает её, если поток уже её удерживает.
 * @param kind Тип блокировки, выбранный для текущего запуска.
 * @param acquire Ненулевое значение для захвата, ноль для освобождения.
 * @return 0 при успехе или код ошибки pthread. При неизвестном типе вызывает abort.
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
 * Увеличивает общий счётчик под выбранной блокировкой.
 * @param context Указатель на общую для всех потоков структуру experiment.
 * @return NULL при успехе или context после ошибки захвата блокировки.
 *         При ошибке освобождения блокировки завершает процесс.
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
 * Запускает потоки с одной блокировкой и проверяет итоговое значение счётчика.
 * @param kind Тип блокировки для всех инкрементов в этом запуске.
 * @param label Строка с названием блокировки, оканчивающаяся нулевым байтом.
 * @return EXIT_SUCCESS при точном результате или EXIT_FAILURE при ошибке потока
 *         либо расхождении счётчика с ожидаемым значением.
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
 * Проверяет мьютекс, спин-блокировку и rwlock в режиме записи в трёх отдельных запусках.
 * @return EXIT_SUCCESS при точном результате всех трёх запусков и успешном
 *         уничтожении блокировок. При ошибке потоков, блокировок или счётчика
 *         возвращает EXIT_FAILURE.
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
