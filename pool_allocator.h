/*
 *  Written in C
 *  Custom memory allocator
 */

#ifndef POOL_ALLOC_H
#define POOL_ALLOC_H

#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>




#define MAX_NUM_POOLS 64  //Max number of pools that a process can keep active at a time

/*
 * pool element structure:
 *  -contains pointer to the next and previous pool element
 *  -contains flexible array pointer to the actual data storage location
 */

typedef struct pool_element{
    struct pool_element* prev;
    struct pool_element* next;
    uint8_t ptr[];
}pool_element;


/*
 *  actual pool structure
 *   - pool_element_size - size of each element
 *   - num_elements - total numeber of elements in the pool
 *   - pool_addr - mmap returns this pool address (pool address)
 *   - freelist - pointer to the next free element from the pool
 *   - internal_size - raw size of each element in the pool
 *   - lock - mutex lock for thread safety
 *   -in use - to check if the pool is being used or not.
 */

typedef struct pool{
    size_t element_size;
    size_t num_elements;
    void* addr;
    pool_element* freelist_head;
    size_t internal_size;
    pthread_mutex_t lock;
    int in_use;
}pool;


/*
 * File contains function definition for the Pool Allocator
 */

/*
 * Creates pool of num_elements each of size pool_element_size
 * return a uinque pool id
 */

int create_pool(size_t pool_element_size , size_t num_elements);


/*
 * Destorys the Pool and returns the memory back to the OS.
 */

int destroy_pool(int pool_id);

/*
 * Returns an Uninitialsed memory of size pool_element_size from the pool
 */

void* pool_get(int pool_id);

/*
 * Returns the pool element back to the pool
 */

void pool_free(int pool_id , void* memory);

#endif //POOL_ALLOC_H
