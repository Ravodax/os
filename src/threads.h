#ifndef THREADS_H
#define THREADS_H

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

enum { THREAD_COUNT = 5, INCREMENTS_PER_THREAD = 200000 };

/**
 * Выводит ненулевой код ошибки pthread.
 * @param operation Строка с именем операции pthread, оканчивающаяся нулевым байтом.
 * @param error Код ошибки, возвращённый функцией pthread.
 * @return Без возвращаемого значения.
 */
static inline void report_thread_error(const char *operation, int error)
{
    fprintf(stderr, "%s: pthread error %d\n", operation, error);
}

/**
 * Создаёт пять присоединяемых потоков и вызывает pthread_join для всех созданных потоков.
 * @param worker Указатель на функцию потока, возвращающую NULL при успехе
 *               или ненулевой указатель при ошибке.
 * @param context Указатель на общие данные потоков, действительный до завершения pthread_join.
 * @return EXIT_SUCCESS при успехе или EXIT_FAILURE при ошибке создания либо работы потока.
 *         При ошибке pthread_join завершает процесс.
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
