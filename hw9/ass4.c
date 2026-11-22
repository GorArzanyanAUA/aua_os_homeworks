// Assignment 4: Calculating Square of Numbers in Parallel
// Objective: Demonstrate simple tasks that can run in parallel.
// Create an array of integers (e.g., [1, 2, 3, 4, 5]).
// For each number in the array, create a thread that calculates its square and prints the result (e.g., "Square of 2 is 4").
// Wait for all threads to finish before the main program exits.
// Expected Output: Each thread prints the square of its assigned number.

#include <stdio.h>
#include <string.h>
#include <pthread.h>

void *square(void *arg){
    int x = *(int *)arg;
    printf("Square of %d is %d (thread ID %lu)\n", x, x * x, (unsigned long)pthread_self());
    return NULL;
}

int main(){
    int arr[5] = {1, 2, 3, 4, 5};
    pthread_t threads[5];

    for (int i = 0; i < 5; i++){
        int err = pthread_create(&threads[i], NULL, square, &arr[i]);
        if (err != 0){
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            return 1;
        }
    }
    for (int i = 0; i < 5; i++){
        int err = pthread_join(threads[i], NULL);
        if (err != 0){
            fprintf(stderr, "pthread_join: %s\n", strerror(err));
            return 1;
        }
    }

    printf("Main: all threads finished\n");
    return 0;
}

