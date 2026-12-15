#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_ARGS 64

/* Виконується тільки в child */
static void exec_command(char **args)
{
    signal(SIGINT, SIG_DFL);

    for (int i = 0; args[i] != NULL; i++) {
        if (strcmp(args[i], ">") != 0) continue;
        if (i == 0 || args[i + 1] == NULL || args[i + 2] != NULL) {
            fprintf(stderr, "syntax error near >\n");
            _exit(2);
        }
        int fd = open(args[i + 1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd == -1) { perror("open"); _exit(EXIT_FAILURE); }
        if (dup2(fd, STDOUT_FILENO) == -1) { perror("dup2"); _exit(EXIT_FAILURE); }
        close(fd);
        args[i] = NULL;
        break;
    }

    execvp(args[0], args);
    perror("execvp");
    _exit(127);
}

static void wait_child(pid_t pid)
{
    int status;
    if (waitpid(pid, &status, 0) == -1) { perror("waitpid"); return; }
    if (WIFSIGNALED(status) && WTERMSIG(status) == SIGINT) printf("\n");
}

static void run_pipeline(char **left, char **right)
{
    int pipefd[2];
    if (pipe(pipefd) == -1) { perror("pipe"); return; }

    pid_t first = fork();
    if (first == -1) perror("fork");
    if (first == 0) {
        if (dup2(pipefd[1], STDOUT_FILENO) == -1) { perror("dup2"); _exit(1); }
        close(pipefd[0]);
        close(pipefd[1]);
        exec_command(left);
    }

    pid_t second = -1;
    if (first > 0) {
        second = fork();
        if (second == -1) perror("fork");
        if (second == 0) {
            if (dup2(pipefd[0], STDIN_FILENO) == -1) { perror("dup2"); _exit(1); }
            close(pipefd[0]);
            close(pipefd[1]);
            exec_command(right);
        }
    }

    close(pipefd[0]);
    close(pipefd[1]);
    if (first > 0) wait_child(first);
    if (second > 0) wait_child(second);
}

int main(void)
{
    char line[1024];
    signal(SIGINT, SIG_IGN);

    while (1) {
        printf("myshell> ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) break;

        char *args[MAX_ARGS];
        int count = 0, bar = -1, bars = 0;
        for (char *t = strtok(line, " \t\n"); t != NULL && count < MAX_ARGS - 1;
             t = strtok(NULL, " \t\n")) {
            if (strcmp(t, "|") == 0) { bar = count; bars++; }
            args[count++] = t;
        }
        args[count] = NULL;
        if (count == 0) continue;

        if (strcmp(args[0], "exit") == 0) break;

        if (strcmp(args[0], "cd") == 0) {
            const char *dir = args[1] ? args[1] : getenv("HOME");
            if (dir == NULL || chdir(dir) == -1) perror("cd");
            continue;
        }

        if (bars > 0) {
            if (bars > 1 || bar == 0 || bar == count - 1) {
                fprintf(stderr, "syntax error near |\n");
                continue;
            }
            args[bar] = NULL;
            run_pipeline(args, &args[bar + 1]);
            continue;
        }

        pid_t pid = fork();
        if (pid == -1) perror("fork");
        else if (pid == 0) exec_command(args);
        else wait_child(pid);
    }
    return EXIT_SUCCESS;
}
