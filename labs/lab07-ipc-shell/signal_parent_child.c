#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef USE_HANDLER
static void handle_sigterm(int signal_number)
{
    (void)signal_number;
    const char message[] = "Child: SIGTERM handled\n";
    write(STDOUT_FILENO, message, sizeof(message) - 1);
    _exit(EXIT_SUCCESS);
}
#endif

int main(void)
{
    pid_t pid = fork();
    if (pid == -1) { perror("fork"); return EXIT_FAILURE; }

    if (pid == 0) {
#ifdef USE_HANDLER
        struct sigaction action = {0};
        action.sa_handler = handle_sigterm;
        sigemptyset(&action.sa_mask);
        if (sigaction(SIGTERM, &action, NULL) == -1) _exit(EXIT_FAILURE);
#endif
        while (1) pause();
    }

    sleep(2);
    if (kill(pid, SIGTERM) == -1) { perror("kill"); return EXIT_FAILURE; }

    int status;
    if (waitpid(pid, &status, 0) == -1) { perror("waitpid"); return EXIT_FAILURE; }
    if (WIFSIGNALED(status))
        printf("Parent: child killed by signal %d\n", WTERMSIG(status));
    else if (WIFEXITED(status))
        printf("Parent: child exited with status %d\n", WEXITSTATUS(status));
    return EXIT_SUCCESS;
}
