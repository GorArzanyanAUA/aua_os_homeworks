// Write a C program using pthreads that:
// Has a global variable: long long counter = 0;
// Creates N threads (e.g. 4). Each thread increments counter exactly M times (e.g. 1,000,000).
// Implement three versions (can be three executables or one program with a mode argument):
// (A) No synchronization: threads do counter++; directly.
// (B) With mutex: protect counter++ using pthread_mutex_t.
// (C) With spinlock: protect counter++ using pthread_spinlock_t.
// After joining all threads, print:
// Expected value N * M.
// Actual value of counter.
// Short answer (2–3 sentences):
// Explain why version (A) may give a wrong result and why (B) and (C) fix the problem.

#include<pthread.h>
#include<stdio.h>
#include<string.h>

#define N 4
#define M 1000000

long long counter = 0;
pthread_mutex_t mutex;
pthread_spinlock_t spin;


void *increment(void * arg){
    for (int i=0; i<M; i++){
        counter++;
    }
    return NULL;
}

void *increment_mutex(void *arg){
    for (int i=0; i<M; i++){
        pthread_mutex_lock(&mutex);
        counter++;
        pthread_mutex_unlock(&mutex);

    }
    return NULL;
}

void *increment_spin(void *arg){
    for (int i=0; i<M; i++){
        pthread_spin_lock(&spin);
        counter++;
        pthread_spin_unlock(&spin);
    }
    return NULL;
}

int main(int argc, char *argv[]){
    if (argc != 2){
        fprintf(stderr, "Usage: %s A|B|C\n", argv[0]);
        return 1;
    }

    void *(*func)(void *);        // pointer to a thread function
    int err;

    if (strcmp(argv[1], "A") == 0){
        func = increment;
    } else if (strcmp(argv[1], "B") == 0){
        err = pthread_mutex_init(&mutex, NULL);
        if (err != 0){
            fprintf(stderr, "pthread_mutex_init: %s\n", strerror(err));
            return 1;
        }
        func = increment_mutex;
    } else if (strcmp(argv[1], "C") == 0){
        err = pthread_spin_init(&spin, PTHREAD_PROCESS_PRIVATE);
        if (err != 0){
            fprintf(stderr, "pthread_spin_init: %s\n", strerror(err));
            return 1;
        }
        func = increment_spin;
    } else {
        fprintf(stderr, "Unknown mode '%s'. Use A, B or C\n", argv[1]);
        return 1;
    }

    pthread_t threads[N];

    for (int i=0; i<N;i++){
        err = pthread_create(&threads[i], NULL, func, NULL);
        if (err != 0){
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            return 1;
        }
    }

    for (int i=0; i<N; i++){
        err = pthread_join(threads[i], NULL);
        if (err != 0){
            fprintf(stderr, "pthread_join: %s\n", strerror(err));
            return 1;
        }
    }

    if (argv[1][0] == 'B'){
        err = pthread_mutex_destroy(&mutex);
        if (err != 0){
            fprintf(stderr, "pthread_mutex_destroy: %s\n", strerror(err));
            return 1;
        }
    } else if (argv[1][0] == 'C'){
        err = pthread_spin_destroy(&spin);
        if (err != 0){
            fprintf(stderr, "pthread_spin_destroy: %s\n", strerror(err));
            return 1;
        }
    }

    printf("Expected value %lld\n", (long long)N*M);
    printf("Actual value   %lld\n", counter);
    return 0;
}