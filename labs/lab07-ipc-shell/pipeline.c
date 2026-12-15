#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static pid_t start(int pipefd[2], int end, int target, char *const args[])
{
    pid_t pid = fork();
    if (pid == -1) { perror("fork"); return -1; }
    if (pid == 0) {
        if (dup2(pipefd[end], target) == -1) { perror("dup2"); _exit(EXIT_FAILURE); }
        close(pipefd[0]);
        close(pipefd[1]);
        execvp(args[0], args);
        perror("execvp");
        _exit(EXIT_FAILURE);
    }
    return pid;
}

int main(void)
{
    int pipefd[2];
    if (pipe(pipefd) == -1) { perror("pipe"); return EXIT_FAILURE; }

    char *left[] = {"ls", "-l", NULL};
    char *right[] = {"wc", "-l", NULL};
    pid_t c1 = start(pipefd, 1, STDOUT_FILENO, left);
    pid_t c2 = start(pipefd, 0, STDIN_FILENO, right);

    close(pipefd[0]);
    close(pipefd[1]);
    if (c1 > 0) waitpid(c1, NULL, 0);
    if (c2 > 0) waitpid(c2, NULL, 0);
    return (c1 > 0 && c2 > 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
