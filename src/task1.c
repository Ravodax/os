#include "processes.h"

#include <stdlib.h>

/**
 * Создаёт дочерний процесс, печатает PID и PPID обоих процессов и статус потомка.
 * @return EXIT_SUCCESS при получении ожидаемого кода потомка. Возвращает
 *         EXIT_FAILURE при системной ошибке, ошибке вывода или неожиданном
 *         статусе потомка. При завершении по сигналу печатает его номер.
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
