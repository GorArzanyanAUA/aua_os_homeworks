// Assignment 2: Array Processing with Threads
// Objective: Practice dividing an array processing task among multiple threads.
// Create an array of integers with a few values.
// Write a function that calculates the sum of part of this array.
// Use two threads: assign each half of the array to a different thread.
// Each thread should calculate the sum of its half and print it.
// Expected Output: Two separate partial sums printed by each thread.

#include <stdio.h>
#include <string.h>
#include <pthread.h>

#define N 10

int arr[N] = {3, 8, 1, 9, 4, 7, 2, 6, 5, 10};

struct part {
    int start;  // first index
    int end;    // one past the last index
    int sum;    // result, filled in by the thread
};

void *partial_sum(void *arg){
    struct part *p = (struct part *)arg;
    p->sum = 0;
    for (int i = p->start; i < p->end; i++)
        p->sum += arr[i];
    printf("Thread %lu: sum of arr[%d..%d] = %d\n",
           (unsigned long)pthread_self(), p->start, p->end - 1, p->sum);
    return NULL;
}

int main(){
    struct part parts[2] = {
        {0, N / 2, 0},  // first half
        {N / 2, N, 0},  // second half
    };
    pthread_t threads[2];

    for (int i = 0; i < 2; i++){
        int err = pthread_create(&threads[i], NULL, partial_sum, &parts[i]);
        if (err != 0){
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            return 1;
        }
    }
    for (int i = 0; i < 2; i++){
        int err = pthread_join(threads[i], NULL);
        if (err != 0){
            fprintf(stderr, "pthread_join: %s\n", strerror(err));
            return 1;
        }
    }

    // both threads are done, so their results can be read safely
    printf("Main: total = %d + %d = %d\n", parts[0].sum, parts[1].sum, parts[0].sum + parts[1].sum);
    return 0;
}

