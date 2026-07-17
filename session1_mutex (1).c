/*
 * Practical Session 1: Mutex Lock Demonstration
 * CSC 308 - Operating Systems | Week 8
 *
 * Compile: gcc session1_mutex.c -o session1_mutex -lpthread
 * Run:     ./session1_mutex
 *
 * Objective: Demonstrate mutual exclusion using pthread mutex locks.
 * Compare counter results WITH and WITHOUT mutex to show race conditions.
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_THREADS  10
#define INCREMENTS   1000

long counter_safe   = 0;  /* protected by mutex */
long counter_unsafe = 0;  /* no protection - race condition */

pthread_mutex_t mutex;

/* Thread function: increments shared counter WITH mutex protection */
void *increment_safe(void *arg) {
    for (int i = 0; i < INCREMENTS; i++) {
        pthread_mutex_lock(&mutex);
        counter_safe++;
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

/* Thread function: increments shared counter WITHOUT any protection */
void *increment_unsafe(void *arg) {
    for (int i = 0; i < INCREMENTS; i++) {
        counter_unsafe++;  /* race condition here */
    }
    return NULL;
}

int main() {
    pthread_t threads[NUM_THREADS];

    /* Step 1: Initialize the mutex */
    pthread_mutex_init(&mutex, NULL);

    printf("=== WITH MUTEX ===\n");
    /* Step 2: Create threads that use mutex-protected increment */
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, increment_safe, NULL);

    /* Step 3: Wait for all threads to finish */
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("Expected value : %d\n", NUM_THREADS * INCREMENTS);
    printf("Actual (mutex) : %ld\n", counter_safe);
    printf("Result: %s\n\n", (counter_safe == NUM_THREADS * INCREMENTS) ? "CORRECT" : "WRONG");

    printf("=== WITHOUT MUTEX ===\n");
    /* Step 4: Create threads with NO protection */
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, increment_unsafe, NULL);

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("Expected value   : %d\n", NUM_THREADS * INCREMENTS);
    printf("Actual (no mutex): %ld\n", counter_unsafe);
    printf("Result: %s\n\n", (counter_unsafe == NUM_THREADS * INCREMENTS) ? "CORRECT (got lucky)" : "WRONG (race condition)");

    printf("NOTE: Run this multiple times without mutex - you'll get different wrong values.\n");

    /* Step 5: Destroy the mutex */
    pthread_mutex_destroy(&mutex);

    return 0;
}
