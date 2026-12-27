"""Интеграционные тесты для шести программ лабораторной работы."""

import os
from pathlib import Path
import re
import subprocess
import unittest


BUILD = Path(__file__).resolve().parents[1] / "build"
EXPECTED_INCREMENTS = 1_000_000


def run_program(number: int, input_text: str = "") -> subprocess.CompletedProcess:
    """Запускает задание number с текстом input_text на стандартном вводе.

    Возвращает результат процесса с кодом выхода, stdout и stderr.

    Возбуждает OSError при ошибке запуска или TimeoutExpired через десять секунд.
    """
    return subprocess.run(
        [str(BUILD / f"task{number}")],
        input=input_text,
        capture_output=True,
        text=True,
        timeout=10,
        env={**os.environ, "LC_ALL": "C"},
    )


class LabTests(unittest.TestCase):
    """Проверяет поведение процессов, интерпретатора и потоков через запуск программ."""

    def completed(self, number: int, input_text: str = "") -> subprocess.CompletedProcess:
        """Запускает задание number с текстом input_text и возвращает результат процесса.

        Тест завершается ошибкой при ненулевом коде выхода программы.
        """
        result = run_program(number, input_text)
        self.assertEqual(result.returncode, 0, result.stderr)
        return result

    def test_child_status(self) -> None:
        """Проверяет связь PID и PPID и расшифрованный статус завершения потомка."""
        lines = self.completed(1).stdout.splitlines()
        self.assertEqual(len(lines), 3)
        parent = re.fullmatch(r"parent: pid=(\d+) ppid=(\d+)", lines[0])
        child = re.fullmatch(r"child: pid=(\d+) ppid=(\d+)", lines[1])
        self.assertIsNotNone(parent)
        self.assertIsNotNone(child)
        self.assertNotEqual(parent[1], child[1])
        self.assertEqual(parent[1], child[2])
        self.assertEqual(lines[2], "child exited with status=42")

    def test_process_tree(self) -> None:
        """Проверяет шесть уникальных PID и связи процессов с родителями."""
        lines = self.completed(2).stdout.splitlines()
        self.assertEqual(len(lines), 6)
        processes = {}
        for line in lines:
            match = re.fullmatch(r"(\w+): pid=(\d+) ppid=(\d+)", line)
            self.assertIsNotNone(match, line)
            label, pid, ppid = match.groups()
            self.assertNotIn(label, processes)
            processes[label] = (pid, ppid)

        relations = {
            "process1": "parent",
            "process2": "parent",
            "process3": "process1",
            "process4": "process1",
            "process5": "process2",
        }
        self.assertEqual(set(processes), {"parent", *relations})
        self.assertEqual(len({pid for pid, _ in processes.values()}), 6)
        for child, parent in relations.items():
            self.assertEqual(processes[child][1], processes[parent][0])

    def test_shell_waits_and_exits(self) -> None:
        """Проверяет порядок выполнения команд, передачу опций и команду exit."""
        result = self.completed(
            3,
            "sh -c 'sleep 0.2; printf first'\n"
            "printf '%s\\n' second\n"
            "exit\n"
            "printf ignored\n",
        )
        self.assertEqual(result.stdout, "firstsecond\n")
        self.assertEqual(result.stderr, "")

    def test_shell_quoting_and_eof(self) -> None:
        """Проверяет пустые строки, кавычки, экранирование, длинный ввод и конец файла."""
        long_argument = "x" * 4096
        result = self.completed(
            3,
            "\n \t\n"
            "printf '[%s]\\n' \"two words\" '' one\\ two pre\"fix\"\n"
            f"printf '%s' {long_argument}",
        )
        self.assertEqual(
            result.stdout, "[two words]\n[]\n[one two]\n[prefix]\n" + long_argument
        )
        self.assertEqual(result.stderr, "")
        self.assertEqual(self.completed(3).stdout, "")

    def test_shell_recovers_from_errors(self) -> None:
        """Проверяет обработку ошибок синтаксиса и запуска и продолжение работы."""
        result = self.completed(
            3,
            "printf 'missing quote\n"
            "printf dangling\\\n"
            "printf hidden\0text\n"
            "/does-not-exist-lab3-test\n"
            "false\n"
            "printf recovered\n",
        )
        self.assertEqual(result.stdout, "recovered")
        self.assertEqual(result.stderr.count("invalid command syntax"), 3)
        self.assertIn("/does-not-exist-lab3-test", result.stderr)

    def test_thread_ids(self) -> None:
        """Проверяет вывод пяти различных идентификаторов потоков POSIX."""
        lines = self.completed(4).stdout.splitlines()
        self.assertEqual(len(lines), 5)
        for line in lines:
            self.assertRegex(line, r"^thread id=\d+$")
        self.assertEqual(len(set(lines)), 5)

    def test_unsafe_counter_reports_counts(self) -> None:
        """Проверяет формат отчёта и ожидаемое число инкрементов при гонке."""
        self.assertRegex(
            self.completed(5).stdout,
            rf"\Aunsafe: actual=\d+ expected={EXPECTED_INCREMENTS}\n\Z",
        )

    def test_synchronized_counters_match(self) -> None:
        """Проверяет точное значение счётчика для каждой из трёх блокировок."""
        self.assertEqual(
            self.completed(6).stdout.splitlines(),
            [
                f"{lock}: actual={EXPECTED_INCREMENTS} expected={EXPECTED_INCREMENTS}"
                for lock in ("mutex", "spinlock", "rwlock")
            ],
        )
