// Assignment 3: Printing Numbers with Threads
// Objective: Practice thread creation and task division without synchronization.
// Write a program that creates three threads.
// Each thread should print numbers from 1 to 5, along with its thread ID.
// Observe that the order of printing may vary between runs, showing the concurrent execution.
// Expected Output: Each thread prints numbers from 1 to 5, but in potentially varying orders.

#include <stdio.h>
#include <string.h>
#include <pthread.h>

void *print_numbers(void *arg){
    for (int i = 1; i <= 5; i++){
        printf("Thread %lu: %d\n", (unsigned long)pthread_self(), i);
    }
    return NULL;
}

int main(){
    pthread_t threads[3];

    for (int i = 0; i < 3; i++){
        int err = pthread_create(&threads[i], NULL, print_numbers, NULL);
        if (err != 0){
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            return 1;
        }
    }
    for (int i = 0; i < 3; i++){
        int err = pthread_join(threads[i], NULL);
        if (err != 0){
            fprintf(stderr, "pthread_join: %s\n", strerror(err));
            return 1;
        }
    }
    return 0;
}

