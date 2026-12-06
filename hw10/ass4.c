// Problem 4 – Ordered Printing A → B → C (Semaphores)
// Write a C program using pthreads and semaphores that:
// Creates 3 threads: thread_A, thread_B, thread_C.
// Each thread runs a loop from i = 0 to N - 1 and prints, for example:
// Thread A: A i
// Thread B: B i
// Thread C: C i
// The output must always follow this order: A 0 B 0 C 0 A 1 B 1 C 1 ...
// Use only semaphores to enforce ordering (no busy-wait and no sleep() for ordering):
// Example: sem_t semA, semB, semC;
// Initialize so that only A can run first.
// Each thread waits on its own semaphore and posts the next thread’s semaphore.
// You may use a mutex only to protect printf if you want cleaner output, but not for ordering.

#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <string.h>

#define N 5

sem_t sem_a, sem_b, sem_c;
sem_t *sems[3] = {&sem_a, &sem_b, &sem_c}; 

void *run(void *arg){
    int id = *(int *)arg;       // 0, 1 or 2
    char name = 'A' + id;       // 0 -> 'A', 1 -> 'B', 2 -> 'C'
    int next = (id + 1) % 3;    // A -> B, B -> C, C -> A

    for (int i=0; i<N; i++){
        sem_wait(sems[id]);             // wait for my turn
        printf("%c %d ", name, i);
        sem_post(sems[next]);           // give the turn to the next thread
    }
    return NULL;
}

int main(){
    int err;

    // A can run first, B and C wait
    if (sem_init(&sem_a, 0, 1) == -1){
        perror("sem_init");
        return 1;
    }
    if (sem_init(&sem_b, 0, 0) == -1){
        perror("sem_init");
        return 1;
    }
    if (sem_init(&sem_c, 0, 0) == -1){
        perror("sem_init");
        return 1;
    }

    pthread_t thread_a;
    pthread_t thread_b;
    pthread_t thread_c;

    int ids[3] = {0, 1, 2};

    err = pthread_create(&thread_a, NULL, run, &ids[0]);
    if (err != 0){
        fprintf(stderr, "pthread_create: %s\n", strerror(err));
        return 1;
    }
    err = pthread_create(&thread_b, NULL, run, &ids[1]);
    if (err != 0){
        fprintf(stderr, "pthread_create: %s\n", strerror(err));
        return 1;
    }
    err = pthread_create(&thread_c, NULL, run, &ids[2]);
    if (err != 0){
        fprintf(stderr, "pthread_create: %s\n", strerror(err));
        return 1;
    }

    err = pthread_join(thread_a, NULL);
    if (err != 0){
        fprintf(stderr, "pthread_join: %s\n", strerror(err));
        return 1;
    }
    err = pthread_join(thread_b, NULL);
    if (err != 0){
        fprintf(stderr, "pthread_join: %s\n", strerror(err));
        return 1;
    }
    err = pthread_join(thread_c, NULL);
    if (err != 0){
        fprintf(stderr, "pthread_join: %s\n", strerror(err));
        return 1;
    }
    printf("\n");

    if (sem_destroy(&sem_a) == -1){
        perror("sem_destroy");
        return 1;
    }
    if (sem_destroy(&sem_b) == -1){
        perror("sem_destroy");
        return 1;
    }
    if (sem_destroy(&sem_c) == -1){
        perror("sem_destroy");
        return 1;
    }
    return 0;
}
