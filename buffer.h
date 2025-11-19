// ============================================
// buffer.h - Shared definitions
// Name: Elijah Giusto
// Section: CS3502 04
 // ============================================
#ifndef BUFFER_H
#define BUFFER_H

// Required includes for both producer and consumer
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <semaphore.h>
#include <fcntl.h>
#include <string.h>
#include <signal.h>
#include <time.h>

// Constants for shared memory and semaphores
#define BUFFER_SIZE 10
#define SHM_KEY 0x1234
#define SEM_MUTEX "/sem_mutex"
#define SEM_EMPTY "/sem_empty"
#define SEM_FULL "/sem_full"

// Define the item structure (item_t)
// Each item contains:
//   - The data value
//   - Which producer created it
typedef struct
{
    int value;       
    int producer_id;  
} item_t;

// Define the shared buffer structure (shared_buffer_t)
// The buffer contains:
//   - An array of items
//   - Variables to track the buffer state
typedef struct 
{
    item_t buffer[BUFFER_SIZE];
    int head;
    int tail;   
    int count;  
} shared_buffer_t;

#endif
