#include "processes.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/**
 * Split a line into arguments in place, handling quotes and backslash escapes.
 * @param line Writable, NUL-terminated command line.
 * @param arguments Output array with room for at least strlen(line) + 1 pointers.
 * @return 0 on success or -1 for an unterminated quote or dangling escape.
 */
static int parse_command(char *line, char **arguments)
{
    char *read = line;
    char *write = line;
    size_t count = 0;

    while (*read != '\0') {
        if (isspace((unsigned char)*read)) {
            ++read;
            continue;
        }

        arguments[count++] = write;
        char quote = '\0';
        while (*read != '\0') {
            char current = *read++;
            if (quote == '\0' && isspace((unsigned char)current)) {
                break;
            }
            if (current == quote) {
                quote = '\0';
            } else if (current == '\\' && quote != '\'') {
                if (*read == '\0' || *read == '\n') {
                    return -1;
                }
                *write++ = *read++;
            } else if (quote == '\0' && (current == '\'' || current == '"')) {
                quote = current;
            } else {
                *write++ = current;
            }
        }
        if (quote != '\0') {
            return -1;
        }
        *write++ = '\0';
    }
    arguments[count] = NULL;
    return 0;
}

/**
 * Execute an external command in a child and wait for it to finish.
 * @param arguments NULL-terminated vector beginning with the program name.
 * @return None. Fork, exec and wait errors are reported to stderr.
 */
static void run_command(char **arguments)
{
    pid_t child = fork();
    if (child == -1) {
        perror("fork");
        return;
    }
    if (child == 0) {
        execvp(arguments[0], arguments);
        int exit_code = errno == ENOENT ? 127 : 126;
        perror(arguments[0]);
        _exit(exit_code);
    }

    int status;
    wait_for_child(child, &status);
}

/**
 * Read and execute commands until a standalone exit command or EOF.
 * @return EXIT_SUCCESS on normal exit or EXIT_FAILURE on an I/O or allocation
 *         error. Malformed commands are reported and skipped.
 */
int main(void)
{
    if (setvbuf(stdin, NULL, _IONBF, 0) != 0) {
        fputs("cannot disable input buffering\n", stderr);
        return EXIT_FAILURE;
    }
    int interactive = isatty(STDIN_FILENO);
    char *line = NULL;
    size_t capacity = 0;
    int result = EXIT_SUCCESS;

    for (;;) {
        if (interactive && (fputs("lab3$ ", stdout) == EOF || fflush(stdout) == EOF)) {
            perror("stdout");
            result = EXIT_FAILURE;
            break;
        }

        ssize_t length = getline(&line, &capacity, stdin);
        if (length == -1) {
            if (!feof(stdin)) {
                perror("getline");
                result = EXIT_FAILURE;
            }
            break;
        }

        char **arguments = calloc((size_t)length + 1, sizeof(*arguments));
        if (arguments == NULL) {
            perror("calloc");
            result = EXIT_FAILURE;
            break;
        }

        if (memchr(line, '\0', (size_t)length) != NULL ||
            parse_command(line, arguments) == -1) {
            fputs("invalid command syntax\n", stderr);
        } else if (arguments[0] != NULL) {
            if (strcmp(arguments[0], "exit") == 0 && arguments[1] == NULL) {
                free(arguments);
                break;
            }
            run_command(arguments);
        }
        free(arguments);
    }

    free(line);
    return result;
}
