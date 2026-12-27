#include "threads.h"

static int output_error;

/**
 * Печатает POSIX-идентификатор текущего потока в Linux.
 * @param context Неиспользуемый указатель. При вызове передаётся NULL.
 * @return NULL при успехе или ненулевой указатель при ошибке вывода.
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
 * Запускает пять потоков и ждёт завершения печати их идентификаторов.
 * @return EXIT_SUCCESS при успехе или EXIT_FAILURE при ошибке потока либо вывода.
 */
int main(void)
{
    return run_threads(print_thread_id, NULL);
}
