#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

#define CHILDREN 3

static struct pinfo procs[NPROC];

int
main(void)
{
    int children[CHILDREN];
    int parent = getpid();
    int found = 0;
    int failed = 0;
    int n;

    printf("=== getprocs test ===\n");
    printf("Parent PID: %d\n", parent);
int fd[2];

if (pipe(fd) < 0) {
    printf("pipe failed\n");
    exit(1);
}
    for (int i = 0; i < CHILDREN; i++) {
        int pid = fork();

        if (pid < 0) {
            printf("fork failed\n");

            for (int j = 0; j < i; j++)
                kill(children[j]);

            for (int j = 0; j < i; j++)
                wait(0);

            exit(1);
        }

      if (pid == 0) {
    char ch;

    close(fd[1]);
    read(fd[0], &ch, 1);
    close(fd[0]);

    exit(0);
}

        children[i] = pid;
    }

    close(fd[0]);
pause(5);

    n = getprocs(procs, NPROC);

    if (n < 0) {
        printf("FAIL: getprocs\n");
        failed = 1;
    }

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < CHILDREN; j++) {
            if (procs[i].pid == children[j] &&
                procs[i].ppid == parent &&
                procs[i].state == 2) {

                printf("PASS: Child PID=%d PPID=%d SLEEPING\n",
                       procs[i].pid, procs[i].ppid);

                found++;
            }
        }
    }

    if (found == CHILDREN)
        printf("PASS: All children found\n");
    else {
        printf("FAIL: Missing children\n");
        failed = 1;
    }

    if (getprocs(procs, 1) == 1)
        printf("PASS: max=1\n");
    else {
        printf("FAIL: max=1\n");
        failed = 1;
    }

    if (n > 0 && getprocs(procs, NPROC + 10) == n)
        printf("PASS: Large max\n");
    else {
        printf("FAIL: Large max\n");
        failed = 1;
    }

    if (getprocs(procs, -1) == -1)
        printf("PASS: Negative max\n");
    else {
        printf("FAIL: Negative max\n");
        failed = 1;
    }

    if (getprocs(0, 10) == -1)
        printf("PASS: Invalid address\n");
    else {
        printf("FAIL: Invalid address\n");
        failed = 1;
    }

    printf("\n=== ps output ===\n");

    int pid = fork();

    if (pid == 0) {
        char *args[] = {"ps", 0};
        exec("ps", args);
        exit(1);
    }

    if (pid < 0) {
        printf("FAIL: Cannot run ps\n");
        failed = 1;
    } else {
        int status;
        wait(&status);

        if (status != 0)
            failed = 1;
    }

      close(fd[1]);

    for (int i = 0; i < CHILDREN; i++) {
        wait(0);
    }

    if (failed) {
        printf("\nSome tests failed.\n");
    } else {
        printf("\nAll tests passed.\n");
    }

    exit(failed);
} 
