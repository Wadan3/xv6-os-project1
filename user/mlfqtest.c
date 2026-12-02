#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

#define CHILDREN 3

static struct pinfo procs[NPROC];
static int bursts[CHILDREN] = {9, 2, 5};
static int test_confidence = 100;

struct event {
    int pid;
    int type;
    int tick;
};

static void
burn(int duration)
{
    uint start = uptime();

    while ((uint)uptime() - start < duration) {
        for (volatile int i = 0; i < 1000; i++) {
        }
    }
}


static void
multicore_test(void)
{
    int children[6];
    int starts[6];
    int ends[6];
    int fd[2];
    int gate[2];
    int failed = 0;
    int overlap = 0;

    printf("=== MULTICORE MLFQ TEST ===\n");

    if (pipe(fd) < 0 || pipe(gate) < 0)
        exit(1);

    for (int i = 0; i < 6; i++) {
        starts[i] = -1;
        ends[i] = -1;

        int pid = fork();

        if (pid < 0)
            exit(1);

        if (pid == 0) {
            struct event e;
            char ch;

            close(fd[0]);
            close(gate[1]);

            read(gate[0], &ch, 1);
            close(gate[0]);

            e.pid = getpid();
            e.type = 0;
            e.tick = uptime();

            write(fd[1], &e, sizeof(e));

            burn(30);

            e.type = 1;
            e.tick = uptime();

            write(fd[1], &e, sizeof(e));

            pause(2);
            burn(5);

            close(fd[1]);
            exit(0);
        }

        children[i] = pid;
    }

    close(gate[0]);
    close(gate[1]);
    close(fd[1]);

    struct event e;

    while (read(fd[0], &e, sizeof(e)) == sizeof(e)) {
        for (int i = 0; i < 6; i++) {
            if (children[i] == e.pid) {
                if (e.type == 0)
                    starts[i] = e.tick;
                else
                    ends[i] = e.tick;
            }
        }
    }

    close(fd[0]);

    for (int i = 0; i < 6; i++) {
        int status = -1;

        if (wait(&status) < 0 || status != 0)
            failed = 1;
    }

    printf("PID\tSTART\tEND\n");

    for (int i = 0; i < 6; i++) {
        printf("%d\t%d\t%d\n",
               children[i], starts[i], ends[i]);

        if (starts[i] < 0 || ends[i] < starts[i])
            failed = 1;

        for (int j = 0; j < i; j++) {
            if (starts[i] < ends[j] &&
                starts[j] < ends[i])
                overlap = 1;
        }
    }

    if (overlap)
        printf("PASS: Concurrent execution\n");
    else
        failed = 1;

    if (failed)
        printf("MULTICORE TEST FAILED\n");
    else
        printf("MULTICORE TEST PASSED\n");

    exit(failed);
}

static int
check_queue(int *children, int expected)
{
    int n = getprocs(procs, NPROC);
    int found = 0;

    printf("PID\tQUEUE\tWAIT\tBURST\tCONF\n");

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < CHILDREN; j++) {
            if (procs[i].pid == children[j]) {
                printf("%d\t%d\t%d\t%d\t%d\n",
                       procs[i].pid,
                       procs[i].queue,
                       procs[i].waiting_time,
                       procs[i].burst_time,
                       procs[i].confidence);

                if (procs[i].queue == expected &&
                    procs[i].burst_time == bursts[j] &&
                    procs[i].confidence == test_confidence)
                    found++;
            }
        }
    }

    if (found == CHILDREN) {
        printf("PASS: Children in queue %d\n", expected);
        return 0;
    }

    printf("FAIL: Queue or parameters\n");
    return -1;
}

int
main(int argc, char **argv)
{
    int children[CHILDREN];
    int fd[2];
    int failed = 0;
    int mode = 0;

    if (argc > 1 && strcmp(argv[1], "multi") == 0)
        multicore_test();

    if (argc > 1) {
        if (strcmp(argv[1], "sjf") == 0)
            mode = 1;
        else if (strcmp(argv[1], "confidence") == 0)
            mode = 3;
        else if (strcmp(argv[1], "aging") == 0)
            mode = 2;
        else if (strcmp(argv[1], "fcfs") != 0) {
            printf("Usage: mlfqtest fcfs|sjf|aging|multi|confidence\n");
            exit(1);
        }
    }

    if (mode == 3)
        test_confidence = 0;

    printf("=== MLFQ TEST ===\n");

    if (setburst(getpid(), 2, 101) == -1)
        printf("PASS: Invalid confidence\n");
    else
        failed = 1;

    if (setburst(getpid(), 0, 50) == -1)
        printf("PASS: Invalid burst\n");
    else
        failed = 1;

    if (pipe(fd) < 0)
        exit(1);

    for (int i = 0; i < CHILDREN; i++) {
        int pid = fork();

        if (pid < 0) {
            close(fd[0]);
            close(fd[1]);

            for (int j = 0; j < i; j++)
                wait(0);

            exit(1);
        }

        if (pid == 0) {
            struct event e;

            close(fd[0]);

            e.pid = getpid();
            e.type = 0;
            e.tick = uptime();

            write(fd[1], &e, sizeof(e));

            burn(18);

            e.type = 1;
            e.tick = uptime();

            write(fd[1], &e, sizeof(e));

            close(fd[1]);
            exit(0);
        }

        children[i] = pid;

        if (setburst(pid, bursts[i], test_confidence) < 0)
            failed = 1;

        burn(2);
    }

    close(fd[1]);

    printf("\nInitial queues:\n");

    if (check_queue(children, QUEUE_FCFS) < 0)
        failed = 1;

    if (mode >= 1) {
        printf("\nTesting first aging promotion...\n");

        for (int i = 0; i < 8; i++) {
            burn(100);
            printf("Progress: %d / 810 ticks\n", (i + 1) * 100);
        }

        burn(10);

        if (check_queue(children, QUEUE_SJF) < 0)
            failed = 1;
    }

    if (mode == 2) {
        printf("\nTesting second aging promotion...\n");

        burn(800);

        if (check_queue(children, QUEUE_RR) < 0)
            failed = 1;
    }

    printf("\nExecution events:\n");

    int order[CHILDREN];
    int started = 0;
    int finished = 0;
    int overlap = 0;
    struct event e;

    while (read(fd[0], &e, sizeof(e)) == sizeof(e)) {
        if (e.type == 0) {
            printf("START PID=%d TICK=%d\n",
                   e.pid, e.tick);

            if (started > finished)
                overlap = 1;

            if (started < CHILDREN)
                order[started++] = e.pid;
        } else {
            printf("END   PID=%d TICK=%d\n",
                   e.pid, e.tick);

            finished++;
        }
    }

    close(fd[0]);

    for (int i = 0; i < CHILDREN; i++) {
        int status = -1;
        if (wait(&status) < 0 || status != 0)
            failed = 1;
    }

    if (started != CHILDREN || finished != CHILDREN) {
        printf("FAIL: Missing execution events\n");
        failed = 1;
    } else if (mode == 0) {
        if (order[0] == children[0] &&
            order[1] == children[1] &&
            order[2] == children[2] &&
            !overlap)
            printf("PASS: FCFS execution order\n");
        else
            failed = 1;
    } else if (mode == 1) {
        if (order[0] == children[1] &&
            order[1] == children[2] &&
            order[2] == children[0] &&
            !overlap)
            printf("PASS: SJF execution order\n");
        else
            failed = 1;
    } else if (mode == 3) {
        if (order[0] == children[0] &&
            order[1] == children[2] &&
            order[2] == children[1] &&
            !overlap)
            printf("PASS: SJF confidence fallback\n");
        else
            failed = 1;
    } else {
        if (overlap)
            printf("PASS: Round Robin interleaving\n");
        else
            failed = 1;
    }

    if (failed)
        printf("\nMLFQ TEST FAILED\n");
    else
        printf("\nMLFQ TEST PASSED\n");

    exit(failed);
}
