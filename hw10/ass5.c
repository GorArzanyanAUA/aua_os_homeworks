// Problem 5 – Limited Resources: Printer Pool (Counting Semaphore)
// Write a C program using pthreads and semaphores that simulates a pool of printers:
// There are K identical printers (e.g. K = 3).
// Create N threads (print jobs).
// Use a counting semaphore:  sem_t printers; // init to K
// Each print job thread:
// sem_wait(&printers); before “using” a printer.
// Prints a message like “Thread X is printing…”, then usleep(...) to simulate work.
// sem_post(&printers); when done.
// Show in the log that at most K threads are in the “printing” section at the same 
// time (you can maintain a shared counter protected by a mutex to check this).

#define K 3     // printers
#define N 5     // print jobs

#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

sem_t printers;                 // counting semaphore, starts at K
pthread_mutex_t counter_mutex;
int active = 0;                 // threads printing right now, protected by counter_mutex
int max_active = 0;             // highest value active ever reached

void *run(void *arg){
    int id = *(int *)arg;

    printf("Thread %d is waiting for a printer\n", id);
    sem_wait(&printers);                        // take a printer (blocks if all K are busy)

    pthread_mutex_lock(&counter_mutex);
    active++;
    if (active > max_active) max_active = active;
    printf("Thread %d is printing...  (active: %d)\n", id, active);
    pthread_mutex_unlock(&counter_mutex);

    usleep(200000);                             // simulate printing (0.2 s)

    pthread_mutex_lock(&counter_mutex);
    active--;
    printf("Thread %d is done         (active: %d)\n", id, active);
    pthread_mutex_unlock(&counter_mutex);

    sem_post(&printers);                        // give the printer back
    return NULL;
}

int main(){
    int err;

    if (sem_init(&printers, 0, K) == -1){
        perror("sem_init");
        return 1;
    }
    err = pthread_mutex_init(&counter_mutex, NULL);
    if (err != 0){
        fprintf(stderr, "pthread_mutex_init: %s\n", strerror(err));
        return 1;
    }

    pthread_t threads[N];
    int ids[N];

    for (int i=0; i<N; i++){
        ids[i] = i + 1;
        err = pthread_create(&threads[i], NULL, run, &ids[i]);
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

    printf("Max printers in use at once: %d (K = %d)\n", max_active, K);

    if (sem_destroy(&printers) == -1){
        perror("sem_destroy");
        return 1;
    }
    err = pthread_mutex_destroy(&counter_mutex);
    if (err != 0){
        fprintf(stderr, "pthread_mutex_destroy: %s\n", strerror(err));
        return 1;
    }
    return 0;
}
