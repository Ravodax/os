#include "processes.h"

#include <stdlib.h>

enum { PROCESS_COUNT = 6 };

static const char *const labels[PROCESS_COUNT] = {
    "parent", "process1", "process2", "process3", "process4", "process5"
};

static const int parent_index[PROCESS_COUNT] = { -1, 0, 0, 1, 1, 2 };

/**
 * Печатает данные текущего процесса, создаёт его прямых потомков и ожидает каждого.
 * @param index Индекс текущего процесса в массивах labels и parent_index.
 * @return EXIT_SUCCESS при успешном завершении всей ветви или EXIT_FAILURE
 *         при ошибке создания, вывода, ожидания или завершения потомка.
 */
static int run_process(int index)
{
    if (print_process(labels[index]) == -1) {
        perror("stdout");
        return EXIT_FAILURE;
    }

    pid_t children[PROCESS_COUNT - 1];
    size_t child_count = 0;
    int result = EXIT_SUCCESS;

    for (int candidate = index + 1; candidate < PROCESS_COUNT; ++candidate) {
        if (parent_index[candidate] != index) {
            continue;
        }

        pid_t child = fork();
        if (child == -1) {
            perror("fork");
            result = EXIT_FAILURE;
            break;
        }
        if (child == 0) {
            _exit(run_process(candidate));
        }
        children[child_count++] = child;
    }

    for (size_t i = 0; i < child_count; ++i) {
        int status;
        if (wait_for_child(children[i], &status) == -1 ||
            !WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS) {
            result = EXIT_FAILURE;
        }
    }
    return result;
}

/**
 * Запускает корневой узел дерева из шести процессов.
 * @return EXIT_SUCCESS после успешного завершения всех потомков или EXIT_FAILURE при ошибке.
 */
int main(void)
{
    return run_process(0);
}
