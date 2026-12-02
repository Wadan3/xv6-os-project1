#include "kernel/types.h"
#include "user/user.h"

#define DURATION 150

struct result {
    int pid;
    int nice;
    uint64 counter;
};

int
main(int argc, char *argv[])
{
    int children[2];
    int nice_values[2] = {0, 5};
    int gate[2];
    int fd[2];
    int failed = 0;
    uint64 counters[2] = {0, 0};

    printf("=== CFS TEST ===\n");

    if (setnice(getpid(), -21) == -1)
        printf("PASS: Invalid nice -21\n");
    else
        failed = 1;

    if (setnice(getpid(), 20) == -1)
        printf("PASS: Invalid nice 20\n");
    else
        failed = 1;

    if (setnice(-1, 0) == -1)
        printf("PASS: Invalid PID\n");
    else
        failed = 1;

    if (pipe(gate) < 0 || pipe(fd) < 0)
        exit(1);

    for (int i = 0; i < 2; i++) {
        int pid = fork();

        if (pid < 0)
            exit(1);

        if (pid == 0) {
            uint deadline;
            volatile uint64 counter = 0;

            close(gate[1]);
            close(fd[0]);

            if (read(gate[0], &deadline,
                     sizeof(deadline)) != sizeof(deadline))
                exit(1);

            close(gate[0]);

            while ((int)(uptime() - deadline) < 0) {
                for (int j = 0; j < 10000; j++)
                    counter++;
            }

            struct result r;

            r.pid = getpid();
            r.nice = nice_values[i];
            r.counter = counter;

            write(fd[1], &r, sizeof(r));
            close(fd[1]);

            exit(0);
        }

        children[i] = pid;

        if (setnice(pid, nice_values[i]) != 0)
            failed = 1;
    }

    close(gate[0]);
    close(fd[1]);

    printf("Running CPU workload...\n");

    uint deadline = uptime() + DURATION;

    for (int i = 0; i < 2; i++)
        write(gate[1], &deadline, sizeof(deadline));

    close(gate[1]);

    printf("PID\tNICE\tCOUNTER\n");

    for (int i = 0; i < 2; i++) {
        struct result r;

        if (read(fd[0], &r, sizeof(r)) != sizeof(r)) {
            failed = 1;
            break;
        }

        printf("%d\t%d\t%lu\n",
               r.pid, r.nice, r.counter);

        for (int j = 0; j < 2; j++) {
            if (r.pid == children[j])
                counters[j] = r.counter;
        }
    }

    close(fd[0]);

    for (int i = 0; i < 2; i++) {
        int status = -1;

        if (wait(&status) < 0 || status != 0)
            failed = 1;
    }

    if (counters[0] == 0 || counters[1] == 0)
        failed = 1;
    else {
        uint64 ratio = counters[0] * 100 / counters[1];

        printf("\nObserved ratio x100: %lu\n", ratio);

        if (argc > 1 && strcmp(argv[1], "rr") == 0) {
            printf("Expected RR ratio x100: 100\n");

            if (ratio >= 70 && ratio <= 140)
                printf("PASS: RR fairness\n");
            else
                failed = 1;
        } else {
            printf("Expected CFS ratio x100: 306\n");

            if (ratio >= 220 && ratio <= 410)
                printf("PASS: Weighted CPU allocation\n");
            else
                failed = 1;
        }
    }

    if (failed)
        printf("TEST FAILED\n");
    else
        printf("TEST PASSED\n");

    exit(failed);
}
