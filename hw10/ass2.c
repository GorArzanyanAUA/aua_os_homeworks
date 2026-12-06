// Problem 2 – Bank Account (Mutex vs Spinlock, Short vs Long CS)
// Write a C program using pthreads that simulates a bank account:
// Global variable: long long balance = 0;
// Create several deposit threads and several withdraw threads:
// Deposit threads repeatedly do balance++;.
// Withdraw threads repeatedly do balance--;.
// Protect balance using:
// either a mutex (pthread_mutex_t),
// or a spinlock (pthread_spinlock_t).
// Choose the mode via a macro or command-line argument (e.g. ./bank mutex / ./bank spin).
// Run in two variants (you can control this also via argument or macro):
// Short critical section: only balance++ / balance-- inside the lock.
// Long critical section: call usleep(100); inside the locked region.
// For each of the 4 cases (mutex+short, spin+short, mutex+long, spin+long):
// Print the final balance (it should be 0).
// Measure runtime approximately using time.

#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define DEPOSIT_THREADS 10
#define WITHDRAW_THREADS 10
#define ITERATIONS 1000         // iterations per thread, same for short and long

long long balance = 0;
pthread_spinlock_t spin;
pthread_mutex_t mutex;

int long_cs = 0;                // 0 = short critical section, 1 = long (usleep inside the lock)

void *deposit_mutex(void *arg){
    (void)arg;
    for (int i=0; i<ITERATIONS; i++){
        pthread_mutex_lock(&mutex);
        balance++;
        if (long_cs) usleep(100);
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

void *withdraw_mutex(void *arg){
    (void)arg;
    for (int i=0; i<ITERATIONS; i++){
        pthread_mutex_lock(&mutex);
        balance--;
        if (long_cs) usleep(100);
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

void *deposit_spin(void *arg){
    (void)arg;
    for (int i=0; i<ITERATIONS; i++){
        pthread_spin_lock(&spin);
        balance++;
        if (long_cs) usleep(100);
        pthread_spin_unlock(&spin);
    }
    return NULL;
}

void *withdraw_spin(void *arg){
    (void)arg;
    for (int i=0; i<ITERATIONS; i++){
        pthread_spin_lock(&spin);
        balance--;
        if (long_cs) usleep(100);
        pthread_spin_unlock(&spin);
    }
    return NULL;
}

int main(int argc, char *argv[]){
    if (argc != 3){
        fprintf(stderr, "Usage: %s mutex|spin short|long\n", argv[0]);
        return 1;
    }

    // first argument: which lock
    int use_spin;
    if (strcmp(argv[1], "mutex") == 0){
        use_spin = 0;
    } else if (strcmp(argv[1], "spin") == 0){
        use_spin = 1;
    } else {
        fprintf(stderr, "Unknown lock '%s'. Use mutex or spin\n", argv[1]);
        return 1;
    }

    // second argument: length of the critical section
    if (strcmp(argv[2], "short") == 0){
        long_cs = 0;
    } else if (strcmp(argv[2], "long") == 0){
        long_cs = 1;
    } else {
        fprintf(stderr, "Unknown variant '%s'. Use short or long\n", argv[2]);
        return 1;
    }

    // pick the thread functions and initialize only the lock we use
    void *(*deposit)(void *);
    void *(*withdraw)(void *);
    int err;

    if (use_spin){
        err = pthread_spin_init(&spin, PTHREAD_PROCESS_PRIVATE);
        if (err != 0){
            fprintf(stderr, "pthread_spin_init: %s\n", strerror(err));
            return 1;
        }
        deposit = deposit_spin;
        withdraw = withdraw_spin;
    } else {
        err = pthread_mutex_init(&mutex, NULL);
        if (err != 0){
            fprintf(stderr, "pthread_mutex_init: %s\n", strerror(err));
            return 1;
        }
        deposit = deposit_mutex;
        withdraw = withdraw_mutex;
    }

    pthread_t deposit_threads[DEPOSIT_THREADS];
    pthread_t withdraw_threads[WITHDRAW_THREADS];

    for (int i=0; i<DEPOSIT_THREADS; i++){
        err = pthread_create(&deposit_threads[i], NULL, deposit, NULL);
        if (err != 0){
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            return 1;
        }
    }

    for (int i=0; i<WITHDRAW_THREADS; i++){
        err = pthread_create(&withdraw_threads[i], NULL, withdraw, NULL);
        if (err != 0){
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            return 1;
        }
    }

    for (int i=0; i<DEPOSIT_THREADS; i++){
        err = pthread_join(deposit_threads[i], NULL);
        if (err != 0){
            fprintf(stderr, "pthread_join: %s\n", strerror(err));
            return 1;
        }
    }

    for (int i=0; i<WITHDRAW_THREADS; i++){
        err = pthread_join(withdraw_threads[i], NULL);
        if (err != 0){
            fprintf(stderr, "pthread_join: %s\n", strerror(err));
            return 1;
        }
    }

    if (use_spin){
        err = pthread_spin_destroy(&spin);
        if (err != 0){
            fprintf(stderr, "pthread_spin_destroy: %s\n", strerror(err));
            return 1;
        }
    } else {
        err = pthread_mutex_destroy(&mutex);
        if (err != 0){
            fprintf(stderr, "pthread_mutex_destroy: %s\n", strerror(err));
            return 1;
        }
    }

    printf("Mode: %s + %s\n", argv[1], argv[2]);
    printf("Final balance: %lld (expected 0)\n", balance);
    return 0;
}
