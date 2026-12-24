#include <stdio.h>
#include <pthread.h>

#define ITERATIONS 100000
#define AMOUNT 10

int bank_balance = 1000;

void *depositor(void *arg) {
    (void)arg;
    for (int i = 0; i < ITERATIONS; i++) {
        bank_balance = bank_balance + AMOUNT;
    }
    return NULL;
}

void *withdrawer(void *arg) {
    (void)arg;
    for (int i = 0; i < ITERATIONS; i++) {
        bank_balance = bank_balance - AMOUNT;
    }
    return NULL;
}

int main(void) {
    pthread_t thread_a;
    pthread_t thread_b;
    int initial_balance = bank_balance;

    if (pthread_create(&thread_a, NULL, depositor, NULL) != 0) {
        fprintf(stderr, "Error creating depositor thread\n");
        return 1;
    }
    if (pthread_create(&thread_b, NULL, withdrawer, NULL) != 0) {
        fprintf(stderr, "Error creating withdrawer thread\n");
        return 1;
    }

    pthread_join(thread_a, NULL);
    pthread_join(thread_b, NULL);

    printf("Initial balance: %d\n", initial_balance);
    printf("Expected final balance: %d\n", initial_balance);
    printf("Final bank_balance: %d\n", bank_balance);

    return 0;
}
