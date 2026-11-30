/****************************************
 * Filename: newtemp.c
 * Description: three-thread pipeline
 * with one buffer for variable timing
 * Build: make
 * Run: ./ICA29
 ****************************************/

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <math.h>
#include <time.h>
#include <errno.h>

#define BUFFER_SIZE 20
#define NUM_ITEMS 50

double buffer[BUFFER_SIZE];

int write_index = 0;
int square_index = 0;
int root_index = 0;

sem_t buffer_wait;
sem_t square_wait;
sem_t root_wait;


void init_values(double *x) {
    buffer[write_index] = *x;
    write_index = (write_index + 1) % BUFFER_SIZE;
}


void add_ten(double *x) {
    *x = *x + 10.0;
}


void random_sleep(double base_seconds) {
    static _Thread_local unsigned int seed = 0;

    if (seed == 0) {
        seed = (unsigned int)time(NULL) + (unsigned int)(base_seconds * 1000);
    }

    double factor = 0.9 + 0.2 *
                    ((double)rand_r(&seed) / RAND_MAX);

    double duration = base_seconds * factor;

    struct timespec ts;
    ts.tv_sec = (time_t)duration;
    ts.tv_nsec = (long)((duration - ts.tv_sec) * 1e9);

    nanosleep(&ts, NULL);
}


void square(double *x) {
    *x = (*x * *x);
    random_sleep(1.0);
}


void square_root(double *x) {
    *x = sqrt(*x);
    random_sleep(2.0);
}


/*************** THREAD 1 ***************/

void *add_thread(void *arg) {

    (void)arg;

    for(int i = 1; i <= NUM_ITEMS; i++) {

        sem_wait(&buffer_wait);

        double value = i;

        add_ten(&value);
        init_values(&value);

        sem_post(&square_wait);
    }

    return NULL;
}


/*************** THREAD 2 ***************/

void *square_thread(void *arg) {

    (void)arg;

    for(int i = 1; i <= NUM_ITEMS; i++) {

        sem_wait(&square_wait);

        square(&buffer[square_index]);

        square_index = (square_index + 1) % BUFFER_SIZE;

        sem_post(&root_wait);
    }

    return NULL;
}


/*************** THREAD 3 ***************/

void *root_thread(void *arg) {

    (void)arg;

    for(int i = 1; i <= NUM_ITEMS; i++) {

        sem_wait(&root_wait);

        square_root(&buffer[root_index]);

        printf("Input: %d, Result: %.2f\n",
               i, buffer[root_index]);

        root_index = (root_index + 1) % BUFFER_SIZE;

        sem_post(&buffer_wait);
    }

    return NULL;
}


/**************** MAIN *****************/

int main(void) {

    pthread_t thread1;
    pthread_t thread2;
    pthread_t thread3;

    setvbuf(stdout, NULL, _IONBF, 0);

    sem_init(&buffer_wait, 0, BUFFER_SIZE);
    sem_init(&square_wait, 0, 0);
    sem_init(&root_wait, 0, 0);

    pthread_create(&thread1, NULL, add_thread, NULL);
    pthread_create(&thread2, NULL, square_thread, NULL);
    pthread_create(&thread3, NULL, root_thread, NULL);

    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);
    pthread_join(thread3, NULL);

    sem_destroy(&buffer_wait);
    sem_destroy(&square_wait);
    sem_destroy(&root_wait);

    return 0;
}