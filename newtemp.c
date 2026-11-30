/****************************************
 * Filename: temp.c
 * Description: three-process pipeline with one buffer for variable timing
 * Based on Bob Turney's shared-memory and semaphore example
 * Build:   make
 * Run:     ./ICA29          (random timing: 1 second +/- 10%)
 *          ./ICA29 burst    (also simulate bursts of fast/slow work)
 *          ./ICA29 overfill (test overfilling the buffer)
 ****************************************/

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <unistd.h>
#include <sys/wait.h>
#include <math.h>
#include <time.h>
#include <errno.h>
#include <signal.h>
#include <string.h>

#define BUFFER_SIZE 20
#define NUM_ITEMS 50


double *buffer[BUFFER_SIZE];

int index = 0;

sem_t buffer_wait;

sem_init(&shared_memory->buffer_wait, 1, BUFFER_SIZE);


int sleep_time = 2;

void random_sleep(double base_seconds) {
    double factor = 0.9 + 0.2 * ((double)rand() / RAND_MAX);
    double duration = base_seconds * factor;
    struct timespec ts;
    ts.tv_sec  = (time_t)duration;
    ts.tv_nsec = (long)((duration - ts.tv_sec) * 1e9);
    nanosleep(&ts, NULL);
}

void init_values(double *x){
    //adds i to buffer
    if(index < BUFFER_SIZE){
    buffer[index] = *x;
    }
    index++;
}

void add_ten(double *x) {
    *x = *x + 10.0;
}

void square(double *x) {
    *x = (*x * *x);
    random_sleep(1.0);
}

void square_root(double *x) {
    *x = sqrt(*x);
    random_sleep(2.0);
}


int main(void){ 
    pthread_t thread1;
    pthread_t thread2;
    pthread_t thread3;

    pthread_create(&thread1, NULL, add_ten, &buffer);
    pthread_create(&thread2, NULL, square, &buffer);
    pthread_create(&thread3, NULL, square_root, &buffer);


    for(int i = 1; i <= NUM_ITEMS; i++) {

        sem_wait(&buffer_wait);
        
        pthread_join(&thread1, NULL, add_ten(i), &buffer);
        sem_wait(&buffer_wait);
        pthread_join(&thread2, NULL, square(i), &buffer);
        sem_wait(&buffer_wait);
        pthread_join(&thread3, NULL, square_root(i), &buffer);
        
        sem_post(&buffer_wait)

    }


    return;
}


