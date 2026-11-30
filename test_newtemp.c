/****************************************
 * Filename: newtemp.c
 * Description: three calculation threads sharing one circular buffer
 * Based on Bob Turney's shared-memory and semaphore example
 * Build: make
 * Run:   ./ICA29        (random timing)
 *        ./ICA29 burst  (fast arrivals for the first 25 items)
 ****************************************/

#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <math.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BUFFER_SIZE 20
#define NUM_ITEMS 50

static void wait_for(sem_t *sem);
static void random_sleep(double base_seconds);
static void *square(void *arg);
static void *add_ten(void *arg);
static void *square_root(void *arg);
static pthread_t start_thread(void *(*worker)(void *));

static double buffer[BUFFER_SIZE];
static sem_t empty;
static sem_t raw_ready;
static sem_t squared_ready;
static sem_t added_ready;

int main(int argc, char *argv[]) {
    int burst = argc > 1 && strcmp(argv[1], "burst") == 0;
    srand((unsigned int)time(NULL));

    if (sem_init(&empty, 0, BUFFER_SIZE) == -1 ||
        sem_init(&raw_ready, 0, 0) == -1 ||
        sem_init(&squared_ready, 0, 0) == -1 ||
        sem_init(&added_ready, 0, 0) == -1) {
        perror("sem_init");
        return EXIT_FAILURE;
    }

    pthread_t square_thread = start_thread(square);
    pthread_t add_thread = start_thread(add_ten);
    pthread_t root_thread = start_thread(square_root);

    for (int i = 0; i < NUM_ITEMS; i++) {
        random_sleep(burst && i < 25 ? 0.1 : 1.0);
        wait_for(&empty);
        buffer[i % BUFFER_SIZE] = i + 1;

        int free_slots;
        if (sem_getvalue(&empty, &free_slots) == 0) {
            printf("Input %d | Buffer occupancy: %d/%d\n",
                   i + 1, BUFFER_SIZE - free_slots, BUFFER_SIZE);
        }
        sem_post(&raw_ready);
    }

    pthread_join(square_thread, NULL);
    pthread_join(add_thread, NULL);
    pthread_join(root_thread, NULL);

    sem_destroy(&empty);
    sem_destroy(&raw_ready);
    sem_destroy(&squared_ready);
    sem_destroy(&added_ready);
    return EXIT_SUCCESS;
}


static void wait_for(sem_t *sem) {
    while (sem_wait(sem) == -1) {
        if (errno != EINTR) {
            perror("sem_wait");
            exit(EXIT_FAILURE);
        }
    }
}

static void random_sleep(double base_seconds) {
    double factor = 0.9 + 0.2 * ((double)rand() / RAND_MAX);
    double duration = base_seconds * factor;
    struct timespec delay = {
        .tv_sec = (time_t)duration,
        .tv_nsec = (long)((duration - (time_t)duration) * 1e9)
    };

    while (nanosleep(&delay, &delay) == -1 && errno == EINTR) {
        // Finish the remaining delay after a signal.
    }
}

/* Each stage visits the same slots in order. Only the final stage frees them. */
static void *square(void *arg) {
    (void)arg;
    for (int i = 0; i < NUM_ITEMS; i++) {
        int slot = i % BUFFER_SIZE;
        wait_for(&raw_ready);
        random_sleep(1.0);
        buffer[slot] *= buffer[slot];
        sem_post(&squared_ready);
    }
    return NULL;
}

static void *add_ten(void *arg) {
    (void)arg;
    for (int i = 0; i < NUM_ITEMS; i++) {
        int slot = i % BUFFER_SIZE;
        wait_for(&squared_ready);
        random_sleep(1.0);
        buffer[slot] += 10.0;
        sem_post(&added_ready);
    }
    return NULL;
}

static void *square_root(void *arg) {
    (void)arg;
    for (int i = 0; i < NUM_ITEMS; i++) {
        int slot = i % BUFFER_SIZE;
        wait_for(&added_ready);
        random_sleep(1.0);
        printf("Result: item %d -> %.4f\n", i + 1, sqrt(buffer[slot]));
        sem_post(&empty);
    }
    return NULL;
}

static pthread_t start_thread(void *(*worker)(void *)) {
    pthread_t thread;
    int error = pthread_create(&thread, NULL, worker, NULL);
    if (error != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(error));
        exit(EXIT_FAILURE);
    }
    return thread;
}
