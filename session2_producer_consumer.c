/*
 * Practical Session 2: Producer-Consumer Simulation
 * CSC 308 - Operating Systems | Week 8
 *
 * Compile: gcc session2_producer_consumer.c -o session2_prod_cons -lpthread
 * Run:     ./session2_prod_cons
 *
 * Objective: Implement the Producer-Consumer problem using POSIX semaphores.
 * Uses three semaphores: mutex(1), empty(N), full(0)
 *
 * Key Functions: sem_init, sem_wait, sem_post, sem_destroy
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define BUFFER_SIZE 5   /* circular buffer capacity */
#define NUM_ITEMS   10  /* total items to produce/consume */

int buffer[BUFFER_SIZE];
int in  = 0;   /* next write position */
int out = 0;   /* next read position */

/* Three semaphores as specified in the slides */
sem_t mutex_sem;   /* binary - mutual exclusion for buffer access (init=1) */
sem_t empty_sem;   /* counts empty slots available (init=BUFFER_SIZE)      */
sem_t full_sem;    /* counts filled slots available (init=0)               */

/* -------- PRODUCER THREAD -------- */
void *producer(void *arg) {
    for (int i = 0; i < NUM_ITEMS; i++) {
        int item = i + 1;

        /* Wait for an empty slot */
        sem_wait(&empty_sem);
        /* Lock buffer access */
        sem_wait(&mutex_sem);

        /* --- Critical Section --- */
        buffer[in] = item;
        printf("[Producer] Produced item %2d -> buffer[%d]  ", item, in);
        in = (in + 1) % BUFFER_SIZE;

        /* Show buffer state */
        int full_count;
        sem_getvalue(&full_sem, &full_count);
        printf("(Buffer slots filled: %d/%d)\n", full_count + 1, BUFFER_SIZE);
        /* --- End Critical Section --- */

        sem_post(&mutex_sem);
        /* Signal that one more slot is full */
        sem_post(&full_sem);

        sleep(1);  /* simulate production time */
    }
    return NULL;
}

/* -------- CONSUMER THREAD -------- */
void *consumer(void *arg) {
    for (int i = 0; i < NUM_ITEMS; i++) {
        /* Wait for a filled slot */
        sem_wait(&full_sem);
        /* Lock buffer access */
        sem_wait(&mutex_sem);

        /* --- Critical Section --- */
        int item = buffer[out];
        printf("[Consumer] Consumed item %2d <- buffer[%d]  ", item, out);
        out = (out + 1) % BUFFER_SIZE;

        int empty_count;
        sem_getvalue(&empty_sem, &empty_count);
        printf("(Buffer slots empty: %d/%d)\n", empty_count + 1, BUFFER_SIZE);
        /* --- End Critical Section --- */

        sem_post(&mutex_sem);
        /* Signal that one more slot is empty */
        sem_post(&empty_sem);

        sleep(2);  /* consumer is slower than producer - observe buffer filling */
    }
    return NULL;
}

int main() {
    pthread_t prod_thread, cons_thread;

    printf("Buffer size: %d | Items to process: %d\n", BUFFER_SIZE, NUM_ITEMS);
    printf("Producer speed: 1s/item | Consumer speed: 2s/item\n");
    printf("Observe buffer filling up as producer outpaces consumer.\n\n");

    /* Step 1: Initialize semaphores */
    sem_init(&mutex_sem, 0, 1);            /* mutex starts at 1 (unlocked)       */
    sem_init(&empty_sem, 0, BUFFER_SIZE);  /* all slots start empty              */
    sem_init(&full_sem,  0, 0);            /* no filled slots at start           */

    /* Step 2: Create producer and consumer threads */
    pthread_create(&prod_thread, NULL, producer, NULL);
    pthread_create(&cons_thread, NULL, consumer, NULL);

    /* Step 3: Wait for both to finish */
    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    /* Step 4: Cleanup semaphores */
    sem_destroy(&mutex_sem);
    sem_destroy(&empty_sem);
    sem_destroy(&full_sem);

    printf("\nSimulation complete. No deadlock. No buffer overflow.\n");
    return 0;
}
