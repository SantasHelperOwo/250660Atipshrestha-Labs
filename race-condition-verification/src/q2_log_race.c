#include <stdio.h>
#include <pthread.h>

char log_buffer[50] = {0};
int log_index = 0;

void *write_log(void *arg) {
    char id = *(char *)arg;
    for (int i = 0; i < 1000; i++) {
        int pos = log_index;
        log_buffer[pos] = id;
        log_index = log_index + 1;
    }
    return NULL;
}

int main(void) {
    pthread_t t1, t2, t3;
    char id1 = 'A', id2 = 'B', id3 = 'C';

    pthread_create(&t1, NULL, write_log, &id1);
    pthread_create(&t2, NULL, write_log, &id2);
    pthread_create(&t3, NULL, write_log, &id3);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    pthread_join(t3, NULL);

    printf("Final log_buffer: %s\n", log_buffer);
    printf("Final log_index: %d\n", log_index);
    return 0;
}
