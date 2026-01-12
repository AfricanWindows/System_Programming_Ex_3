#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_LINE 1024
#define MAX_ARGS 64

int main(void)
{
    char line[MAX_LINE];
    char *args[MAX_ARGS];
    char path[MAX_LINE];
    int status;

    while (1)
    {
        /* 1. Prompt */
        printf("mini-bash$ ");
        fflush(stdout);

        /* 2. Read input */
        if (!fgets(line, MAX_LINE, stdin))
            break;

        /* Remove newline */
        line[strcspn(line, "\n")] = '\0';

        /* 3. Initialize args */
        for (int j = 0; j < MAX_ARGS; j++)
            args[j] = NULL;

        /* 4. Tokenize */
        int i = 0;
        args[i] = strtok(line, " \t");
        while (args[i] != NULL && i < MAX_ARGS - 1)
        {
            args[++i] = strtok(NULL, " \t");
        }

        if (args[0] == NULL)
            continue; /* Empty line */

        /* 5. Internal command: exit */
        if (strcmp(args[0], "exit") == 0)
        {
            break;
        }

        /* 6. Internal command: cd */
        if (strcmp(args[0], "cd") == 0)
        {
            char *home = getenv("HOME");

            if (args[1] == NULL)
            {
                /* cd with no arguments → HOME */
                if (home == NULL || chdir(home) != 0)
                {
                    perror("cd failed");
                }
            }
            else
            {
                if (chdir(args[1]) != 0)
                {
                    perror("cd failed");
                }
            }
            continue;
        }

        /* 7. External command search */
        int found = 0;

        /* Case A: command contains '/' → treat as path */
        if (strchr(args[0], '/') != NULL)
        {
            strncpy(path, args[0], sizeof(path) - 1);
            path[sizeof(path) - 1] = '\0';

            if (access(path, X_OK) == 0)
                found = 1;
        }
        else
        {
            /* Case B: search in HOME */
            char *home = getenv("HOME");
            if (home)
            {
                snprintf(path, sizeof(path), "%s/%s", home, args[0]);
                if (access(path, X_OK) == 0)
                    found = 1;
            }

            /* Case C: search in /bin */
            if (!found)
            {
                snprintf(path, sizeof(path), "/bin/%s", args[0]);
                if (access(path, X_OK) == 0)
                    found = 1;
            }
        }

        if (!found)
        {
            printf("%s: Unknown Command\n", args[0]);
            continue;
        }

        /* 8. fork + exec */
        pid_t pid = fork();

        if (pid == 0)
        {
            execv(path, args);
            perror("Execution failed");
            exit(1);
        }
        else if (pid > 0)
        {
            if (waitpid(pid, &status, 0) < 0)
            {
                perror("waitpid failed");
            }
            else if (WIFEXITED(status))
            {
                printf("Command executed with return code %d\n",
                       WEXITSTATUS(status));
            }
        }
        else
        {
            perror("fork failed");
        }
    }

    return 0;
}
