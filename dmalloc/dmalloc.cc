#define DMALLOC_DISABLE 1
#include "dmalloc.hh"
#include <cassert>
#include <cstring>
#include <stddef.h>
#include <math.h>


#define MY_SIZE_MAX 18446744073709551615UL
#define KEY 0xABCDEF
#define SECRET 0xFEBCBA
#define SIZE_KEY 12345
// global variable to contain statistics about the heap
struct dmalloc_stats global_stats = {0, 0, 0, 0, 0, 0, 0, 0};

allocation_info* allocations = NULL;// store info about each allocation, used in the leak report

size_t memory_index = 0; // unique index for each allocation, used to check for double frees

/**
 * dmalloc(sz,file,line)
 *      malloc() wrapper. Dynamically allocate the requested amount `sz` of memory and 
 *      return a pointer to it 
 * 
 * @arg size_t sz : the amount of memory requested 
 * @arg const char *file : a string containing the filename from which dmalloc was called 
 * @arg long line : the line number from which dmalloc was called 
 * 
 * @return a pointer to the heap where the memory was reserved
 */
void* dmalloc(size_t sz, const char* file, long line) {
    (void) file, (void) line;   // avoid uninitialized variable warnings
    // Your code here.

    if (sz == 0) {
        return nullptr;
    }

    if (sz > (MY_SIZE_MAX - sizeof(block_t))) { // check for overflow
        global_stats.nfail++;
        global_stats.fail_size += sz;
        return nullptr;
    }

    block_t* ptr = (block_t*)base_malloc(sizeof(block_t) + sz + sizeof(size_t));
    if (ptr) {
        // *((size_t*)ptr) = sz;   // This line might be readded if doesn't work
        ptr->size = sz;
        ptr->index = memory_index;
        ptr->key = KEY;
        
        memory_index++;

        global_stats.nactive++;
        global_stats.active_size += sz;
        global_stats.ntotal++;
        global_stats.total_size += sz;

        if (!global_stats.heap_min || (uintptr_t)ptr < global_stats.heap_min) {
            global_stats.heap_min = (uintptr_t)ptr;
        }
        if (!global_stats.heap_max || (uintptr_t)ptr + sz > global_stats.heap_max) {
            global_stats.heap_max = (uintptr_t)ptr + sz + sizeof(block_t);
        }

        for (int i = 0; i < 8; i++) {
            *((char*)ptr->data + sz + i) = "SECRETS"[i];
        }

        allocation_info* node = (allocation_info*)base_malloc(sizeof(allocation_info));
        node->address = ptr->data;
        node->size = sz;
        node->file = file;
        node->line = line;
        node->index = ptr->index;

        if(!allocations){
            allocations = node;
            node->next = NULL;
        } else {
            node->next = allocations;
        }
        
        allocations = node;
        return (void*)ptr->data ;
    } else {
        global_stats.nfail++;
        global_stats.fail_size += sz;
        return ptr;
    }
    
}

/**
 * dfree(ptr, file, line)
 *      free() wrapper. Release the block of heap memory pointed to by `ptr`. This should 
 *      be a pointer that was previously allocated on the heap. If `ptr` is a nullptr do nothing. 
 * 
 * @arg void *ptr : a pointer to the heap 
 * @arg const char *file : a string containing the filename from which dfree was called 
 * @arg long line : the line number from which dfree was called 
 */
void dfree(void* ptr, const char* file, long line) {
    (void) file, (void) line;   // avoid uninitialized variable warnings
    
    // Your code here.
    if (ptr == nullptr) {       
        return;
    }
    
    // check if the pointer is not in the heap and as such out of bounds
    if ((uintptr_t)ptr < global_stats.heap_min || (uintptr_t)ptr > global_stats.heap_max) { 
        fprintf(stderr, "MEMORY BUG: %s:%ld: invalid free of pointer %p, not in heap", file, line, ptr);
        abort();
    }

    block_t* block_ptr = (block_t*)((char*)ptr - sizeof(block_t));

    if (((uintptr_t)block_ptr % alignof(block_t) != 0)) { // check if it allocated with malloc and as such is not alligned properly
        fprintf(stderr, "MEMORY BUG: %s:%ld: invalid free of pointer %p, not allocated", file, line, ptr);
        abort();
    }

    if (!block_ptr){ // in case the pointer is not in the heap
        fprintf(stderr, "MEMORY BUG: %s:%ld: invalid free of pointer %p, not in heap", file, line, ptr);
        abort();
    }


    if ((uintptr_t)block_ptr < global_stats.heap_min || (uintptr_t)block_ptr > global_stats.heap_max) { // check it the pointer is not in the heap and as such out of bounds
        fprintf(stderr, "MEMORY BUG: %s:%ld: invalid free of pointer %p, not in heap", file, line, ptr);
        abort();
    }

    if (block_ptr->size == SIZE_KEY) { // create a specific key to check for when a pointer is freed, if the key is already there then it means that the pointer was already freed and we have a double free
        fprintf(stderr, "MEMORY BUG: %s:%ld: invalid free of pointer %p, double free", file, line, ptr);
        abort();
    }

    if((block_ptr->key != KEY)){ // check if the pointer was allocated with malloc by using a key that is only added to blocks allocated with malloc, if the key is not there then it means that the pointer was not allocated with malloc and as such is an invalid free
        fprintf(stderr, "MEMORY BUG: %s:%ld: invalid free of pointer %p, not allocated\n", file, line, ptr);

        // cases where the pointer is in an allocated block but not at the start
        if(!allocations->next){ 
            uintptr_t difference = (uintptr_t)ptr - (uintptr_t)allocations->address;
            fprintf(stderr, "%s:%ld: %p is %lu bytes inside a %zu byte region allocated here", allocations->file, allocations->line, ptr, difference, allocations->size);
            abort();
        }

        allocation_info* curr = allocations;
        while(curr->next){
            if ((uintptr_t)ptr > (uintptr_t)curr->address && (uintptr_t)ptr < (uintptr_t)curr->next->address) { 
                uintptr_t difference = (uintptr_t)ptr - (uintptr_t)curr->address;
                fprintf(stderr, "%s:%ld: %p is %lu bytes inside a %zu byte region allocated here", curr->file, curr->line, ptr, difference, curr->size);
                break;
            }
            curr = curr->next;
        }
        abort();
    }

    // check for the secret key to detect wild writes, if the key is not there then it means that there was a wild write and the memory was corrupted
    for (int i = 0; i < 8; i++) { 
        if (*((char*)block_ptr->data + block_ptr->size + i) != "SECRETS"[i]) {
            fprintf(stderr, "MEMORY BUG: %s:%ld: detected wild write during free of pointer %p", file, line, ptr);
            abort();
        }
    }


    allocation_info* curr = allocations;

    if (curr->address == ptr){
        allocations = curr->next;
        base_free(curr);
    } else {
        while (curr->next){
            if (curr->next->address == ptr) {
                break;
            }
            curr = curr->next;
        }

        // if we reach the end and the block's index is smaller than the memory index it means it was already freed and we have a double free
        if(!curr->next && block_ptr->index < memory_index){
            fprintf(stderr, "MEMORY BUG: %s:%ld: invalid free of pointer %p, double free", file, line, ptr);
            abort();
        }

        allocation_info* to_free = curr->next;
        curr->next = to_free->next;
        base_free(to_free);
    }

    size_t size = block_ptr->size;
    block_ptr->key = 0;
    block_ptr->size = SIZE_KEY;
    global_stats.nactive--;
    global_stats.active_size -= size;
   

    base_free(block_ptr);

}

/**
 * dcalloc(nmemb, sz, file, line)
 *      calloc() wrapper. Dynamically allocate enough memory to store an array of `nmemb` 
 *      number of elements with wach element being `sz` bytes. The memory should be initialized 
 *      to zero  
 * 
 * @arg size_t nmemb : the number of items that space is requested for
 * @arg size_t sz : the size in bytes of the items that space is requested for
 * @arg const char *file : a string containing the filename from which dcalloc was called 
 * @arg long line : the line number from which dcalloc was called 
 * 
 * @return a pointer to the heap where the memory was reserved
 */
void* dcalloc(size_t nmemb, size_t sz, const char* file, long line) {
    // Your code here (to fix test014).

    if (nmemb == 0 || sz == 0) { // return a null pointer for base case
        return nullptr;
    }

    if (nmemb > MY_SIZE_MAX / sz){ // check for overflow
        global_stats.nfail++;
        global_stats.fail_size += nmemb * sz;
        return nullptr;
    }
    void* ptr = dmalloc(nmemb * sz, file, line);
    if (ptr) {
        memset(ptr, 0, nmemb * sz);
    }
    return ptr;
}

/**
 * get_statistics(stats)
 *      fill a dmalloc_stats pointer with the current memory statistics  
 * 
 * @arg dmalloc_stats *stats : a pointer to the the dmalloc_stats struct we want to fill
 */
void get_statistics(dmalloc_stats* stats) {
    // Stub: set all statistics to enormous numbers
    // memset(stats, 255, sizeof(dmalloc_stats));
    // Your code here.
    *stats = global_stats;
}

/**
 * print_statistics()
 *      print the current memory statistics to stdout       
 */
void print_statistics() {
    dmalloc_stats stats;
    get_statistics(&stats);

    printf("alloc count: active %10llu   total %10llu   fail %10llu\n",
           stats.nactive, stats.ntotal, stats.nfail);
    printf("alloc size:  active %10llu   total %10llu   fail %10llu\n",
           stats.active_size, stats.total_size, stats.fail_size);

}

/**  
 * print_leak_report()
 *      Print a report of all currently-active allocated blocks of dynamic
 *      memory.
 */
void print_leak_report() {
    // Your code here.

    allocation_info* curr = allocations;
    while(curr){
        printf("LEAK CHECK: %s:%ld: allocated object %p with size %zu\n", curr->file, curr->line, curr->address, curr->size);
        allocation_info* to_free = curr;
        curr = curr->next;
        base_free(to_free); // free the memory allocated to the allocations during the program
    }

}