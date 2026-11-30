/****************************************
 * Filename: temp.c
 * Description: three-process pipeline with one buffer for variable timing
 * Based on Bob Turney's shared-memory and semaphore example
 * Build:   make
 * Run:     ./ICA29          (random timing: 1 second +/- 10%)
 *          ./ICA29 burst    (also simulate bursts of fast/slow work)
 *          ./ICA29 overfill (test overfilling the buffer)
 ****************************************/

#include <stdio.h>
#include <stdbool.h>
#include <math.h>

#define BUFFER_SIZE 5
#define NUM_ITEMS 50

typedef struct {
    double buffer[BUFFER_SIZE];
    int head;
    int tail;
    int count;
} CircularBuffer;

/**************************************************8 */

int add_ten(double x) {
    x = x + 10.0;
    return x;
}

int square(double x) {
    x = (x * x);
    //random_sleep(1.0);
    return x;
}

int square_root(double x) {
    x = sqrt(x);
    //random_sleep(2.0);
    return x;
}

/**************************************************** */

void initBuffer(CircularBuffer *buffer) {
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
}

bool isFull(CircularBuffer *buffer) {
    return buffer->count == BUFFER_SIZE;
}

bool isEmpty(CircularBuffer *buffer) {
    return buffer->count == 0;
}

void enqueue(CircularBuffer *buffer, double item) {
    if (isFull(buffer)) {
        printf("Buffer is full! Overwriting oldest data.\n");
        buffer->tail = (buffer->tail + 1) % BUFFER_SIZE;
    } else {
        buffer->count++;
    }
    buffer->buffer[buffer->head] = item;
    buffer->head = (buffer->head + 1) % BUFFER_SIZE;
}

double deque(CircularBuffer *buffer) {
    if (isEmpty(buffer)) {
        printf("Buffer is empty!\n");
        return -1;
    }
    double item = buffer->buffer[buffer->tail];
    buffer->tail = (buffer->tail + 1) % BUFFER_SIZE;
    buffer->count--;
    return item;
}

int main() {
    CircularBuffer buffer;
    initBuffer(&buffer);

    /********************************************** */
    for(int i = 0; i < NUM_ITEMS; i++){
        printf("this happend\n");
        if(isFull(&buffer)){
            i--;
            continue;
        }
        printf("init value: %d\n", i);

        double curr_ten = add_ten((double)i);
        printf("curr_ten: %f\n", curr_ten);
        enqueue(&buffer, curr_ten);
        
        double curr_square = square(deque(&buffer));
        printf("curr_square: %F\n", curr_square);
        enqueue(&buffer, curr_square);

        double curr_square_root = square_root(deque(&buffer));
        printf("curr_square_root: %F\n", curr_square_root);
    }

    return 0;
}   
