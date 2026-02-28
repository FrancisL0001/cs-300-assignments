Project 2: DMalloc
===================

<!-- TODO: Fill this out. -->

## Design Overview:

The program revolves and relies essentially on two custom datatypes created to make the management of data as easy and controlled as possible: ___block_t___ and ___allocation_info___. 

### Block_t

This is the structure to store allocated bits of memory that were made with dmalloc. It is defined as follow:

```C++
typedef struct block_t{
    size_t size;
    size_t index;
    unsigned long key;
    alignas(max_align_t) unsigned char data[];//alignas function allocated the rest of the size given using malloc to data with appropriate padding
} block_t;
```

It is designed to store the __size__ of the allocated piece of memory, a custom unique __key__, and a unique __index__ for the portion of memory that was allocated. That way, the __data__ component is returned to the user as the functional portion of memory that they are allowed to use, and an additional 8 bytes are provided above the initial size to cater for overflows. The __index__ part is managed using a global variable that increases every time a new block of memory is allocated and built such that each block's index is unique.

### allocation_info

This structure is built to store key information about every block allocated for purposes of checking that everyblock is freed at the end. It contains unique key information about every allocated block of memory and is defined as follow:

```C++
typedef struct allocation_info {
    size_t size;
    const char* file;
    long line;
    void* address;
    size_t index;
    allocation_info* next;
} allocation_info;
```

As we can see, it stores the __size__ of each allocated block, the __file__ and __line__ where it was allocated, the memory __address__ where the block starts, the unique __index__ of that assigned memory, and the memory address of the __next__ assigned block(this is NULL if it we are at the last assigned block). This structure is built to work like a linked list in more ways that one, every block is freed when the corresponding memory block get's freed, and is also freed at the end of the ___get_leak_report()___ function in case there were memory leaks.


### dmalloc() overview

[dmalloc()](/projects/dmalloc/dmalloc.cc) is built to rely heavily on __block_t__ and __allocation_info__. It contains two base cases that check for a 0 size, in which case the ```nullptr``` is returned, and a case for when a too big block of memory is tried to be allocated, in which case ```global_stats``` is updated and the ```nullptr``` is returned.

It relies on block_t as such. A block of memory is allocated to be of the size of a (block_t + sz(user requested size) + sizeof(size_t)[8 bytes]). The first couple bytes store the allocated size, program unique key, and the memory block's unique index. The next sz bytes are returned to the user for normal use while the last 8 bytes store the word "SECRETS" which is used to check if the memory is ever overflow(in which case the content of the last 8 bytes would change). 

Following this, the contents of global_stats are updated depending on whether or not the allocation was successful, and the allocation is added to the ```allocations``` list(global variable) with the related data. 


### dcalloc() overview

[dcalloc()](/projects/dmalloc/dmalloc.cc) is built on dmalloc() and just contains a base case to fail in case a block of memory too big is being allocated at which point a    ```nullptr``` is returned and global_stats updated to reflect this.

> ___Note___: we defined ``MY_SIZE_MAX`` to contain the maximum allocatable size since SIZE_MAX was erroring.


### dfree() overview

This function does a lot of lifting, taking care of the many edge cases devised by the professor. It checks for validity of the provided block to be freed, frees the nodes in ``allocations``, and updates the contents of ```global_stats``` to reflect the freeing of memory blocks. 

Not much is to be said about the methods used here as they are mostly standard. 


### print_statistics() and print_leak_report()

These two merely iterate through the contents of `global_stats` and `allocations` respectively, printing what is found and freeing the allocated memory(case of print_leak_report())



## Collaborators:

This program was, unfortunately, only designed by me. Willing to be put in contact with any person with whom I can collaborate on later projects tho.

## Extra Credit attempted:

No

## Approximately how long did it take for you to complete DMalloc?

Being real, I started when the handout was given, spent about a day(like 4 hours) trying to complete step 1 but got stuck on test007 or test008(can't quite remember, maybe both), and gave up. I then completed the rest of the assignment mostly in 2 days towards the end of the time given, probably the likes of 6-8 hours of actual thinking, coding and debugging(not counting time for the README).

## How do you rank the difficulty of DMalloc, compared to Snake?

---Most difficult---  

___DMalloc___ (it was somewhat more conceptually demanding)

---Least difficult---

___Snake___(longer, broaded, and oddly annoying but less conceptually demanding)