#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "../io300.h"

/*
 *  student.c - Your implementation
 */

#ifndef CACHE_SIZE
#define CACHE_SIZE 8
#endif

#if (CACHE_SIZE < 4)
#error "internal cache size should not be below 4."
#error "if you changed this during testing, that is fine."
#error "when handing in, make sure it is reset to the provided value"
#error "if this is not done, the autograder will not run"
#endif

// Prototypes for helper functions defined later
int fetch(struct io300_file* const f);
int flush(struct io300_file* const f);

/*
 * This macro enables/disables the dbg() function. Use it to silence your
 * debugging info.
 * Use the dbg() function instead of printf debugging if you don't want to
 * hunt down 30 printfs when you want to hand in
 */
#define DEBUG_PRINT 0
#define DEBUG_STATISTICS 1

struct io300_file {
    /* read,write,seek all take a file descriptor as a parameter */
    int fd;
    /* this will serve as our cache */
    char* cache;

    // TODO: Your properties go here!

    /* Used for debugging, keep track of which io300_file is which */
    char* description;
    /* To tell if we are getting the performance we are expecting */
    struct io300_statistics {
        int read_calls;
        int write_calls;
        int seeks;
    } stats;
};

// data for the cache, first is position of the RW_head, second is 
// start_position of the cache in the file, third is number of valid bytes in the cache
int cache_data[3] = {0, 0, 0}; 


// cache
char cache[CACHE_SIZE];


/*
 *  Assert the properties that you would like your file to have at all times.
 *  Call this function frequently (like at the beginning of each function) to
 *   catch logical errors early on in development.
 */
static void check_invariants(struct io300_file* f) {
    assert(f != NULL);
    assert(f->cache != NULL);
    assert(f->fd >= 0);

    // TODO: Add more invariants
}

/*
 *  Wrapper around printf that provides information about the
 *  given file. You can turn off messages printed by this function
 *  by changing the DEBUG_PRINT macro above.
 */
static void dbg(struct io300_file* f, char* fmt, ...) {
    (void)f;
    (void)fmt;
#if (DEBUG_PRINT == 1)
    static char buff[300];
    size_t const size = sizeof(buff);
    int n = snprintf(buff, size,
                     // TODO: Add the fields you want to print when debugging
                     "{desc:%s, } -- ", f->description);
    int const bytes_left = size - n;
    va_list args;
    va_start(args, fmt);
    vsnprintf(&buff[n], bytes_left, fmt, args);
    va_end(args);
    printf("%s", buff);
#endif
}

struct io300_file* io300_open(const char* const path, int mode,
                              char* description) {
    if (path == NULL) {
        fprintf(stderr, "error: null file path\n");
        return NULL;
    }

    // Set flags for how file is created [DO NOT CHANGE THIS]
    int flags = O_CREAT | O_SYNC;
    switch (mode) {
        case MODE_READ:
            flags |= O_RDONLY;
            break;
        case MODE_WRITE:
            flags |= O_RDWR | O_TRUNC;
            break;
        case (MODE_READ | MODE_WRITE):
            flags |= O_RDWR;
            break;
        default:
            fprintf(stderr, "error: invalid file mode %02x\n", mode);
            return NULL;
    }

    int const fd =
        open(path, flags, S_IRUSR | S_IWUSR);  // DO NOT CHANGE THIS LINE
    if (fd == -1) {
        fprintf(stderr, "error: could not open file: `%s`: %s\n", path,
                strerror(errno));
        return NULL;
    }

    struct io300_file* const ret = malloc(sizeof(*ret));
    if (ret == NULL) {
        fprintf(stderr, "error: could not allocate io300_file\n");
        close(fd);
        return NULL;
    }

    ret->fd = fd;
    ret->cache = malloc(CACHE_SIZE);
    if (ret->cache == NULL) {
        fprintf(stderr, "error: could not allocate file cache\n");
        close(ret->fd);
        free(ret);
        return NULL;
    }
    // Initialize debugging info
    ret->description = description;
    ret->stats.read_calls = 0;
    ret->stats.write_calls = 0;
    ret->stats.seeks = 0;

    // TODO: Initialize your metadata!

    check_invariants(ret);
    dbg(ret, "Just finished initializing file from path: %s\n", path);
    return ret;
}

int io300_seek(struct io300_file* const f, off_t const pos) {
    check_invariants(f);
    f->stats.seeks++;

    // TODO: Implement!

    if (cache_data[2] == 0){
        if((long long)pos < CACHE_SIZE){
            cache_data[2] = read(f->fd, cache, 8);
            cache_data[0] = (int)pos;
            if(cache_data[2] == 0){
                for(int i = 0; i < (int)pos; i++){
                    cache[i] = '\0';
                }
                cache_data[2] = (int)pos;
            }
        } else {
            lseek(f->fd, pos, SEEK_SET);
            cache_data[2] = read(f->fd, cache, 8);
            cache_data[1] = pos;
            cache_data[0] = 0;
        }
        return pos;
    } else if ((long long)pos < (long long)(cache_data[1]+cache_data[2])){
        if(cache_data[1] > 0){
            cache_data[0] = (int)pos - cache_data[1];
        } else {
            cache_data[0] = pos;
        }
        return pos;
    } else {
        lseek(f->fd, cache_data[1], SEEK_SET);
        write(f->fd, cache, 8);
        lseek(f->fd, pos, SEEK_SET);
        cache_data[2] = read(f->fd, cache, 8);
        cache_data[0] = 0;
        cache_data[1] = pos;
        return pos;
    }
    return (off_t)-1;
}

int io300_close(struct io300_file* const f) {
    check_invariants(f);

#if (DEBUG_STATISTICS == 1)
    printf("stats: {desc: %s, read_calls: %d, write_calls: %d, seeks: %d}\n",
           f->description, f->stats.read_calls, f->stats.write_calls,
           f->stats.seeks);
#endif

    // TODO: Implement!

    if(cache_data[2] > 0){
        lseek(f->fd, cache_data[1], SEEK_SET);
        write(f->fd, cache, 8);
    }

    close(f->fd);
    free(f->cache);
    free(f);
    return 0;
}

/*
 * io300_filesize: Get the size of a file This function is part of the
 * io300 library: some tests will use it to get the file's current
 * size.  You may also use it as a helper for your implementation, or
 * modify it to better fit your design, but this is not required.
 *
 * WARNING:  this function makes a system call (fstat)!
 */
off_t io300_filesize(struct io300_file* const f) {
    check_invariants(f);
    struct stat s;
    int const r = fstat(f->fd, &s);  // system call!
    if (r >= 0 && S_ISREG(s.st_mode)) {
        return s.st_size;
    } else {
        return -1;
    }
}

int io300_readc(struct io300_file* const f) {
    check_invariants(f);

    // TODO: Implement!
    unsigned char c;
    // if (read(f->fd, &c, 1) == 1) {
    //     return c;
    // } else {
    //     return -1;
    // }
    if (cache_data[2] == 0){ // load the first 8 bytes into the cache if the cache is initially empty
        cache_data[2] = read(f->fd, cache, 8);
        if (cache_data[2] == 0){
            return -1;
        }
    } else if((cache_data[0] + 1) <= cache_data[2]){
        goto OK;
    } else if (cache_data[2] == CACHE_SIZE){
        lseek(f->fd, cache_data[1], SEEK_SET);
        write(f->fd, cache, 8);
        cache_data[2] = read(f->fd, cache, 8);
        cache_data[0] = 0;
        cache_data[1]+=8;
    } else {
        return -1;
    }

    

    OK:
    c = cache[cache_data[0]];
    cache_data[0]++;
    return c;
}




int io300_writec(struct io300_file* f, int ch) {
    check_invariants(f);
    // TODO: Implement!
    // unsigned char const c = (unsigned char)ch;
    // if (write(f->fd, &c, 1) == 1) {
    //     return c;
    // } else {
    //     return -1;
    // }


    unsigned char const c = (unsigned char)ch;
    if (cache_data[2] == 0){ // load the first 8 bytes into the cache if the cache is initially empty
        cache_data[2] = read(f->fd, cache, 8);
        if (cache_data[2] == -1){
            return -1;
        }

        if (cache_data[2] == 0){
            goto EMPTY_FILE;
        }
    } else if(cache_data[0] <= cache_data[2]){
        goto OK;
    } else if (cache_data[2] == CACHE_SIZE){
        loadnew:
        lseek(f->fd, cache_data[1], SEEK_SET);
        write(f->fd, cache, 8);
        cache_data[2] = read(f->fd, cache, 8);
        cache_data[0] = 0;
        cache_data[1]+=8;
    } else {
        EMPTY_FILE:
        cache_data[2]++;
        cache[cache_data[0]] = c;
        cache_data[0]++;
        return c;
    }

    

    OK:
    if (cache_data[0] == cache_data[2] && cache_data[2] < CACHE_SIZE){
        cache_data[2]++;
    } else if (cache_data[0] == CACHE_SIZE){
        goto loadnew;
    }
    cache[cache_data[0]] = c;
    cache_data[0]++;
    return c;
}

ssize_t io300_read(struct io300_file* const f, char* const buff,
                   size_t const sz) {
    check_invariants(f);

    // TODO: Implement!

    if (cache_data[2] == 0){  // check if there is data in the cache

        cache_data[2] = read(f->fd, cache, 8); // load data if cache empty
        if ((cache_data[2] == 0) || (cache_data[2] == -1)){ // return -1 if data loading failed
            return -1;
        }
        
        // check if data requested is larger than cache size and send to appropriate place
        if ((long long)sz > (long long)cache_data[2] && cache_data[2] == CACHE_SIZE){
            goto OVERFLOW;
        }

        // if we have enough data in cache, return what is needed of us
        for(size_t i = 0; i < sz; i++){
            buff[i] = cache[cache_data[0]];
            cache_data[0]++;
        }
        return sz;

    } else if((long long) (cache_data[0] + sz) <= (long long)cache_data[2]){ // check if data in cache is enough
        
        // return requested data if data in cache is enough
        for(size_t i = 0; i < sz; i++){
            buff[i] = cache[cache_data[0]];
            cache_data[0]++;
        }

        return sz;

    } else if (cache_data[2] == CACHE_SIZE){ // if data in cache is not enough, check that we're not at EOF

        OVERFLOW: // care for cases where more data needs to be loaded 

        int readable_bytes = CACHE_SIZE  - cache_data[0]; // find number of bytes we have
        int remaining_bytes = sz - readable_bytes; // number of additional bytes needed
        for (int i = 0; i < readable_bytes; i++){ // store the bytes we already have
            buff[i] = cache[cache_data[0]];
            cache_data[0]++;
        }

        // flush cache to file and load next data
        lseek(f->fd, cache_data[1], SEEK_SET);
        write(f->fd, cache, 8);

        if(remaining_bytes > CACHE_SIZE){
            char buffer[1000];
            int read_bytes = read(f->fd, buffer, remaining_bytes + 8); // get 8 more bytes than needed

            if (read_bytes == 0){
                return readable_bytes;
            }
            for(int i = 0; i < read_bytes; i++){ // store the requested data in buff
                buff[readable_bytes + i] = buffer[i];
                if(i >= remaining_bytes){
                    break;
                }
            }


            int pos = 0;
            if (read_bytes - 8 > 0){
                for (int i = read_bytes - 8; i < read_bytes; i++){ // store the last 8 loaded bytes in the cache
                    cache[pos] = buffer[i];
                    pos++;
                }

                cache_data[2] = read_bytes - remaining_bytes;
                cache_data[1] += read_bytes;
            }

            // modifying cache parameters
            if (read_bytes < remaining_bytes){
                cache_data[0] = 8;
                return read_bytes + readable_bytes;
            } else if(read_bytes - remaining_bytes >= CACHE_SIZE){
                cache_data[0] = 0;
                return sz;
            } else {
                cache_data[0] = CACHE_SIZE - (read_bytes - remaining_bytes);
                return sz;
            }
        }

        // if the remaining bytes do not overflow cache size, load the bytes directly into the cache
        cache_data[2] = read(f->fd, cache, 8);
        cache_data[0] = 0;
        cache_data[1]+=8;

        // supply the loaded data to the user
        if (cache_data[2] == -1){
            cache_data[2] = 0;
            return readable_bytes;
        }if (cache_data[2] < remaining_bytes){
            for (int i = 0; i < cache_data[2]; i++){
                buff[readable_bytes + i] = cache[cache_data[0]];
                cache_data[0]++;
            }
            return (cache_data[2] + readable_bytes);
        } else {
            for (int i = 0; i < remaining_bytes; i++){
                buff[readable_bytes + i] = cache[cache_data[0]];
                cache_data[0]++;
            }
            return sz;
        }

    } else {
        return -1;
    }

    return -1;

}


ssize_t io300_write(struct io300_file* const f, const char* buff,
                    size_t const sz) {
    check_invariants(f);

    // TODO: Implement!

    if (cache_data[2] == 0){  // check if there is data in the cache

        if (sz > CACHE_SIZE){
            size_t written_bytes = write(f->fd, buff, sz);
            cache_data[2] = read(f->fd, cache, CACHE_SIZE);
            cache_data[1] = sz;
            return written_bytes;
        } 

        cache_data[2] = read(f->fd, cache, CACHE_SIZE);
        for(int i = 0; i < (int)sz; i++){
            cache[i] = buff[i];
            cache_data[0]++;
        }

        return sz;

    } else if((long long) (cache_data[0] + sz) <= CACHE_SIZE){ // check if I still have enough space to write in the cache
        
        // write provided data if space in cache is enough
        for(size_t i = 0; i < sz; i++){
            cache[cache_data[0]] = buff[i];
            cache_data[0]++;
        }

        if(cache_data[0] > cache_data[2]){
            cache_data[2] = cache_data[0];
        }

        return sz;

    } else if (cache_data[2] == CACHE_SIZE){ // if space in cache is not enough

        char buffer[1000];
        for(int i = 0; i < cache_data[0]; i++){
            buffer[i] = cache[i];
        }
        for (int i = 0; i < (int)sz; i++){
            buffer[i + cache_data[0]] = buff[i];
        }

        write(f->fd, buffer, cache_data[0]+sz);
        cache_data[2] = read(f->fd, cache, CACHE_SIZE);
        cache_data[1] = (cache_data[1] + cache_data[0]) + sz;
        cache_data[0] = 0;

        return sz;
    } else {
        return -1;
    }

    return -1;
}

int fetch(struct io300_file* const f) {
    check_invariants(f);
    /*
    * This (optional) helper should contain the logic for fetching
    * data from the file into the cache.  Think about how you can use
    * this helper to factor out some of the common logic in your read,
    * write, and seek functions!
    *
    * Feel free to add arguments if needed, but if you do, be sure to
    * modify the function prototype (at the top of the file) to match!
    */

    // TODO: Implement this

    return 0;
}

int flush(struct io300_file* const f) {
    check_invariants(f);
    /*
     * This helper should flush data in the cache to the file, if any
     * changes have been made.Think about how you can use this helper
     * to factor out some of the common logic in your read, write, and
     * seek functions!
     *
     * Feel free to add arguments if needed, but if you do, be sure to
     * modify the function prototype (at the top of the file) to match!
     */

    // TODO: Implement this

    return 0;
}
