#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

static struct pinfo processes[NPROC];

static char *
state_name(int state)
{
    switch (state) {
        case 0: return "UNUSED";
        case 1: return "USED";
        case 2: return "SLEEPING";
        case 3: return "RUNNABLE";
        case 4: return "RUNNING";
        case 5: return "ZOMBIE";
        default: return "UNKNOWN";
    }
}

int
main(void)
{
    int n = getprocs(processes, NPROC);

    if (n < 0) {
        printf("getprocs failed\n");
        exit(1);
    }

    printf("PID\tPPID\tSTATE\t\tSIZE\tQUEUE\tWAIT\tBURST\tCONF\tNAME\n");

    for (int i = 0; i < n; i++) {
        printf("%d\t%d\t%s\t%lu\t%d\t%d\t%d\t%d\t%s\n",
               processes[i].pid,
               processes[i].ppid,
               state_name(processes[i].state),
               processes[i].sz,
               processes[i].queue,
               processes[i].waiting_time,
               processes[i].burst_time,
               processes[i].confidence,
               processes[i].name);
    }

    exit(0);
}
