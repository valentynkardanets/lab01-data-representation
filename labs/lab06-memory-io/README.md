# Lab 6. Віртуальна пам’ять, File Descriptors та I/O

## Мета
Дослідити віртуальний адресний простір процесу, захист пам’яті, файлові дескриптори та POSIX I/O.

Середовище: GitHub Codespaces, Ubuntu, GCC 13.3.0, strace 6.8.

## 1. Адреси (memory_layout.c)
| Об’єкт | Run 1 | Run 2 | Run 3 |
|---|---|---|---|
| function | 0x648c2c66b1c9 | 0x571444feb1c9 | 0x580ac576b1c9 |
| initialized global | 0x648c2c66e010 | 0x571444fee010 | 0x580ac576e010 |
| uninitialized global | 0x648c2c66e01c | 0x571444fee01c | 0x580ac576e01c |
| static | 0x648c2c66e014 | 0x571444fee014 | 0x580ac576e014 |
| heap | 0x648c5b59b2a0 | 0x57144a1fb2a0 | 0x580ae6d8e2a0 |
| local (stack) | 0x7ffed96c0b1c | 0x7ffcc1cc49ec | 0x7fffb304906c |

Глобальні та static змінні розташовані поруч. Heap знаходиться в окремій області, стек значно вище. Між запусками адреси змінюються через ASLR. Усі ці адреси віртуальні, а не фізичні адреси RAM.

## 2. Memory map (/proc/PID/maps)
| Об’єкт | Адреса | Mapping | Права |
|---|---|---|---|
| main | 0x5c1d92f3b229 | 5c1d92f3b000-5c1d92f3c000, memory_maps | r-xp |
| global | 0x5c1d92f3e010 | 5c1d92f3e000-5c1d92f3f000, memory_maps | rw-p |
| heap | 0x5c1db6bc52a0 | 5c1db6bc5000-5c1db6be6000, [heap] | rw-p |
| stack | 0x7ffcf7d4151c | 7ffcf7d23000-7ffcf7d45000, [stack] | rw-p |

Також видно спільні бібліотеки libc.so.6 та ld-linux-x86-64.so.2.

r: читання, w: запис, x: виконання, p: приватне відображення. Коду не потрібен запис, а даним не потрібне виконання. Це захищає від випадкової або зловмисної зміни коду та виконання даних.

## 3. Page size
Розмір сторінки: 4096 байтів.

Для адреси 0x648c2c66e010: номер віртуальної сторінки 0x648c2c66e, offset 0x010 (16).

## 4. Heap і фізична пам’ять (100 MiB)
| Показник | До запису | Після запису |
|---|---|---|
| VmSize | 105092 kB | 105092 kB |
| VmRSS | 1788 kB | 104184 kB |

Після malloc віртуальний простір уже виділений (VmSize), але фізичні сторінки з’являються під час першого звернення. Тому зріс лише VmRSS.

## 5–6. Invalid memory access
Запис за адресою NULL завершився Segmentation fault (status 139). Фрагмент strace:

    --- SIGSEGV {si_signo=SIGSEGV, si_code=SEGV_MAPERR, si_addr=NULL} ---
    +++ killed by SIGSEGV (core dumped) +++

Адреса 0 не відображена в пам’ять процесу. MMU викликає fault, а kernel надсилає процесу SIGSEGV. Це захищає інші процеси та ОС. Помилка не означає, що RAM фізично зламана.

## 7. File descriptors
STDIN = 0 (ввід), STDOUT = 1 (вивід), STDERR = 2 (помилки).

У /proc/PID/fd дескриптори 0, 1, 2 вказують на /dev/pts/1 (псевдотермінал Codespace).

## 8. open_file.c
open() повернув 3:

    3 -> /workspaces/lab01-data-representation/labs/lab06-memory-io/example.txt

Pathname є назвою файла у файловій системі. File descriptor є числом, яким процес позначає вже відкритий файл. Значення 3 не гарантоване.

## 9. write()
Requested: 19 bytes, Written: 19 bytes.

Масив message знаходиться у віртуальній пам’яті процесу (стек). fd визначає відкритий файл, size задає кількість байтів. write() повертає кількість записаних байтів або -1. Записати може й менше, ніж просили.

## 10, 13. read() і strace

    openat(AT_FDCWD, "input.txt", O_RDONLY) = 3
    read(3, "Computer Systems", 16)         = 16
    write(1, "Computer Systems", 16)        = 16
    read(3, "\nOperating Syste", 16)        = 16
    write(1, "\nOperating Syste", 16)       = 16
    read(3, "ms\n", 16)                     = 3
    write(1, "ms\n", 3)                     = 3
    read(3, "", 16)                         = 0
    close(3)                                = 0

read() повертає кількість байтів, 0 означає кінець файла, -1 означає помилку.

## 11–12. File offset та lseek
| Варіант | First | Second |
|---|---|---|
| без lseek | Compu | ter S |
| з lseek(fd, 0, SEEK_SET) | Compu | Compu |

read() зсуває file offset. lseek() повернув його на початок. Sequential access читає дані по порядку, random access дозволяє перейти в потрібну позицію.

## 14. stdout та stderr
Після ./streams > normal.txt на екрані залишився лише "Error output", а "Normal output" потрапив у файл. Shell перенаправив fd 1, а fd 2 не змінив. Код програми змінювати не потрібно.

## 15–16. Буферизація
| Варіант | Порядок викликів write |
|---|---|
| без fflush | write(1,"D",1), потім write(1,"ABC",3) |
| з fflush | write(1,"ABC",3), потім write(1,"D",1) |

printf() накопичує дані в буфері stdio, а write() одразу звертається до kernel. fflush(stdout) передає вміст буфера в kernel перед записом D.

## Фінальне завдання: file_copy
Програма використовує open, read, write, close, обробляє partial write та помилки.

| Перевірка | Результат |
|---|---|
| текстовий файл | cmp = 0 |
| бінарний файл | cmp = 0 |
| неіснуючий source | No such file or directory, status 1 |

Фрагмент strace:

    openat(AT_FDCWD, "source.txt", O_RDONLY) = 3
    openat(AT_FDCWD, "destination.txt", O_WRONLY|O_CREAT|O_TRUNC, 0644) = 4
    read(3, "Operating Systems\nComputer Archi"..., 4096) = 40
    write(4, "Operating Systems\nComputer Archi"..., 40) = 40
    read(3, "", 4096) = 0
    close(3) = 0
    close(4) = 0

Текстові та бінарні файли копіюються однаково, бо програма працює з байтами.

## Data path

    SOURCE FILE
        | read()
    Kernel
        |
    Process virtual memory: buffer[4096]
        |
    Kernel
        | write()
    DESTINATION FILE

## Інтеграційне питання
buffer складається з віртуальних адрес на сторінках пам’яті процесу, MMU перетворює їх на фізичні. read() є system call: керування переходить до kernel, який за fd знаходить відкритий файл, отримує дані та копіює їх у buffer.

## Контрольні питання
1. Virtual address: адреса в адресному просторі процесу.
2. Вона перетворюється MMU на physical address, тобто адресу в RAM.
3. Virtual address space: набір адрес, доступний процесу.
4. Кожен процес має власні таблиці сторінок.
5. Page: блок віртуальної пам’яті фіксованого розміру.
6. Page frame: блок фізичної пам’яті такого ж розміру.
7. Page table: таблиця відповідності сторінок і фреймів.
8. MMU перетворює адреси та перевіряє права доступу.
9. TLB: кеш перетворень адрес.
10. TLB miss: перетворення немає в кеші; page fault: сторінку не можна використати без втручання kernel.
11. Page fault: виняток при зверненні до відсутньої або забороненої сторінки.
12. Ні, це може бути звичайне виділення сторінки при першому зверненні.
13. Процес не бачить чужу пам’ять без спеціального відображення.
14. r: читання, w: запис, x: виконання.
15. Заборона запису захищає код від змін.
16. Фізична пам’ять часто виділяється лише під час першого звернення.
17. File descriptor: число, що позначає відкритий ресурс.
18. Pathname: ім’я файла; fd: посилання процесу на відкритий файл.
19. stdin, stdout, stderr.
20. open() відкриває файл і повертає fd.
21. read() повертає кількість байтів, 0 або -1.
22. read() == 0: кінець файла (за ненульового розміру запиту).
23. write() повертає кількість записаних байтів або -1.
24. Без обробки partial write частина даних може загубитися.
25. File offset: поточна позиція у відкритому файлі.
26. lseek() змінює file offset.
27. FILE * є об’єктом бібліотеки C з буфером, fd є числом POSIX.
28. printf() спочатку записує в буфер.
29. Buffering: накопичення даних перед передачею.
30. fflush() передає буфер виводу в kernel.
31. Shell змінює fd 1 до запуску програми.
32. file_copy копіює байти й не залежить від формату.
33. Buffer знаходиться у віртуальній пам’яті процесу, а фізично у фреймах RAM (також може кешуватися CPU).
34. Процес передає fd та адресу buffer через system call, а kernel виконує I/O.

## Висновок
Процес працює з віртуальними адресами, а фізична пам’ять виділяється за потреби. Захист пам’яті зупиняє некоректний доступ. Файли та термінал доступні через file descriptors. Буферизація впливає на порядок виводу, а file_copy коректно копіює текстові та бінарні файли.
