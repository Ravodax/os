#include "threads.h"

/**
 * Многократно увеличивает общий счётчик без синхронизации.
 * @param context Указатель на общий счётчик типа volatile unsigned long.
 * @return NULL после цикла. Намеренная гонка данных приводит к неопределённому поведению.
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
 * Демонстрирует гонку данных и печатает фактическое и ожидаемое значения счётчика.
 * @return EXIT_SUCCESS после завершения всех потоков или EXIT_FAILURE при ошибке потока.
 *         Из-за гонки данных результат программы не определён стандартом C.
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
