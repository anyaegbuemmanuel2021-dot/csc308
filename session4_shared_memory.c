/*
 * Practical Session 4: Shared Memory Programming
 * CSC 308 - Operating Systems | Week 8
 *
 * Compile: gcc session4_shared_memory.c -o session4_shm -lpthread
 * Run:     ./session4_shm
 *
 * Objective: Implement inter-process communication (IPC) using shared memory.
 * Parent writes data, child reads it. Semaphore controls access order.
 *
 * Key Functions: shmget, shmat, shmdt, shmctl(IPC_RMID)
 * Applications: Database servers, Web servers, Scientific computing, Real-time systems
 *
 * NOTE: Shared memory + semaphores = foundation of high-performance IPC in Linux.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <semaphore.h>

#define SHM_KEY      65   /* unique key for shared memory segment */
#define MSG_SIZE     256  /* max message size in bytes */

/*
 * Layout of the shared memory segment:
 * [ sem_t sem | char message[MSG_SIZE] ]
 * The semaphore lives inside shared memory so both processes can use it.
 */
typedef struct {
    sem_t sem;            /* synchronization semaphore (pshared=1 for cross-process) */
    int   data_ready;     /* flag: 1 = data written, 0 = not yet */
    char  message[MSG_SIZE];
    int   counter;        /* extra shared integer to demonstrate numeric data sharing */
} SharedMemory;

int main() {
    int shmid;
    SharedMemory *shm;

    /* Step 1: Create a shared memory segment using shmget() */
    key_t key = ftok(".", SHM_KEY);
    if (key == -1) {
        perror("ftok failed");
        exit(1);
    }

    shmid = shmget(key, sizeof(SharedMemory), IPC_CREAT | 0666);
    if (shmid == -1) {
        perror("shmget failed - could not create shared memory");
        exit(1);
    }
    printf("[Main] Shared memory created. SHMID = %d\n", shmid);

    /* Step 2: Attach shared memory to this process's address space using shmat() */
    shm = (SharedMemory *)shmat(shmid, NULL, 0);
    if (shm == (void *)-1) {
        perror("shmat failed - could not attach shared memory");
        shmctl(shmid, IPC_RMID, NULL);
        exit(1);
    }
    printf("[Main] Shared memory attached at address: %p\n\n", (void *)shm);

    /* Initialize shared data */
    memset(shm->message, 0, MSG_SIZE);
    shm->counter    = 0;
    shm->data_ready = 0;

    /* Step 4: Initialize semaphore inside shared memory
     * sem_init(sem, pshared=1, value=0)
     * pshared=1 means it's shared between PROCESSES (not just threads)
     * value=0 means child will block on sem_wait until parent calls sem_post
     */
    if (sem_init(&shm->sem, 1, 0) != 0) {
        perror("sem_init failed");
        shmdt(shm);
        shmctl(shmid, IPC_RMID, NULL);
        exit(1);
    }

    /* Fork: creates a child process */
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed");
        shmdt(shm);
        shmctl(shmid, IPC_RMID, NULL);
        exit(1);
    }

    /* ============ CHILD PROCESS: READER ============ */
    if (pid == 0) {
        printf("[Child  PID=%d] Started. Waiting for data from parent...\n", getpid());

        /* Step 4: Block until parent signals data is ready */
        sem_wait(&shm->sem);

        /* Step 3: Read data from shared memory */
        printf("[Child  PID=%d] Data received!\n", getpid());
        printf("[Child  PID=%d] Message : \"%s\"\n", getpid(), shm->message);
        printf("[Child  PID=%d] Counter : %d\n",    getpid(), shm->counter);

        /* Step 5: Detach shared memory (child does NOT delete it) */
        shmdt(shm);
        printf("[Child  PID=%d] Detached shared memory. Exiting.\n\n", getpid());
        exit(0);
    }

    /* ============ PARENT PROCESS: WRITER ============ */
    else {
        printf("[Parent PID=%d] Preparing data to write...\n", getpid());
        sleep(1);  /* brief pause to ensure child is waiting first */

        /* Step 3: Write data from parent into shared memory */
        strncpy(shm->message, "Hello from Parent via Shared Memory! IPC works.", MSG_SIZE - 1);
        shm->counter    = 42;
        shm->data_ready = 1;

        printf("[Parent PID=%d] Wrote to shared memory:\n", getpid());
        printf("[Parent PID=%d]   message = \"%s\"\n", getpid(), shm->message);
        printf("[Parent PID=%d]   counter = %d\n\n",  getpid(), shm->counter);

        /* Step 4: Signal child that data is ready */
        sem_post(&shm->sem);
        printf("[Parent PID=%d] Signal sent to child.\n", getpid());

        /* Wait for child process to finish */
        wait(NULL);
        printf("[Parent PID=%d] Child finished.\n", getpid());

        /* Step 5: Cleanup
         * shmdt()          - detach shared memory from this process
         * shmctl(IPC_RMID) - mark the segment for deletion (kernel removes it)
         */
        sem_destroy(&shm->sem);
        shmdt(shm);
        shmctl(shmid, IPC_RMID, NULL);

        printf("[Parent PID=%d] Shared memory destroyed. Cleanup complete.\n", getpid());
    }

    return 0;
}
