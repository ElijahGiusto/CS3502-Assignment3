// ============================================
// consumer.c - Consumer process completed
// Name: Elijah Giusto
// Section: CS3502 04
// ============================================
#include "buffer.h"

// Global variables for cleanup
shared_buffer_t* buffer = NULL;
sem_t* mutex = NULL;
sem_t* empty = NULL;
sem_t* full = NULL;
int shm_id = -1;

void cleanup() 
{
    // Detach shared memory
    if (buffer != NULL) 
    {
        shmdt(buffer);
        buffer = NULL;
    }

    // Close semaphores
    if (mutex != SEM_FAILED && mutex != NULL) sem_close(mutex);
    if (empty != SEM_FAILED && empty != NULL) sem_close(empty);
    if (full != SEM_FAILED && full != NULL) sem_close(full);
}

void signal_handler(int sig) 
{
    printf("\nConsumer: Caught signal %d, cleaning up...\n", sig);
    cleanup();
    exit(0);
}

/* Helper: wait for full slot with timeout seconds.
   Returns 0 on success, -1 on error */
int wait_for_full_with_timeout(int seconds) 
{
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts) == -1) return -1;
    ts.tv_sec += seconds;
    return sem_timedwait(full, &ts);
}

int main(int argc, char* argv[]) 
{
    if (argc != 3) 
    {
        fprintf(stderr, "Usage: %s <consumer_id> <num_items>\n", argv[0]);
        exit(1);
    }

    int consumer_id = atoi(argv[1]);
    int num_items = atoi(argv[2]);

    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // Seed random number generator
    srand(time(NULL) + consumer_id * 100);

    // TODO: Attach to shared memory
    shm_id = shmget(SHM_KEY, sizeof(shared_buffer_t), 0666);
    if (shm_id < 0) 
    {
        perror("shmget (consumer) - shared memory not found");
        exit(1);
    }
    buffer = (shared_buffer_t*) shmat(shm_id, NULL, 0);
    if (buffer == (void*) -1) 
    {
        perror("shmat (consumer)");
        exit(1);
    }

    // TODO: Open semaphores (don't use O_CREAT - producer creates them)
    mutex = sem_open(SEM_MUTEX, 0);
    if (mutex == SEM_FAILED) 
    {
        perror("sem_open mutex (consumer)");
        cleanup();
        exit(1);
    }

    empty = sem_open(SEM_EMPTY, 0);
    if (empty == SEM_FAILED) 
    {
        perror("sem_open empty (consumer)");
        cleanup();
        exit(1);
    }

    full = sem_open(SEM_FULL, 0);
    if (full == SEM_FAILED) 
    {
        perror("sem_open full (consumer)");
        cleanup();
        exit(1);
    }

    printf("Consumer %d: Starting to consume %d items\n", consumer_id, num_items);

    // TODO: Main consumption loop
    for (int i = 0; i < num_items; i++) 
    {
        // TODO: Wait for full slot (with 5s timeout)
        if (wait_for_full_with_timeout(5) == -1) 
        {
            if (errno == ETIMEDOUT) 
            {
                fprintf(stderr, "Consumer %d: timeout waiting for items (consumed %d/%d)\n",
                        consumer_id, i, num_items);
                break;
            } 
            else 
            {
                perror("sem_timedwait(full)");
                break;
            }
        }

        // TODO: Enter critical section
        if (sem_wait(mutex) == -1) 
        {
            perror("sem_wait(mutex) (consumer)");
            /* cannot reliably restore semaphones here; exit */
            break;
        }

        // TODO: Remove item from buffer
        item_t item = buffer->buffer[buffer->tail];
        buffer->tail = (buffer->tail + 1) % BUFFER_SIZE;
        buffer->count--;

        printf("Consumer %d: Consumed value %d from Producer %d\n",
               consumer_id, item.value, item.producer_id);
        fflush(stdout);

        // TODO: Exit critical section
        if (sem_post(mutex) == -1) 
        {
            perror("sem_post(mutex) (consumer)");
            break;
        }

        // TODO: Signal empty slot
        if (sem_post(empty) == -1) 
        {
            perror("sem_post(empty) (consumer)");
            break;
        }

        // Simulate consumption time
        usleep(rand() % 100000);
    }

    printf("Consumer %d: Finished consuming %d items\n", consumer_id, num_items);
    cleanup();
    return 0;
}
