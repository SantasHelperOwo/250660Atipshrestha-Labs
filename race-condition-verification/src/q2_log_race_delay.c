#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <pthread.h>
#include <time.h>

#define WRITES_PER_THREAD 5
#define NUM_THREADS 3

char log_buffer[50] = {0};
int log_index = 0;

void *write_log(void *arg) {
    char thread_tag = *(char *)arg;
    struct timespec pause = {0, 1000000L}; /* 1 ms */

    for (int i = 0; i < WRITES_PER_THREAD; i++) {
        int pos = log_index;
        nanosleep(&pause, NULL);
        log_buffer[pos] = thread_tag;
        log_index = log_index + 1;
    }
    return NULL;
}

int main(void) {
    pthread_t threads[NUM_THREADS];
    char tags[NUM_THREADS] = {'A', 'B', 'C'};

    for (int i = 0; i < NUM_THREADS; i++) {
        if (pthread_create(&threads[i], NULL, write_log, &tags[i]) != 0) {
            fprintf(stderr, "Error creating thread %c\n", tags[i]);
            return 1;
        }
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    log_buffer[log_index] = '\0';

    printf("Final log_buffer: %s\n", log_buffer);
    printf("Final log_index: %d\n", log_index);
    printf("Expected entries: %d\n", NUM_THREADS * WRITES_PER_THREAD);

    return 0;
}
