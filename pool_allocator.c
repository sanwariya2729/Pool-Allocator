/*
 * Pool allocator main file - contains function definition for the memory allocation function defined in Q4.h
 *
 *  Pool allocator has create_pool which takes number of elements and size of each element as input and returns the pool_id of newely created pool
 *   destroy_pool dissolves the pool and returns the memory back to the OS
 *   get_pool get a pool_elemet from the pool
 *   pool_free returns the memory block back to the pool
 *
 */

#include "Q4.h"

/*
 * pool table - list of all the pools that is available to the process.
 */
static pool pool_table[MAX_NUM_POOLS];

/*
 * creates new pool and assigns the metadata.
 * returns the unique pool_id
 */

int create_pool(size_t pool_element_size ,size_t num_elements){
    
    //check for a free slot
    int id = -1;
    for (int i = 0; i < MAX_NUM_POOLS; i++) {
        if (!pool_table[i].in_use) {
        id = i;
        break;
        }
    }
    if(id == -1){
        //no free slots avalilable - max no. of pools active
        return -1;
    }

    size_t page_size = sysconf(_SC_PAGESIZE);
    size_t internal_size = sizeof(pool_element) + pool_element_size;
    size_t total_size = internal_size*num_elements;

    size_t aligned_size = ((total_size + page_size - 1) / page_size )* page_size;  // to page allign the memory
    
    //requesting page alligned memory to create pool.
    void* addr = mmap(NULL, aligned_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (addr == MAP_FAILED) {
        return -1;
    }
    
    //initialise the pool metadata
    pool *curr_pool = &pool_table[id];

    curr_pool->element_size  = pool_element_size;
    curr_pool->internal_size = internal_size;
    curr_pool->num_elements  = num_elements;
    curr_pool->addr = addr;

    curr_pool->freelist_head = NULL;
    curr_pool->in_use = 1;

    pthread_mutex_init(&curr_pool->lock, NULL);

    pool_element* current = (pool_element*)addr;

    //creating freelist
    for(size_t i = 0; i < num_elements; i++) {
    if(i == 0){
      curr_pool->freelist_head = current;
      current->prev = NULL;
    } else {
      current->prev = (pool_element*)((uint8_t*)current - internal_size);
    }

    if(i == num_elements - 1) {
      current->next = NULL;
    } else {
      current->next = (pool_element*)((uint8_t*)current + internal_size);
    }

    current = current->next;

  }

  return id;

}

/*
 * pool_get-
 * cheks if the pool has memory to allocate 
 * returns an uninitialised pointer to the memory block
 * else returns NULL
 */

void* pool_get(int pool_id) {
  if (pool_id < 0 || pool_id >= MAX_NUM_POOLS) {
    return NULL;
  }

  pool *p = &pool_table[pool_id];
  if (!p->in_use) {
    return NULL;
  }

  pthread_mutex_lock(&p->lock);

  if (p->freelist_head == NULL) {
    pthread_mutex_unlock(&p->lock);
    return NULL;
  }

  pool_element* free_ele = p->freelist_head;
  p->freelist_head = free_ele->next;

  void *ptr = (void*)((uint8_t*)free_ele + sizeof(pool_element));

  pthread_mutex_unlock(&p->lock);
  return ptr;
}


/*
 * free_pool -
 *frees the memory block and returns the block to the pool_id
 *
 */

void pool_free(int pool_id, void* memory) {
  if (pool_id < 0 || pool_id >= MAX_NUM_POOLS || memory == NULL) {
    return;
  }

  pool *p = &pool_table[pool_id];
  if (!p->in_use) {
    return;
  }

  pthread_mutex_lock(&p->lock);

  pool_element* free_ele =(pool_element*)((uint8_t*)memory - sizeof(pool_element));

  free_ele->next = p->freelist_head;
  free_ele->prev = NULL;
  if (p->freelist_head) {
    p->freelist_head->prev = free_ele; 
  }
  p->freelist_head = free_ele;

  pthread_mutex_unlock(&p->lock);
}

/*
 *  uses munmap to deallocate the memory pool.
 */
int destroy_pool(int pool_id) {
  if (pool_id < 0 || pool_id >= MAX_NUM_POOLS) {
    return -1;
  }

  pool *p = &pool_table[pool_id];

  if (!p->in_use) {
    // already destroyed or never used
    return -1;
  }

  pthread_mutex_lock(&p->lock);

  size_t internal_size = p->internal_size;
  size_t num_elements = p->num_elements;
  size_t page_size = sysconf(_SC_PAGESIZE);
  size_t total_size= internal_size * num_elements;
  size_t aligned_size = ((total_size + page_size - 1) / page_size) * page_size;

  if (munmap(p->addr, aligned_size) == -1) {
    pthread_mutex_unlock(&p->lock);
    return -1;
  }

  pthread_mutex_unlock(&p->lock);
  pthread_mutex_destroy(&p->lock);

  // Clear entire struct
  memset(p, 0, sizeof(pool));

  return 0;
}

/* 
 * Advantages:
 *  - O(1) retrival of memory block
 *  - easy to give the memory back to the pool
 *
 *
 * limitations:
 *  - we can request a block from any pool (NO CHECK on isolation of pools) we can get a block as long as the pool has the block
 *      and we know the pool_id which is not unique for each pool created
 *
 *  - cannot increase the size of the pool dynamically.(we work with fixed size pool)
 *  - pool list keeps track of active pools and keeps it to 32 but it does not take into account that two differnt pools can get the same           pool_id (not unique)
 */

