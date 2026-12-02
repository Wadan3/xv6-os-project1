#define NPROC       64                // maximum number of processes
#define NCPU        8                 // maximum number of CPUs
#define NOFILE      16                // open files per process
#define NFILE       100               // open files per system
#define NINODE      50                // maximum number of active i-nodes
#define NDEV        10                // maximum major device number
#define ROOTDEV     1                 // device number of file system root disk
#define MAXARG      32                // max exec arguments
#define MAXOPBLOCKS 10                // max # of blocks any FS op writes
#define LOGBLOCKS   (MAXOPBLOCKS * 3) // max data blocks in on-disk log
#define NBUF        (MAXOPBLOCKS * 3) // size of disk block cache
#define FSSIZE      2000              // size of file system in blocks
#define MAXPATH     128               // maximum file path name
#define USERSTACK   1                 // user stack pages
// MLFQ scheduling parameters
#define QUEUE_RR 1
#define QUEUE_SJF 2
#define QUEUE_FCFS 3

#define RR_QUANTUM 5
#define AGING_THRESHOLD 800

#define DEFAULT_BURST 2
#define DEFAULT_CONFIDENCE 50

// CFS scheduling parameters
#define NICE_MIN          -20
#define NICE_MAX           19
#define DEFAULT_NICE        0
#define DEFAULT_WEIGHT   1024
#define CFS_PERIOD         12
#define CFS_MIN_GRAN        2
#define CFS_SCALE        1000
