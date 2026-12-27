#ifndef PROCESSES_H
#define PROCESSES_H

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

/**
 * Печатает метку процесса, его PID и PPID и сбрасывает буфер вывода перед fork.
 * @param label Строка с меткой процесса, оканчивающаяся нулевым байтом.
 * @return 0 при успехе или -1 при ошибке вывода с установкой errno.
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
 * Ожидает указанный дочерний процесс и повторяет вызов при прерывании сигналом.
 * @param child PID, возвращённый функцией fork в родительском процессе.
 * @param status Указатель на int для записи закодированного статуса завершения.
 * @return 0 при успехе или -1 при ошибке waitpid с сообщением в stderr.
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
