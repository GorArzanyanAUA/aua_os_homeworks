// Problem 3 – Bounded Buffer (Producer–Consumer with Semaphores + Mutex)
// Write a C program using pthreads and POSIX semaphores that implements producer–consumer:

// Use a fixed-size integer buffer: 

// Create P producer threads and C consumer threads.
// Use:
// sem_t empty_slots; – initialized to BUFFER_SIZE.
// sem_t full_slots; – initialized to 0.
// pthread_mutex_t buffer_mutex; – protects buffer, in_pos, and out_pos.
// Producers:
// Wait on empty_slots (sem_wait).
// Lock buffer_mutex.
// Write an integer into buffer[in_pos], advance in_pos circularly.
// Unlock buffer_mutex.
// Post full_slots (sem_post).
// Consumers:
// Wait on full_slots.
// Lock buffer_mutex.
// Read an integer from buffer[out_pos], advance out_pos circularly.
// Unlock buffer_mutex.
// Post empty_slots.
// Stop the program when a fixed total number of items (e.g. P * K) has been produced and consumed.

#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <string.h>

#define PRODUCER_THREADS 3
#define CONSUMER_THREADS 2
#define K 8                                                // items per producer
#define ITEMS_PER_CONSUMER (PRODUCER_THREADS * K / CONSUMER_THREADS)

#define BUFFER_SIZE 8
int buffer[BUFFER_SIZE];
int in_pos = 0;
int out_pos = 0;

sem_t empty_slots;
sem_t full_slots;
pthread_mutex_t buffer_mutex;

void *producer(void *arg){
    int id = *(int *)arg;

    for (int i=0; i<K; i++){
        int item = id * 100 + i;                // e.g. producer 2 makes 200, 201, ...

        sem_wait(&empty_slots);                 // wait for a free slot
        pthread_mutex_lock(&buffer_mutex);

        buffer[in_pos] = item;
        printf("Producer %d put   %3d into slot %d\n", id, item, in_pos);
        in_pos = (in_pos + 1) % BUFFER_SIZE;

        pthread_mutex_unlock(&buffer_mutex);
        sem_post(&full_slots);                  // one more item available
    }
    return NULL;
}

void *consumer(void *arg){
    int id = *(int *)arg;

    for (int i=0; i<ITEMS_PER_CONSUMER; i++){
        sem_wait(&full_slots);                  // wait for an item
        pthread_mutex_lock(&buffer_mutex);

        int item = buffer[out_pos];
        printf("Consumer %d took  %3d from slot %d\n", id, item, out_pos);
        out_pos = (out_pos + 1) % BUFFER_SIZE;

        pthread_mutex_unlock(&buffer_mutex);
        sem_post(&empty_slots);                 // one more free slot
    }
    return NULL;
}

int main(){
    int err;

    if (sem_init(&empty_slots, 0, BUFFER_SIZE) == -1){
        perror("sem_init");
        return 1;
    }
    if (sem_init(&full_slots, 0, 0) == -1){
        perror("sem_init");
        return 1;
    }
    err = pthread_mutex_init(&buffer_mutex, NULL);
    if (err != 0){
        fprintf(stderr, "pthread_mutex_init: %s\n", strerror(err));
        return 1;
    }

    pthread_t producer_threads[PRODUCER_THREADS];
    pthread_t consumer_threads[CONSUMER_THREADS];
    int producer_ids[PRODUCER_THREADS];
    int consumer_ids[CONSUMER_THREADS];

    for (int i=0; i<PRODUCER_THREADS;i++){
        producer_ids[i] = i + 1;
        err = pthread_create(&producer_threads[i], NULL, producer, &producer_ids[i]);
        if (err != 0){
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            return 1;
        }
    }

    for (int i=0; i<CONSUMER_THREADS;i++){
        consumer_ids[i] = i + 1;
        err = pthread_create(&consumer_threads[i], NULL, consumer, &consumer_ids[i]);
        if (err != 0){
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            return 1;
        }
    }

    for (int i=0; i<PRODUCER_THREADS;i++){
        err = pthread_join(producer_threads[i], NULL);
        if (err != 0){
            fprintf(stderr, "pthread_join: %s\n", strerror(err));
            return 1;
        }
    }

    for (int i=0; i<CONSUMER_THREADS;i++){
        err = pthread_join(consumer_threads[i], NULL);
        if (err != 0){
            fprintf(stderr, "pthread_join: %s\n", strerror(err));
            return 1;
        }
    }

    printf("All %d items produced and consumed\n", PRODUCER_THREADS * K);

    if (sem_destroy(&empty_slots) == -1){
        perror("sem_destroy");
        return 1;
    }
    if (sem_destroy(&full_slots) == -1){
        perror("sem_destroy");
        return 1;
    }
    err = pthread_mutex_destroy(&buffer_mutex);
    if (err != 0){
        fprintf(stderr, "pthread_mutex_destroy: %s\n", strerror(err));
        return 1;
    }
    return 0;
}
