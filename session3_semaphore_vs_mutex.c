/*
 * Practical Session 3: Semaphore Implementation in C
 * CSC 308 - Operating Systems | Week 8
 *
 * Compile: gcc session3_semaphore_vs_mutex.c -o session3_sem_mutex -lpthread
 * Run:     ./session3_sem_mutex
 *
 * Objective: Compare mutex locks and semaphores for protecting shared resources.
 * Key demonstration: Counting semaphore allows N threads concurrently (mutex allows only 1).
 *
 * Key Takeaway: Semaphores are more flexible (counting), mutexes are simpler for binary exclusion.
 * Use counting semaphore for resource pools (databases, printers, connection pools).
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define NUM_THREADS    6   /* total threads to launch */
#define MAX_CONCURRENT 3   /* max threads allowed in counting semaphore region */

long counter_mutex = 0;
long counter_sem   = 0;
int  active_mutex  = 0;
int  active_sem    = 0;

pthread_mutex_t mutex;
sem_t counting_sem;

/* ---- MUTEX WORKER: only 1 thread in critical section at a time ---- */
void *mutex_worker(void *arg) {
    long tid = (long)arg;

    pthread_mutex_lock(&mutex);

    active_mutex++;
    counter_mutex++;
    printf("[MUTEX] Thread %ld ENTERED  | Active: %d | Counter: %ld\n",
           tid, active_mutex, counter_mutex);

    sleep(1);  /* simulate work inside critical section */

    active_mutex--;
    printf("[MUTEX] Thread %ld EXITING  | Active: %d\n", tid, active_mutex);

    pthread_mutex_unlock(&mutex);
    return NULL;
}

/* ---- SEMAPHORE WORKER: up to MAX_CONCURRENT threads simultaneously ---- */
void *semaphore_worker(void *arg) {
    long tid = (long)arg;

    sem_wait(&counting_sem);

    active_sem++;
    counter_sem++;
    printf("[COUNTING SEM] Thread %ld ENTERED  | Concurrent: %d | Counter: %ld\n",
           tid, active_sem, counter_sem);

    sleep(1);  /* same work time as mutex version */

    active_sem--;
    printf("[COUNTING SEM] Thread %ld EXITING  | Concurrent: %d\n", tid, active_sem);

    sem_post(&counting_sem);
    return NULL;
}

int main() {
    pthread_t threads[NUM_THREADS];

    /* Step 1: Initialize mutex and semaphores */
    pthread_mutex_init(&mutex, NULL);
    sem_init(&counting_sem, 0, MAX_CONCURRENT);  /* allow MAX_CONCURRENT at once */

    /* -------- PART A: MUTEX -------- */
    printf("========================================\n");
    printf(" MUTEX TEST: Only 1 thread at a time\n");
    printf(" (Notice how they queue up one-by-one)\n");
    printf("========================================\n");

    for (long i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, mutex_worker, (void *)i);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("\nMutex test done. Final counter: %ld\n\n", counter_mutex);

    /* -------- PART B: COUNTING SEMAPHORE -------- */
    printf("========================================\n");
    printf(" COUNTING SEMAPHORE TEST: Up to %d threads at a time\n", MAX_CONCURRENT);
    printf(" (Notice %d threads enter simultaneously)\n", MAX_CONCURRENT);
    printf("========================================\n");

    counter_sem = 0;
    active_sem  = 0;

    for (long i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, semaphore_worker, (void *)i);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("\nSemaphore test done. Final counter: %ld\n\n", counter_sem);

    /* -------- CONCLUSION -------- */
    printf("========================================\n");
    printf(" CONCLUSION\n");
    printf("========================================\n");
    printf("Mutex:             1 thread  at a time (binary exclusion)\n");
    printf("Counting Semaphore: %d threads at a time (resource pool)\n", MAX_CONCURRENT);
    printf("\nWhen to use counting semaphore:\n");
    printf("  - DB connection pools (limit to N connections)\n");
    printf("  - Printer spoolers (N printers available)\n");
    printf("  - Thread pool limiting\n");

    /* Step 5: Cleanup */
    pthread_mutex_destroy(&mutex);
    sem_destroy(&counting_sem);

    return 0;
}
