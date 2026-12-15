#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int pipefd[2];
    if (pipe(pipefd) == -1) { perror("pipe"); return EXIT_FAILURE; }

    pid_t pid = fork();
    if (pid == -1) { perror("fork"); return EXIT_FAILURE; }

    if (pid == 0) {
#ifndef NO_CLOSE
        close(pipefd[1]);
#endif
        char buffer[128];
        ssize_t n;
        while ((n = read(pipefd[0], buffer, sizeof(buffer))) > 0)
            write(STDOUT_FILENO, buffer, (size_t)n);
        const char eof[] = "Child: EOF\n";
        write(STDOUT_FILENO, eof, sizeof(eof) - 1);
        _exit(EXIT_SUCCESS);
    }

    close(pipefd[0]);
    write(pipefd[1], "data\n", 5);
    close(pipefd[1]);
    waitpid(pid, NULL, 0);
    return EXIT_SUCCESS;
}
