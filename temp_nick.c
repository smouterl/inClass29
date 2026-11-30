
/****************************************
 * Filename: temp.c
 * Description: three-process pipeline with one buffer for variable timing
 * Based on Bob Turney's shared-memory and semaphore example
 * Build:   make
 * Run:     ./ICA29          (random timing: 1 second +/- 10%)
 *          ./ICA29 burst    (also simulate bursts of fast/slow work)
 *          ./ICA29 overfill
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

typedef struct {
    double values[BUFFER_SIZE];

    int write_index;
    int add_index;
    int read_index;

    sem_t empty;
    sem_t squared;
    sem_t added;
} SharedMemory;

void add_ten(double *x) {
    *x = *x + 10.0;
}

void square(double *x) {
    *x = (*x * *x);
}

void square_root(double *x) {
    *x = sqrt(*x);
}

void wait_for(sem_t *sem) {
    while (sem_wait(sem) == -1) {
        if (errno != EINTR) {
            perror("sem_wait");
            exit(EXIT_FAILURE);
        }
    }
}

/* Process 1 writes a squared value into an empty slot. */
void put(SharedMemory *buffer, double value) {
    wait_for(&buffer->empty);

    buffer->values[buffer->write_index] = value;
    buffer->write_index = (buffer->write_index + 1) % BUFFER_SIZE;

    sem_post(&buffer->squared);

    int count;
    if (sem_getvalue(&buffer->empty, &count) == 0) {
        printf("Buffer occupancy: %d/%d\n", BUFFER_SIZE - count, BUFFER_SIZE);
    }
}

int test_buffer_overfill(SharedMemory *buffer)
{
    const double extra = 999.0;

    for (int i = 0; i < BUFFER_SIZE; i++) {
        put(buffer, (double)i);
        wait_for(&buffer->squared);
    }
    fflush(stdout);
    pid_t writer = fork();
    if (writer == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }
    if (writer == 0) {
        put(buffer, extra);
        _exit(EXIT_SUCCESS);
    }
    int passed = 0;
    int result;
    struct timespec deadline;
    if (clock_gettime(CLOCK_REALTIME, &deadline) == -1) {
        perror("clock_gettime");
        goto cleanup;
    }
    deadline.tv_sec++;
    do {
        result = sem_timedwait(&buffer->squared, &deadline);
    } while (result == -1 && errno == EINTR);

    if (result == 0 || errno != ETIMEDOUT) {
        got o cleanup;
    }
    for (int i = 0; i < BUFFER_SIZE; i++) {
        if (buffer->values[i] != (double)i) {
            goto cleanup;
        }
    }
    /* Simulate the consumer releasing the oldest slot. */
    if (sem_post(&buffer->empty) == -1) {
        perror("sem_post");
        goto cleanup;
    }
    if (clock_gettime(CLOCK_REALTIME, &deadline) == -1) {
        perror("clock_gettime");
        goto cleanup;
    }
    deadline.tv_sec += 2;
    do {
        result = sem_timedwait(&buffer->squared, &deadline);
    } while (result == -1 && errno == EINTR);
    passed = result == 0 && buffer->values[0] == extra;
    for (int i = 1; passed && i < BUFFER_SIZE; i++) {
        passed = buffer->values[i] == (double)i;
    }
cleanup:
    if (!passed) {
        kill(writer, SIGKILL);
    }

    int status;
    pid_t waited;
    do {
        waited = waitpid(writer, &status, 0);
    } while (waited == -1 && errno == EINTR);

    passed = passed && waited == writer &&
             WIFEXITED(status) && WEXITSTATUS(status) == EXIT_SUCCESS;

    puts(passed ? "Buffer overfill test passed" : "Buffer overfill test failed");
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* Process 3 reads a value after Process 2 has added 10.
 * The parent releases the slot after finishing its calculation.
 */
double get(SharedMemory *buffer) {
    double value;

    wait_for(&buffer->added);

    value = buffer->values[buffer->read_index];
    buffer->read_index = (buffer->read_index + 1) % BUFFER_SIZE;

    return value;
}

/* Simulate work without blocking unrelated slots. */
void work_delay(int stage, int item, int burst) {
    long milliseconds = 900 + rand() % 201;
    struct timespec delay;

    if (burst && item >= 5 && item < 15) {
        if (stage == 1) milliseconds = 300;
        if (stage == 2) milliseconds = 1800;
    }

    delay.tv_sec = milliseconds / 1000;
    delay.tv_nsec = (milliseconds % 1000) * 1000000L;

    while (nanosleep(&delay, &delay) == -1 && errno == EINTR) { }
}

int main(int argc, char *argv[]) {
    char shm_name[64];
    int shm_fd;
    SharedMemory *shm_addr;
    pid_t pid1, pid2;

    int burst = (argc > 1 && strcmp(argv[1], "burst") == 0);
    int status1, status2;

    setvbuf(stdout, NULL, _IONBF, 0);

    /* A unique name avoids interfering with another run of this program. */
    snprintf(shm_name, sizeof(shm_name), "/ica29_%ld", (long)getpid());
    shm_fd = shm_open(shm_name, O_CREAT | O_EXCL | O_RDWR, 0600);

    // ERROR CHECKING
    if (shm_fd == -1) {
        perror("shm_open");
        return EXIT_FAILURE;
    }

    if (ftruncate(shm_fd, sizeof(SharedMemory)) == -1) {
        perror("ftruncate");
        close(shm_fd);
        shm_unlink(shm_name);
        return EXIT_FAILURE;
    }

    shm_addr = mmap(NULL, sizeof(SharedMemory), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);

    close(shm_fd);
    shm_unlink(shm_name);

    if (shm_addr == MAP_FAILED) {
        perror("mmap");
        return EXIT_FAILURE;
    }

    memset(shm_addr, 0, sizeof(*shm_addr));

    /* pshared = 1: these semaphores are shared between processes. */
    if (sem_init(&shm_addr->empty, 1, BUFFER_SIZE) == -1 || sem_init(&shm_addr->squared, 1, 0) == -1 || sem_init(&shm_addr->added, 1, 0) == -1) {
        
        perror("sem_init");
        munmap(shm_addr, sizeof(*shm_addr));
        return EXIT_FAILURE;
    }
    if(argc > 1 && strcmp(argv[1], "overfill") == 0){
        if ((test_buffer_overfill(shm_addr)) != EXIT_SUCCESS){
             return EXIT_FAILURE;
        }
    }

    // PROCESS 1: SQUARE
    pid1 = fork();

    if (pid1 == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (pid1 == 0) {
        // use pid for better random num
        srand((unsigned int)(time(NULL) ^ getpid()));

        for (int i = 0; i < NUM_ITEMS; i++) {
            double value = i + 1;

            work_delay(1, i, burst);
            square(&value);

            put(shm_addr, value);

            printf("Square: item %d -> %.2f\n", i + 1, value);
        }

        munmap(shm_addr, sizeof(*shm_addr));
        return EXIT_SUCCESS;
    }

    // PROCESS 2: ADD 10
    pid2 = fork();

    if (pid2 == -1) {
        perror("fork");
        kill(pid1, SIGTERM);
        waitpid(pid1, NULL, 0);
        return EXIT_FAILURE;
    }

    if (pid2 == 0) {
        // use pid for better random num
        srand((unsigned int)(time(NULL) ^ getpid()));

        for (int i = 0; i < NUM_ITEMS; i++) {

            wait_for(&shm_addr->squared);

            work_delay(2, i, burst);

            // Add 10 in the same slot used by Process 1.
            add_ten(&shm_addr->values[shm_addr->add_index]);

            double value = shm_addr->values[shm_addr->add_index];

            shm_addr->add_index =
                (shm_addr->add_index + 1) % BUFFER_SIZE;

            sem_post(&shm_addr->added);

            printf("Add 10: item %d -> %.2f\n", i + 1, value);
        }

        munmap(shm_addr, sizeof(*shm_addr));
        return EXIT_SUCCESS;
    }

    /* Parent is the third stage. Every process handles the same item count. */
    srand((unsigned int)(time(NULL) ^ getpid()));

    // PROCESS 3: SQUARE ROOT
    for (int i = 0; i < NUM_ITEMS; i++) {
        double value = get(shm_addr);

        work_delay(3, i, burst);
        square_root(&value);

        printf("Result: item %d -> %.4f\n", i + 1, value);

        // Slot can now be reused by Process 1.
        sem_post(&shm_addr->empty);
    }

    // removes and destroys for memory
    if (waitpid(pid1, &status1, 0) == -1 ||
        waitpid(pid2, &status2, 0) == -1) {

        perror("waitpid");
        return EXIT_FAILURE;
    }

    sem_destroy(&shm_addr->empty);
    sem_destroy(&shm_addr->squared);
    sem_destroy(&shm_addr->added);

    munmap(shm_addr, sizeof(*shm_addr));

    return EXIT_SUCCESS;
}
