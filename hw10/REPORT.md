# Homework 10

**Repository:** https://github.com/GorArzanyanAUA/aua_os_homeworks/tree/main/hw10

**Author:** Gor Arzanyan

`ass1` and `ass2` take a mode argument (shown in each section). The others take no arguments.

---

## Problem 1 — Broken Counter (Race, Mutex, Spinlock)

```c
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
```

**How it works.** All three versions are in one program, and the command-line argument picks one:
`A` (no synchronization), `B` (mutex) or `C` (spinlock). `main` stores the matching thread
function in the function pointer `func` and initializes only the lock that this mode uses.
Each of the 4 threads increments `counter` 1,000,000 times. In versions B and C, the lock and
unlock are around the single `counter++`, inside the loop. After joining the threads, `main`
destroys the lock and prints the expected and the actual value.

The runtime is measured with the shell's `time` command:

```
time ../bin/ass1 A
time ../bin/ass1 B
time ../bin/ass1 C
```

`real` is the wall-clock time, `user` is the CPU time spent in the program's own code, and `sys`
is the CPU time the kernel spent working for the program. `user` and `sys` are added up over all
threads, so they can be larger than `real`.

**Output:**

![Output of ass1](screenshots/ass1.png)

**Observations.**

1. **Version A is wrong, and by a different amount in every run.** In the screenshot it ended
   at 1,069,337 instead of 4,000,000, so about three quarters of the increments were lost.
2. **Versions B and C are always exactly 4,000,000.**
3. **Correctness has a price.** The times from the screenshot:

   | Version | real | user | sys |
   |---|---|---|---|
   | A (no lock) | 0.026 s | 0.080 s | 0.003 s |
   | B (mutex) | 0.639 s | 0.898 s | 1.324 s |
   | C (spinlock) | 0.687 s | 1.764 s | 0.003 s |

   With a lock, 4 million lock/unlock pairs are added, and the threads keep waiting for each
   other, so B and C are about 25× slower than A. The mutex has a high `sys` time because a
   waiting thread goes to sleep in the kernel (`futex`) and is woken up later. The spinlock has
   almost no `sys` time but a high `user` time, because a waiting thread loops in user space
   until the lock is free. Which of the two is faster changes between runs: here the mutex was
   a little faster, but in another run the spinlock took 0.40 s and the mutex 0.61 s.

**Short answer.** `counter++` is not atomic: it is three steps (load the value into a register,
add 1, store it back). If two threads load the same value before either of them stores, both
store value + 1, and one increment is lost. How often this happens depends on the scheduling,
so version A gives a wrong result that changes from run to run. The mutex and the spinlock make
`counter++` a critical section that only one thread can be in at a time, so every
read-modify-write finishes before the next one starts and no update is lost.

---

## Problem 2 — Bank Account (Mutex vs Spinlock, Short vs Long CS)

```c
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
```

**How it works.** The program takes two arguments: the lock (`mutex` or `spin`) and the length
of the critical section (`short` or `long`). The first one picks the pair of thread functions
and the lock to initialize. The second one sets the global flag `long_cs`. 10 deposit threads do
`balance++` and 10 withdraw threads do `balance--`, each 1,000 times and each inside the lock.
When `long_cs` is set, the thread also calls `usleep(100)` while it holds the lock.

Both variants use the same number of iterations, so all four cases do the same amount of work
and only the lock and the length of the critical section change.

```
time ../bin/ass2 mutex short
time ../bin/ass2 spin short
time ../bin/ass2 mutex long
time ../bin/ass2 spin long
```

**Output:**

![Output of ass2](screenshots/ass2.png)

**Observations.**

| Case | Final balance | real | user | sys |
|---|---|---|---|---|
| mutex + short | 0 | 0.010 s | 0.009 s | 0.053 s |
| spin + short | 0 | 0.020 s | 0.131 s | 0.004 s |
| mutex + long | 0 | 3.093 s | 0.035 s | 0.240 s |
| spin + long | 0 | 3.191 s | 28.701 s | 0.046 s |

1. **The final balance is 0 in all four cases.** Both locks protect `balance` correctly.
2. **Short critical section: both locks are fast.** All 20,000 operations finish in a few
   hundredths of a second, and a large part of that is just creating and joining the 20
   threads. The difference between the two locks is so small that it changes from run to run. The pattern
   is still visible: the mutex spends its time in the kernel (`sys`), putting waiting threads
   to sleep and waking them up, and the spinlock spends it in user space (`user`), spinning.
3. **Long critical section: same wall-clock time, very different CPU time.** The 20,000
   `usleep(100)` calls run one after another, because each one happens while the lock is held,
   so both versions take about 3.1 s. The mutex used only 0.28 s of CPU time in total, because
   waiting threads sleep. The spinlock used 28.7 s of CPU time, about 9 times the wall-clock
   time: the waiting threads kept spinning on the CPU cores the whole time while the lock
   holder was asleep inside `usleep`. With 20 threads on a 14-core machine there are more
   threads than cores, so the spinning threads also take CPU time away from the thread that
   holds the lock.

**Short answer.** With a short critical section the lock is held only for nanoseconds, so a
spinning thread gets the lock quickly and avoids the cost of sleeping and waking up in the
kernel; this is the case spinlocks are designed for, and here both locks finished in a few
hundredths of a second. With a long critical section the mutex is clearly better: waiting
threads sleep and the program used only 0.28 s of CPU, while with the spinlock the waiting
threads burned 28.7 s of CPU in about the same 3.1 s of wall-clock time, without doing any
useful work.
Spinning is worse whenever the lock is held for a long time, especially when the holder sleeps,
blocks or is preempted while holding it, or when there are more threads than cores, because the
spinners waste CPU time that the lock holder and other threads could use.

---

## Problem 3 — Bounded Buffer (Producer–Consumer with Semaphores + Mutex)

```c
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
```

**How it works.** There are 3 producers and 2 consumers. Each producer makes K = 8 items, so
24 items are produced in total, and each consumer takes 24 / 2 = 12 of them. Each thread gets
its number through `arg`. A producer makes the item `id * 100 + i`, so the output shows which
producer an item came from (for example, producer 2 makes 200, 201, …).

The producers and consumers follow the steps from the task. A producer waits on `empty_slots`,
locks `buffer_mutex`, writes into `buffer[in_pos]`, advances `in_pos` circularly with
`% BUFFER_SIZE`, unlocks and posts `full_slots`. A consumer does the same in reverse with
`full_slots`, `out_pos` and `empty_slots`. The `printf` is inside the mutex, so the printed
order is the real order of the buffer operations.

The program stops when all items have been produced and consumed: each thread returns after
its fixed number of items, and `main` prints the last line only after joining all 5 threads.

**Output:**

![Output of ass3](screenshots/ass3.png)

**Observations.**

1. **The buffer never holds more than 8 items.** Producers can never get more than 8 items
   ahead of the consumers: when all 8 slots are full, a producer blocks inside
   `sem_wait(&empty_slots)` until a consumer frees a slot. In the screenshot the buffer got up
   to 7 items at once (after `Producer 3 put 302`, slots 6, 7 and 0–4 were full) before the
   consumers caught up.
2. **The positions wrap around.** After slot 7 the next position is slot 0, for example
   `Producer 2 put 201 into slot 7` is followed by `Producer 2 put 202 into slot 0`.
3. **Every item is consumed exactly once.** Each of the 24 items (100–107, 200–207, 300–307) is
   put into the buffer once and taken out once, and consumers take them in the same order the
   producers put them in. No item is lost and none is taken twice.
4. **The order of producers and consumers changes between runs.** It depends on the scheduler.
   Often one thread does several operations in a row (for example, `Consumer 1` took six items
   in a row at the start), because it keeps running until its time slice ends or it blocks.
   The program always ends with `All 24 items produced and consumed`.

**Short answer.** The semaphores only count how many slots are free and how many are full; they
do not stop two threads from working on the buffer at the same time. When two or more slots are
free, two producers can both pass `sem_wait(&empty_slots)`, read the same `in_pos`, write into
the same slot and advance `in_pos` twice, so one item is overwritten and an empty slot is later
read as an item (two consumers can take the same item from `out_pos` in the same way). The mutex
makes "use `buffer[pos]` and advance `pos`" one step that only one thread at a time can do.

---

## Problem 4 — Ordered Printing A → B → C (Semaphores)

```c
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
```

**How it works.** All three threads (`thread_a`, `thread_b`, `thread_c`) run the same function
`run`. Each thread gets its number through `arg`: 0, 1 or 2. From that number it computes its
letter (`'A' + id`) and the number of the next thread (`(id + 1) % 3`, so A → B → C → A). The
array `sems` maps a number to its semaphore: `sems[0]` is `sem_a`, `sems[1]` is `sem_b` and
`sems[2]` is `sem_c`.

`sem_a` starts at 1 and `sem_b` and `sem_c` start at 0, so only A can start. In every iteration
a thread waits on its own semaphore, prints, and posts the semaphore of the next thread.

**Output:**

![Output of ass4](screenshots/ass4.png)

**Observations.**

1. **The order is always correct.** I ran the program 200 times, and every run printed exactly
   `A 0 B 0 C 0 A 1 B 1 C 1 … A 4 B 4 C 4`.
2. **At any moment exactly one semaphore is 1.** It works like a token: only the thread whose
   semaphore is 1 can print, and it passes the token on to the next thread with `sem_post`.
   It does not matter which thread the scheduler starts first; if B or C runs before A, it
   simply blocks in `sem_wait`.
3. **There is no busy-waiting.** A thread that is not its turn sleeps inside `sem_wait` and
   uses no CPU. No mutex is needed around `printf`, because only one thread can print at a time.

**Short answer.** `sleep()` only delays a thread for some time; it does not wait for the other
thread to actually finish its step. If the scheduler runs the previous thread late, for example
because the system is busy, a thread can wake up and print before it, so the order breaks.
A semaphore makes the thread wait until the previous thread has really printed, however long
that takes.

---

## Problem 5 — Limited Resources: Printer Pool (Counting Semaphore)

```c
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
```

**How it works.** There are K = 3 printers and N = 5 print jobs. The counting semaphore
`printers` starts at 3 and counts the free printers. A job calls `sem_wait(&printers)` to take a
printer; if all 3 are taken, it sleeps until another job calls `sem_post(&printers)`.

To show how many jobs are printing at the same time, the jobs share the counter `active`,
protected by `counter_mutex`. A job increments it when it starts printing and decrements it
when it is done, and every log line shows its value. `max_active` remembers the highest value
`active` ever reached, and `main` prints it at the end. A job decrements `active` before it
calls `sem_post`, so the counter never shows fewer printers in use than there really are.

**Output:**

![Output of ass5](screenshots/ass5.png)

**Observations.**

1. **The first three jobs get a printer at once.** Jobs 4 and 5 print `waiting` and only start
   printing after the first jobs are done. In the screenshot, jobs 1, 3 and 2 started at almost
   the same moment and printed for the same 0.2 s, so all three finished together (`active`
   went down to 0) before jobs 4 and 5 got their printers.
2. **`active` is never higher than 3.** The program ends with
   `Max printers in use at once: 3 (K = 3)`; this was the same in 30 runs.

**Short answer.** If the semaphore starts at 1, it works like a mutex: only one job can print at a
time and the other two printers are never used, so the program is still correct but slower
(5 × 0.2 s = 1 s instead of about 0.4 s). If it starts at a value larger than the number of
printers, more jobs than printers enter the printing section at the same time (`active` would go
above 3), so two jobs would use the same printer and the limit is no longer enforced.
