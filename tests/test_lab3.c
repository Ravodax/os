#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { OUTPUT_SIZE = 8192, EXPECTED_INCREMENTS = 1000000 };

struct captured_output {
    char out[OUTPUT_SIZE];
    char err[OUTPUT_SIZE];
};

/**
 * Печатает сведения о неудачной проверке и завершает тесты.
 * @param expression Строка с проверенным выражением.
 * @param line Номер строки в этом файле.
 * @return Не возвращается. Завершает процесс с кодом EXIT_FAILURE.
 */
static _Noreturn void fail(const char *expression, int line)
{
    fprintf(stderr, "tests/test_lab3.c:%d: проверка не пройдена: %s\n",
            line, expression);
    exit(EXIT_FAILURE);
}

#define CHECK(expression)                         \
    do {                                          \
        if (!(expression)) {                      \
            fail(#expression, __LINE__);          \
        }                                         \
    } while (0)

/**
 * Читает содержимое временного файла в строковый буфер.
 * @param stream Файл с выводом дочернего процесса.
 * @param output Буфер размером OUTPUT_SIZE байт.
 * @return Без возвращаемого значения. При ошибке чтения или переполнении
 *         буфера завершает тесты с ошибкой.
 */
static void read_output(FILE *stream, char output[OUTPUT_SIZE])
{
    CHECK(fseek(stream, 0, SEEK_SET) == 0);
    size_t count = fread(output, 1, OUTPUT_SIZE - 1, stream);
    CHECK(!ferror(stream));
    CHECK(feof(stream) || fgetc(stream) == EOF);
    CHECK(!ferror(stream));
    output[count] = '\0';
}

/**
 * Запускает программу задания с заданным вводом и сохраняет её вывод.
 * @param task Имя исполняемого файла в каталоге build.
 * @param input Байты, передаваемые на стандартный ввод программы.
 * @param size Число байтов во входных данных.
 * @param output Буферы для stdout и stderr.
 * @return Без возвращаемого значения. При системной ошибке или ненулевом
 *         коде выхода завершает тесты с ошибкой.
 */
static void run_task(const char *task, const char *input, size_t size,
                     struct captured_output *output)
{
    char path[64];
    int length = snprintf(path, sizeof(path), "./build/%s", task);
    CHECK(length > 0 && (size_t)length < sizeof(path));

    FILE *in = tmpfile();
    FILE *out = tmpfile();
    FILE *err = tmpfile();
    CHECK(in != NULL && out != NULL && err != NULL);
    CHECK(fwrite(input, 1, size, in) == size);
    CHECK(fseek(in, 0, SEEK_SET) == 0);

    pid_t child = fork();
    CHECK(child >= 0);
    if (child == 0) {
        if (dup2(fileno(in), STDIN_FILENO) == -1 ||
            dup2(fileno(out), STDOUT_FILENO) == -1 ||
            dup2(fileno(err), STDERR_FILENO) == -1) {
            _exit(126);
        }
        close(fileno(in));
        close(fileno(out));
        close(fileno(err));
        execl(path, task, (char *)NULL);
        perror(path);
        _exit(127);
    }

    int status;
    pid_t waited;
    do {
        waited = waitpid(child, &status, 0);
    } while (waited == -1 && errno == EINTR);
    CHECK(waited == child);

    read_output(out, output->out);
    read_output(err, output->err);
    CHECK(fclose(in) == 0);
    CHECK(fclose(out) == 0);
    CHECK(fclose(err) == 0);

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "%s: код waitpid=%d\n%s", task, status, output->err);
        exit(EXIT_FAILURE);
    }
}

#define RUN(task, input, output) run_task(task, input, sizeof(input) - 1, output)

/**
 * Проверяет PID и PPID потомка и его код завершения 42.
 * @return Без возвращаемого значения. При несовпадении завершает тесты с ошибкой.
 */
static void test_child_status(void)
{
    struct captured_output output;
    RUN("task1", "", &output);

    intmax_t parent_pid, parent_ppid, child_pid, child_ppid;
    int status;
    int consumed = -1;
    CHECK(sscanf(output.out,
                 "parent: pid=%jd ppid=%jd\nchild: pid=%jd ppid=%jd\n"
                 "child exited with status=%d%n",
                 &parent_pid, &parent_ppid, &child_pid, &child_ppid,
                 &status, &consumed) == 5);
    CHECK(consumed >= 0 && strcmp(output.out + consumed, "\n") == 0);
    CHECK(parent_pid > 0 && parent_ppid > 0 && child_pid > 0);
    CHECK(child_pid != parent_pid && child_ppid == parent_pid);
    CHECK(status == 42);
}

/**
 * Проверяет шесть уникальных PID и все связи дерева процессов.
 * @return Без возвращаемого значения. При несовпадении завершает тесты с ошибкой.
 */
static void test_process_tree(void)
{
    static const char *const labels[] = {
        "parent", "process1", "process2", "process3", "process4", "process5"
    };
    static const size_t parents[] = { 0, 0, 0, 1, 1, 2 };
    enum { PROCESS_COUNT = sizeof(labels) / sizeof(labels[0]) };
    intmax_t pids[PROCESS_COUNT] = {0};
    intmax_t ppids[PROCESS_COUNT] = {0};

    struct captured_output output;
    RUN("task2", "", &output);

    const char *line = output.out;
    for (size_t row = 0; row < PROCESS_COUNT; ++row) {
        char label[16];
        intmax_t pid, ppid;
        int consumed = -1;
        CHECK(sscanf(line, "%15[^:]: pid=%jd ppid=%jd%n",
                     label, &pid, &ppid, &consumed) == 3);
        CHECK(consumed >= 0 && line[consumed] == '\n');
        CHECK(pid > 0 && ppid > 0);
        line += consumed + 1;

        size_t index = 0;
        while (index < PROCESS_COUNT && strcmp(labels[index], label) != 0) {
            ++index;
        }
        CHECK(index < PROCESS_COUNT);
        CHECK(pids[index] == 0);
        pids[index] = pid;
        ppids[index] = ppid;
    }
    CHECK(*line == '\0');

    for (size_t i = 0; i < PROCESS_COUNT; ++i) {
        for (size_t j = i + 1; j < PROCESS_COUNT; ++j) {
            CHECK(pids[i] != pids[j]);
        }
        if (i > 0) {
            CHECK(ppids[i] == pids[parents[i]]);
        }
    }
}

/**
 * Проверяет ожидание команды, передачу опций и выход по exit.
 * @return Без возвращаемого значения. При несовпадении завершает тесты с ошибкой.
 */
static void test_shell_waits_and_exits(void)
{
    const char input[] = "sh -c 'sleep 0.2; printf first'\n"
                         "printf '%s\\n' second\n"
                         "exit\n"
                         "printf ignored\n";
    struct captured_output output;
    RUN("task3", input, &output);
    CHECK(strcmp(output.out, "firstsecond\n") == 0);
    CHECK(output.err[0] == '\0');
}

/**
 * Проверяет кавычки, экранирование, пустые строки, длинный аргумент и конец ввода.
 * @return Без возвращаемого значения. При несовпадении завершает тесты с ошибкой.
 */
static void test_shell_quoting_and_eof(void)
{
    char argument[4097];
    memset(argument, 'x', sizeof(argument) - 1);
    argument[sizeof(argument) - 1] = '\0';

    char input[OUTPUT_SIZE];
    int length = snprintf(input, sizeof(input),
                          "\n \t\nprintf '[%%s]\\n' \"two words\" '' one\\ two pre\"fix\"\n"
                          "printf '%%s' %s", argument);
    CHECK(length > 0 && (size_t)length < sizeof(input));

    struct captured_output output;
    run_task("task3", input, (size_t)length, &output);
    const char prefix[] = "[two words]\n[]\n[one two]\n[prefix]\n";
    CHECK(strncmp(output.out, prefix, sizeof(prefix) - 1) == 0);
    CHECK(strcmp(output.out + sizeof(prefix) - 1, argument) == 0);
    CHECK(output.err[0] == '\0');

    RUN("task3", "", &output);
    CHECK(output.out[0] == '\0' && output.err[0] == '\0');
}

/**
 * Проверяет сообщения об ошибках команды и обработку следующей строки.
 * @return Без возвращаемого значения. При несовпадении завершает тесты с ошибкой.
 */
static void test_shell_recovers_from_errors(void)
{
    const char input[] = "printf 'missing quote\n"
                         "printf dangling\\\n"
                         "printf hidden\0text\n"
                         "/does-not-exist-lab3-test\n"
                         "false\n"
                         "printf recovered\n";
    struct captured_output output;
    RUN("task3", input, &output);
    CHECK(strcmp(output.out, "recovered") == 0);
    const char diagnostics[] = "invalid command syntax\n"
                               "invalid command syntax\n"
                               "invalid command syntax\n"
                               "/does-not-exist-lab3-test:";
    CHECK(strncmp(output.err, diagnostics, sizeof(diagnostics) - 1) == 0);
}

/**
 * Проверяет, что выведены пять различных идентификаторов потоков.
 * @return Без возвращаемого значения. При несовпадении завершает тесты с ошибкой.
 */
static void test_thread_ids(void)
{
    struct captured_output output;
    RUN("task4", "", &output);

    unsigned long ids[5];
    const char *line = output.out;
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
        int consumed = -1;
        CHECK(sscanf(line, "thread id=%lu%n", &ids[i], &consumed) == 1);
        CHECK(consumed >= 0 && line[consumed] == '\n');
        line += consumed + 1;
        for (size_t j = 0; j < i; ++j) {
            CHECK(ids[i] != ids[j]);
        }
    }
    CHECK(*line == '\0');
}

/**
 * Проверяет формат отчёта о гонке и целевое число инкрементов.
 * @return Без возвращаемого значения. При несовпадении завершает тесты с ошибкой.
 */
static void test_unsafe_counter_reports_counts(void)
{
    struct captured_output output;
    RUN("task5", "", &output);

    unsigned long actual, expected;
    int consumed = -1;
    CHECK(sscanf(output.out, "unsafe: actual=%lu expected=%lu%n",
                 &actual, &expected, &consumed) == 2);
    CHECK(consumed >= 0 && strcmp(output.out + consumed, "\n") == 0);
    CHECK(expected == EXPECTED_INCREMENTS);
}

/**
 * Проверяет точное значение счётчика для каждой из трёх блокировок.
 * @return Без возвращаемого значения. При несовпадении завершает тесты с ошибкой.
 */
static void test_synchronized_counters_match(void)
{
    static const char *const locks[] = { "mutex", "spinlock", "rwlock" };
    struct captured_output output;
    RUN("task6", "", &output);

    const char *line = output.out;
    for (size_t i = 0; i < sizeof(locks) / sizeof(locks[0]); ++i) {
        char label[16];
        unsigned long actual, expected;
        int consumed = -1;
        CHECK(sscanf(line, "%15[^:]: actual=%lu expected=%lu%n",
                     label, &actual, &expected, &consumed) == 3);
        CHECK(consumed >= 0 && line[consumed] == '\n');
        CHECK(strcmp(label, locks[i]) == 0);
        CHECK(actual == EXPECTED_INCREMENTS && expected == EXPECTED_INCREMENTS);
        line += consumed + 1;
    }
    CHECK(*line == '\0');
}

/**
 * Запускает восемь интеграционных тестов.
 * @return EXIT_SUCCESS после успешного прохождения всех проверок.
 *         При первой ошибке тест завершает процесс с EXIT_FAILURE.
 */
int main(void)
{
    test_child_status();
    test_process_tree();
    test_shell_waits_and_exits();
    test_shell_quoting_and_eof();
    test_shell_recovers_from_errors();
    test_thread_ids();
    test_unsafe_counter_reports_counts();
    test_synchronized_counters_match();
    puts("Пройдены все 8 интеграционных тестов.");
    return EXIT_SUCCESS;
}
