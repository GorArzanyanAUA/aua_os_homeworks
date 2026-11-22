// Assignment 1: Basic Thread Creation
// Objective: Familiarize yourself with creating threads.
// Write a C program that creates three threads.
// Each thread should print a message, including its thread ID, to indicate it is running (e.g., "Thread X is running").
// Ensure the main thread waits for each of the threads to complete using pthread_join.
// Expected Output: Each thread prints a message, and the program exits only after all threads are complete.

#include <stdio.h>
#include <string.h>
#include <pthread.h>

void *run(void *arg){
    printf("Thread %lu is running\n", (unsigned long)pthread_self());
    return NULL;
}

int main(){
    pthread_t threads[3];

    for (int i = 0; i < 3; i++){
        int err = pthread_create(&threads[i], NULL, run, NULL);
        if (err != 0){          // pthread functions return an error code instead of setting errno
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

    printf("Main: all threads finished\n");
    return 0;
}

