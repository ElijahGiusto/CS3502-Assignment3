// ============================================
// producer.c - Producer process completed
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

    // Close semaphores (don't unlink - other processes may be using)
    if (mutex != SEM_FAILED && mutex != NULL) sem_close(mutex);
    if (empty != SEM_FAILED && empty != NULL) sem_close(empty);
    if (full != SEM_FAILED && full != NULL) sem_close(full);
}

void signal_handler(int sig) 
{
    printf("\nProducer: Caught signal %d, cleaning up...\n", sig);
    cleanup();
    exit(0);
}

int main(int argc, char* argv[]) 
{
    if (argc != 3) 
    {
        fprintf(stderr, "Usage: %s <producer_id> <num_items>\n", argv[0]);
        exit(1);
    }

    int producer_id = atoi(argv[1]);
    int num_items = atoi(argv[2]);

    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // Seed random number generator
    srand(time(NULL) + producer_id);

    // TODO: Attach to shared memory
    /* Try to create exclusive so first creator initializes the buffer */
    shm_id = shmget(SHM_KEY, sizeof(shared_buffer_t), IPC_CREAT | IPC_EXCL | 0666);
    if (shm_id >= 0) 
    {
        /* We created it, attach and initialize */
        buffer = (shared_buffer_t*) shmat(shm_id, NULL, 0);
        if (buffer == (void*) -1) 
        {
            perror("shmat (creator)");
            exit(1);
        }
        buffer->head = 0;
        buffer->tail = 0;
        buffer->count = 0;
    } 
    else if (errno == EEXIST) 
    {
        /* Already exists, just attach */
        shm_id = shmget(SHM_KEY, sizeof(shared_buffer_t), 0666);
        if (shm_id < 0) 
        {
            perror("shmget (existing)");
            exit(1);
        }
        buffer = (shared_buffer_t*) shmat(shm_id, NULL, 0);
        if (buffer == (void*) -1) 
        {
            perror("shmat (attach)");
            exit(1);
        }
    } 
    else 
    {
        perror("shmget");
        exit(1);
    }

    // TODO: Open semaphores
    /* Create/open named semaphores with initial values per assignment */
    mutex = sem_open(SEM_MUTEX, O_CREAT, 0644, 1);
    if (mutex == SEM_FAILED) 
    {
        perror("sem_open mutex");
        cleanup();
        exit(1);
    }

    empty = sem_open(SEM_EMPTY, O_CREAT, 0644, BUFFER_SIZE);
    if (empty == SEM_FAILED) 
    {
        perror("sem_open empty");
        cleanup();
        exit(1);
    }

    full = sem_open(SEM_FULL, O_CREAT, 0644, 0);
    if (full == SEM_FAILED) 
    {
        perror("sem_open full");
        cleanup();
        exit(1);
    }

    printf("Producer %d: Starting to produce %d items\n", producer_id, num_items);

    // TODO: Main production loop
    for (int i = 0; i < num_items; i++) 
    {
        // Create item
        item_t item;
        item.value = producer_id * 1000 + i;
        item.producer_id = producer_id;

        // TODO: Wait for empty slot
        if (sem_wait(empty) == -1)
        {
            perror("sem_wait(empty)");
            break;
        }

        // TODO: Enter critical section
        if (sem_wait(mutex) == -1) 
        {
            perror("sem_wait(mutex)");
            /* Attempt to restore empty semaphore before exit */
            sem_post(empty);
            break;
        }

        // TODO: Add item to buffer
        buffer->buffer[buffer->head] = item;
        buffer->head = (buffer->head + 1) % BUFFER_SIZE;
        buffer->count++;

        printf("Producer %d: Produced value %d\n", producer_id, item.value);
        fflush(stdout);

        // TODO: Exit critical section
        if (sem_post(mutex) == -1) 
        {
            perror("sem_post(mutex)");
            break;
        }

        // TODO: Signal item available
        if (sem_post(full) == -1) 
        {
            perror("sem_post(full)");
            break;
        }

        // Simulate production time
        usleep(rand() % 100000);
    }

    printf("Producer %d: Finished producing %d items\n", producer_id, num_items);
    cleanup();
    return 0;
}
