# Lab 7. Pipes, Redirection, Signals та Mini-Shell

## Мета
Поєднати процеси, файлові дескриптори, pipes та signals у власному mini-shell.

Середовище: GitHub Codespaces, Ubuntu, GCC, strace.

## 1. Pipe
pipe() повертає два дескриптори: pipefd[0] для читання (3) та pipefd[1] для запису (4). Pipe не є звичайним файлом: це буфер у kernel. Доступ до нього йде через дескриптори, тому працюють read() і write().

pipe_basic вивів: Received: Hello through pipe!

## 2. Pipe між процесами
| Етап | Parent | Child |
|---|---|---|
| після fork() | 3 read, 4 write | 3 read, 4 write |
| після close() | 4 write | 3 read |

Child отримав: Message from parent.

## 3. Незакритий write end і EOF
| Варіант | Результат |
|---|---|
| write end закрито | data, Child: EOF |
| write end не закрито в child | data, програма зависла (timeout, status 124) |

read() повертає EOF лише коли pipe порожній і всі write ends закриті. Порожній pipe з відкритим writer змушує reader чекати.

## 4. strace pipe

    pipe2([3, 4], 0)                      = 0
    clone(...)                            = 3748
    [3747] close(3)                       = 0
    [3747] write(4, "Message from parent\n", 20) = 20
    [3748] close(4)                       = 0
    [3747] close(4)                       = 0
    [3748] read(3, "Message from parent\n", 127) = 20
    [3747] wait4(3748, ...)               = 3748

## 5. dup2()
| Дескриптор | До | Після dup2 і close |
|---|---|---|
| 1 | термінал | redirected.txt |
| 3 | redirected.txt | закритий |

dup2(fd, 1) робить дескриптор 1 копією fd. Код printf() не змінюється, змінюється ресурс stdout.

## 6. exec() і redirection
Child відкриває ls-output.txt, виконує dup2() на stdout і запускає ls -l через execvp(). Parent чекає через waitpid(). У самому списку ls-output.txt має розмір 0, бо був створений до того, як ls записав результат.

## 7. Pipeline ls -l | wc -l
pipeline вивів 21, команда shell теж 21.

| Процес | fd 0 | fd 1 |
|---|---|---|
| Child 1 (ls) | термінал | pipe write |
| Child 2 (wc) | pipe read | термінал |
| Parent | термінал | термінал |

Усі три процеси закривають початкові дескриптори 3 і 4. Інакше wc може не отримати EOF.

## 8. Signals
| Дослід | Результат |
|---|---|
| SIGINT з handler | "SIGINT received", процес живий |
| SIGKILL | процес знищений, status 137 (128 + 9) |
| SIGTERM, default | child завершений сигналом 15 |
| SIGTERM з handler | "Child: SIGTERM handled", exit status 0 |

SIGINT зазвичай надходить від Ctrl+C. SIGTERM просить завершитися і його можна обробити. SIGKILL не можна перехопити, заблокувати чи ігнорувати: kernel завжди повинен мати змогу зупинити процес. SIGCHLD повідомляє parent про зміну стану child. kill() означає надсилання сигналу. У handler використано write(), бо він async-signal-safe.

## 9. Архітектура mini-shell
1. Вивести myshell> та прочитати рядок через fgets().
2. Розділити на аргументи через strtok().
3. exit та cd виконати в самому shell.
4. Для команди: fork(), execvp() у child, waitpid() у parent.
5. Для >: open(), dup2(), close() перед execvp().
6. Для |: pipe(), два fork(), dup2(), закриття дескрипторів, два waitpid().

cd повинен бути built-in: chdir() у child змінив би каталог тільки child, а shell залишився б у старому. Обмеження parser: навколо > та | потрібні пробіли, підтримується одна pipe, лапки не обробляються.

## 10. Перевірка mini-shell
| Команда | Результат |
|---|---|
| pwd | каталог lab07-ipc-shell |
| echo Hello Systems | Hello Systems |
| echo hello > output.txt, cat output.txt | hello |
| ls -l \| wc -l | 22 |
| bad_command | execvp: No such file or directory, shell працює далі |
| cd /tmp, pwd | /tmp |
| sleep 30, Ctrl+C | команда перервана, shell залишився |
| echo still-running | still-running |

Shell ігнорує SIGINT, а child перед exec відновлює SIG_DFL.

## 11. strace mini-shell
Скорочений фрагмент (невдалі пошуки execve в PATH пропущено):

    openat(AT_FDCWD, "output.txt", O_WRONLY|O_CREAT|O_TRUNC, 0644) = 3
    dup2(3, 1)                              = 1
    close(3)                                = 0
    execve("/usr/bin/echo", ["echo", "hello"], ...) = 0

    pipe2([3, 4], 0)                        = 0
    [3866] dup2(4, 1)                       = 1
    [3867] dup2(3, 0)                       = 0
    [3866] execve("/usr/bin/ls", ["ls"], ...)      = 0
    [3867] execve("/usr/bin/wc", ["wc", "-l"], ...) = 0
    wait4(3866, ...)                        = 3866
    wait4(3867, ...)                        = 3867

Численні ENOENT перед /usr/bin виникають, бо execvp() по черзі перевіряє каталоги з PATH.

## Контрольні питання
1. IPC: обмін даними та повідомленнями між процесами.
2. pipe() створює односпрямований канал у kernel.
3. pipefd[0]: кінець для читання.
4. pipefd[1]: кінець для запису.
5. Кінці pipe є файловими дескрипторами.
6. Child отримує копії дескрипторів parent.
7. Щоб коректно працювали EOF та SIGPIPE і не витрачалися дескриптори.
8. EOF: pipe порожній і всі write ends закриті.
9. Reader може чекати нескінченно.
10. dup2() робить один дескриптор копією іншого.
11. Для > файл відкривають і через dup2() підключають до fd 1.
12. Програма пише у fd 1 і не залежить від того, куди він веде.
13. Створити pipe, два child, перенаправити їх і виконати exec.
14. У першої програми stdout (1) на write end.
15. У другої програми stdin (0) на read end.
16. Signal: асинхронне повідомлення процесу про подію.
17. Signal повідомляє про подію, pipe передає потік байтів.
18. kill() надсилає сигнал.
19. SIGTERM можна обробити, SIGKILL ні.
20. Щоб ОС завжди могла завершити процес.
21. SIGINT: переривання з клавіатури (Ctrl+C).
22. printf() не є async-signal-safe.
23. Функція, яку безпечно викликати із signal handler.
24. Shell є звичайною програмою, яка використовує system calls.
25. fork() створює child для команди.
26. exec() замінює програму процесу новою.
27. waitpid() чекає child і отримує його статус.
28. cd має змінити каталог самого shell.
29. exit має завершити саме shell.
30. system() приховує fork, exec і wait, запускаючи інший shell.
31. Після exec() дескриптори лишаються відкритими, якщо не встановлено FD_CLOEXEC.
32. pipe() дає канал, fork() копіює дескриптори, dup2() підключає їх до stdin та stdout.
33. Це окремі процеси, які планує ОС.
34. Writer отримує SIGPIPE, а якщо сигнал ігнорується, write() повертає EPIPE.
35. Parent закриває обидва кінці pipe і чекає обох child.

## Висновок
Shell поєднує fork, exec, waitpid, dup2 та pipe. Redirection і pipeline працюють через заміну файлових дескрипторів без змін у самих програмах. Правильне закриття дескрипторів потрібне для EOF, а налаштування signals дозволяє перервати команду, не завершуючи shell.
