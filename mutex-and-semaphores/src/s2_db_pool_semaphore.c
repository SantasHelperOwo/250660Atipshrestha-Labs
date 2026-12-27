#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <unistd.h>

sem_t db_pool;
static time_t start_time;

void *db_client(void *arg) {
    int id = *(int *)arg;

    sem_wait(&db_pool);

    long t = (long)(time(NULL) - start_time);
    printf("[+%lds] Thread %d acquired DB connection.\n", t, id);
    fflush(stdout);

    sleep(2);

    t = (long)(time(NULL) - start_time);
    printf("[+%lds] Thread %d releasing DB connection.\n", t, id);
    fflush(stdout);

    sem_post(&db_pool);
    return NULL;
}

int main(void) {
    pthread_t threads[5];
    int ids[5] = {1, 2, 3, 4, 5};

    if (sem_init(&db_pool, 0, 3) != 0) {
        fprintf(stderr, "Error initializing semaphore\n");
        return 1;
    }

    start_time = time(NULL);

    for (int i = 0; i < 5; i++) {
        if (pthread_create(&threads[i], NULL, db_client, &ids[i]) != 0) {
            fprintf(stderr, "Error creating thread %d\n", ids[i]);
            for (int j = 0; j < i; j++) {
                pthread_join(threads[j], NULL);
            }
            sem_destroy(&db_pool);
            return 1;
        }
    }

    for (int i = 0; i < 5; i++) {
        pthread_join(threads[i], NULL);
    }

    long elapsed = (long)(time(NULL) - start_time);
    printf("Total elapsed time: %lds\n", elapsed);

    sem_destroy(&db_pool);
    return 0;
}
