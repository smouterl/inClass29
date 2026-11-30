/****************************************
 * Filename: temp.c
 * Description: three-process pipeline with one buffer for variable timing
 * Based on Bob Turney's shared-memory and semaphore example
 * Build:   make
 * Run:     ./ICA29          (random timing: 1 second +/- 10%)
 *          ./ICA29 burst    (also simulate bursts of fast/slow work)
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

double *buffer[20];

sem_t buffer_wait;

sem_init(&shared_memory->buffer_wait, 1, BUFFER_SIZE);


int sleep_time = 2;

void init_values(double *x){
    //adds i to buffer
}

void add_ten(double *x) {
    *x = *x + 10.0;
}

void square(double *x) {
    *x = (*x * *x);
    sleep(1);
}

void square_root(double *x) {
    *x = sqrt(*x);
    sleep(2);
}


int main(void){

    for(int i = 1; i <= NUM_ITEMS; i++) {

        and_ten(i);
        square(i);
        square_root(i);

    }


    return;
}


