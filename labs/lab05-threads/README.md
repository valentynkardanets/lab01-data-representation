# Lab 5. Потоки, Race Conditions та Mutex

## Мета
Навчитися створювати POSIX threads, дослідити спільну пам’ять, отримати race condition, виправити її за допомогою mutex і розібрати deadlock.

## Середовище
-parse --show-toplevel)/labs/lab05-threads"Ubuntu 24.04, GCC 13.3.0, 2 логічні CPU, оптимізація 
`-O0`.
for f in *.c; do rm -f "${f%.c}"; done

Збірка: `gcc -Wall -Wextra -pthread program.c -o program`

## 1. Перший потік
Вивід: `Main: creating thread`, `Hello from worker thread!`, `Main: worker finished`.

- Програма створила один process.
- Після `pthread_create()` є два потоки: main і worker.
- Новий потік виконує `worker()`.
- `pthread_join()` чекає завершення потоку та звільняє його ресурси.
- Новий address space не створюється.

## 2. Декілька потоків
| Run | Порядок повідомлень |
|---|---|
| 1 | 1, 2, 3, 4 |
| 2 | 1, 2, 3, 4 |
| 3 | 1, 2, 3, 4 |
| 4 | 1, 3, 4, 2 |
| 5 | 2, 1, 3, 4 |

Порядок `pthread_create()` не гарантує порядок виконання чи завершення: коли потік отримає CPU, вирішує scheduler.

## 3. Спільна глобальна змінна
| Потік | Адреса value | Значення |
|---|---|---|
| Thread 1 | 0x5d2611bab014 | 100 |
| Thread 2 | 0x5d2611bab014 | 200 |
| Main | 0x5d2611bab014 | 200 |

Адреса однакова, бо потоки мають спільний address space. Фінальне значення залежить від того, хто записав останнім. У Lab 4 процеси після `fork()` мали окремі address spaces, тому зміни в одному не були видні в іншому.

## 4. Стеки потоків
| Потік | Адреса local |
|---|---|
| Thread 1 | 0x779161b67eb0 |
| Thread 2 | 0x779161366eb0 |

Глобальна змінна одна на процес, а `local` створюється окремо в стеку кожного потоку. Code, Data і Heap спільні; стек і регістри в кожного потоку власні.

## 5. Race condition
| Run | Expected | Actual |
|---|---|---|
| 1 | 2000000 | 2000000 |
| 2 | 2000000 | 1663805 |
| 3 | 2000000 | 1842556 |
| 4 | 2000000 | 1964476 |
| 5 | 2000000 | 1864832 |

Правильний результат у першому запуску не доводить коректність програми.

### Lost update
`counter++` складається з READ, ADD, WRITE. Якщо counter = 100 і два потоки прочитали це значення одночасно, обидва запишуть 101 замість очікуваних 102.

- Shared state: `counter`
- Concurrent writers: два потоки
- Critical operation: `counter++`

## 6. Машинні інструкції
Функція `increment` (`objdump -d -Mintel race`):
]633;E;echo '```asm';ebd8a451-0de9-48d5-9d0f-620b8ea0e3d6]633;C```asm
00000000000011a9 <increment>:
    11a9:	endbr64
    11ad:	push   rbp
    11ae:	mov    rbp,rsp
    11b1:	mov    QWORD PTR [rbp-0x18],rdi
    11b5:	mov    QWORD PTR [rbp-0x8],0x0
    11bd:	jmp    11d6 <increment+0x2d>
    11bf:	mov    rax,QWORD PTR [rip+0x2e52]        # 4018 <counter>
    11c6:	add    rax,0x1
    11ca:	mov    QWORD PTR [rip+0x2e47],rax        # 4018 <counter>
    11d1:	add    QWORD PTR [rbp-0x8],0x1
    11d6:	cmp    QWORD PTR [rbp-0x8],0xf423f
    11de:	jle    11bf <increment+0x16>
    11e0:	mov    eax,0x0
    11e5:	pop    rbp
    11e6:	ret
```
