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

    // data for the cache, first is position of the RW_head, second is 
    // start_position of the cache in the file, third is number of valid bytes in the cache
    int cache_data[3];  

    int dirty;

    /* Used for debugging, keep track of which io300_file is which */
    char* description;
    /* To tell if we are getting the performance we are expecting */
    struct io300_statistics {
        int read_calls;
        int write_calls;
        int seeks;
    } stats;
};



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

    ret->cache_data[0] = 0;  // RW head position inside cache
    ret->cache_data[1] = 0;  // cache start position in the file
    ret->cache_data[2] = 0;  // number of valid bytes currently in cache

    ret->dirty = 0;

    check_invariants(ret);
    dbg(ret, "Just finished initializing file from path: %s\n", path);
    return ret;
}


int io300_seek(struct io300_file* const f, off_t const pos) {
    check_invariants(f);
    f->stats.seeks++;

    if (pos < 0) {
        return  (off_t)-1;
    }

    /* Case 1: cache currently empty */
    if (f->cache_data[2] == 0) {

        if ((long long)pos < CACHE_SIZE) {
            f->cache_data[1] = 0;

            if (lseek(f->fd, 0, SEEK_SET) == -1) {
                return  (off_t)-1;
            }

            f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);

            if (f->cache_data[2] < 0){
                return  (off_t)-1;
            }

            if (f->cache_data[2] == 0) {
                for(int i = 0; i <= (int)pos; i++){
                    f->cache[i] = '\0';
                }
                f->cache_data[0] = (int)pos;
                f->cache_data[2] = (int)pos + 1;
                return pos;
            }

            f->cache_data[0] = pos;
        } else {

            if (lseek(f->fd, pos, SEEK_SET) == -1) {
                return  (off_t)-1;
            }

            f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);

            if (f->cache_data[2] < 0) {
                return (off_t)-1;
            }

            f->cache_data[1] = pos;
            f->cache_data[0] = 0;
        }

        return pos;
    }

    /* Case 2: position already inside cache window */
    else if (pos >= f->cache_data[1] &&
             pos < f->cache_data[1] + f->cache_data[2]) {

        f->cache_data[0] = pos - f->cache_data[1];
        return pos;
    }

    /* Case 3: outside cache window → load new window */
    else {

        if (f->dirty) {
            lseek(f->fd, f->cache_data[1], SEEK_SET);
            write(f->fd, f->cache, f->cache_data[2]);
            f->dirty = 0;
        }

        if (lseek(f->fd, pos, SEEK_SET) == -1) {
            return (off_t)-1;
        }    

        f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);
        if (f->cache_data[2] < 0) {
            return (off_t)-1;
        }

        f->cache_data[1] = pos;
        f->cache_data[0] = 0;

        return pos;
    }
}



int io300_close(struct io300_file* const f) {
    check_invariants(f);

#if (DEBUG_STATISTICS == 1)
    printf("stats: {desc: %s, read_calls: %d, write_calls: %d, seeks: %d}\n",
           f->description, f->stats.read_calls, f->stats.write_calls,
           f->stats.seeks);
#endif

    if(f->dirty){
        lseek(f->fd, f->cache_data[1], SEEK_SET);
        write(f->fd, f->cache, f->cache_data[2]);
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
    f->stats.read_calls++;

    unsigned char c;

    /* Case 1: cache empty → load first window */
    if (f->cache_data[2] == 0) {

        // if (lseek(f->fd, f->cache_data[1], SEEK_SET) == -1) {
        //     return -1;
        // }

        // check if previously sought beyond EOF
        if(f->cache_data[1] > 0){
            return -1; // means we sought beyond EOF and now try to read there
        }

        f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);
        if (f->cache_data[2] <= 0) { // for an error or when the file is just empty
            return -1;
        }

        f->cache_data[0] = 0;
    }

    /* Case 2: head reached end of valid cache → load next window */
    if (f->cache_data[0] >= f->cache_data[2]) {

        if(f->cache_data[2] < CACHE_SIZE){ // Case where we already hit the end of the file with our cache. Note that this will be flawed when we increased file size with a write/writec pass it
            return -1;
        }

        if (f->dirty) {
            lseek(f->fd, f->cache_data[1], SEEK_SET);
            write(f->fd, f->cache, f->cache_data[2]);
            f->dirty = 0;
        }
        
        f->cache_data[1] += CACHE_SIZE;

        if (lseek(f->fd, f->cache_data[1], SEEK_SET) == -1) {
            return -1;
        }


        f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);

        if (f->cache_data[2] <= 0) { // error or EOF
            return -1;
        }

        f->cache_data[0] = 0;
    }

    /* Read character from cache */
    c = f->cache[f->cache_data[0]];
    f->cache_data[0]++;

    return c;
}



int io300_writec(struct io300_file* f, int ch) {
    check_invariants(f);
    f->stats.write_calls++;

    unsigned char const c = (unsigned char)ch;

    /* Case 1: Cache empty — load window first */
    if (f->cache_data[2] == 0) {

        // if (lseek(f->fd, 0, SEEK_SET) == -1) {
        //     return -1;
        // }

        if(f->cache_data[1] > 0){ // already did a seek beyond EOF
            f->cache_data[0]=0;
            f->cache[f->cache_data[0]] = c;
            f->cache_data[2]++;
            f->cache_data[0]++;
            return c;
        }

        f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);
        if (f->cache_data[2] < 0) {
            return -1;
        }

        f->cache_data[0] = 0;
        f->cache_data[1] = 0;
    }

    /* Case 2: If cache full and head at end → flush + reload */
    if (f->cache_data[0] == CACHE_SIZE) {

        if (f->dirty){
            if (lseek(f->fd, f->cache_data[1], SEEK_SET) == -1) {
                return -1;
            }

            if (write(f->fd, f->cache, f->cache_data[2]) < 0) {
                return -1;
            }
            f->dirty = 0;
        }
        


        // if (lseek(f->fd,
        //           f->cache_data[1] + f->cache_data[2],
        //           SEEK_SET) == -1) {
        //     return -1;
        // }

        f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);
        if (f->cache_data[2] < 0) {
            return -1;
        }

        f->cache_data[1] += CACHE_SIZE;
        f->cache_data[0] = 0;
    }

    /* Write character into cache */
    f->cache[f->cache_data[0]] = c;
    f->cache_data[0]++;
    f->dirty = 1;

    /* Extend valid bytes if writing past previous end */
    if (f->cache_data[0] > f->cache_data[2]) {
        f->cache_data[2] = f->cache_data[0];
    }

    return c;
}



ssize_t io300_read(struct io300_file* const f,
                   char* const buff,
                   size_t const sz) {
    check_invariants(f);
    f->stats.read_calls++;

    if (sz == 0) {
        return 0;
    }

    size_t total_read = 0;

    while (total_read < sz) {

        /* If cache empty or exhausted → reload */
        if (f->cache_data[2] == 0) {

            // check if previously sought beyond EOF
            if(f->cache_data[1] > 0){
                break; // means we sought beyond EOF and now try to read there
            }

            // if (lseek(f->fd, f->cache_data[1], SEEK_SET) == -1) {
            //     return -1;
            // }


            f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);

            if (f->cache_data[2] <= 0) {
                break;  // EOF or error
            }

            f->cache_data[0] = 0;
        } else if (f->cache_data[0] >= f->cache_data[2]){

            if(f->cache_data[2] < CACHE_SIZE){ // Case where we already hit the end of the file with our cache. Note that this will be flawed when we increased file size with a write/writec pass it
                break;
            }

            /* Check that the cache is not dirty*/
            if (f->dirty) {
                lseek(f->fd, f->cache_data[1], SEEK_SET);
                write(f->fd, f->cache, f->cache_data[2]);
                f->dirty = 0;
            }

            /* Advance window */
            f->cache_data[1] += f->cache_data[2];

            // if (lseek(f->fd, f->cache_data[1], SEEK_SET) == -1) {
            //     return -1;
            // }


            f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);

            if (f->cache_data[2] <= 0) {
                break;  // EOF or error
            }

            f->cache_data[0] = 0;
        }

        /* Compute how many bytes we can read from cache */
        size_t available = f->cache_data[2] - f->cache_data[0];

        size_t remaining = sz - total_read;

        size_t to_copy =
            (available < remaining) ?
            available : remaining;

        /* Copy from cache */
        for (size_t i = 0; i < to_copy; i++) {
            buff[total_read + i] = f->cache[f->cache_data[0] + i];
        }

        f->cache_data[0] += to_copy;
        total_read += to_copy;
    }

    return total_read;
}


// ssize_t io300_write(struct io300_file* const f, const char* buff,
//                     size_t const sz) {
//     check_invariants(f);

//     if (f->cache_data[2] == 0){

//         if (sz > CACHE_SIZE){
//             size_t written_bytes = write(f->fd, buff, sz);
//             f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);
//             f->cache_data[1] = sz;
//             return written_bytes;
//         }

//         f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);

//         for(int i = 0; i < (int)sz; i++){
//             f->cache[i] = buff[i];
//             f->cache_data[0]++;
//         }

//         return sz;

//     } else if((long long)(f->cache_data[0] + sz) <= CACHE_SIZE){

//         for(size_t i = 0; i < sz; i++){
//             f->cache[f->cache_data[0]] = buff[i];
//             f->cache_data[0]++;
//         }

//         if(f->cache_data[0] > f->cache_data[2]){
//             f->cache_data[2] = f->cache_data[0];
//         }

//         return sz;

//     } else if (f->cache_data[2] == CACHE_SIZE){

//         char buffer[1000];

//         for(int i = 0; i < f->cache_data[0]; i++){
//             buffer[i] = f->cache[i];
//         }

//         for (int i = 0; i < (int)sz; i++){
//             buffer[i + f->cache_data[0]] = buff[i];
//         }

//         write(f->fd, buffer, f->cache_data[0] + sz);

//         f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);
//         f->cache_data[1] = (f->cache_data[1] + f->cache_data[0]) + sz;
//         f->cache_data[0] = 0;

//         return sz;

//     } else {
//         return -1;
//     }

//     return -1;
// }

ssize_t io300_write(struct io300_file* const f,
                    const char* buff,
                    size_t const sz) {
    check_invariants(f);
    f->stats.write_calls++;

    if (sz == 0) {
        return 0;
    }

    size_t total_written = 0;

    while (total_written < sz) {

        /* If cache empty, position correctly */
        if (f->cache_data[2] == 0) {

            // if (lseek(f->fd, f->cache_data[1], SEEK_SET) == -1) {
            //     return -1;
            // }

            if (f->cache_data[1] > 0){ // already sought at or beyond EOF
                f->cache_data[0] = 0;
                f->cache_data[2] = 0;
                goto WRITE;
            }

            f->cache_data[2] =
                read(f->fd, f->cache, CACHE_SIZE);

            if (f->cache_data[2] < 0) {
                return -1;
            }

            f->cache_data[0] = 0;
            f->cache_data[1] = 0;
        }

        /* If cache full → flush and advance window */
        if (f->cache_data[0] == CACHE_SIZE) {

            if (f->dirty){
                lseek(f->fd, f->cache_data[1], SEEK_SET);
                write(f->fd, f->cache, f->cache_data[2]);
                f->dirty = 0;
            }

            f->cache_data[1] += f->cache_data[2];

            // if (lseek(f->fd, f->cache_data[1], SEEK_SET) == -1) {
            //     return -1;
            // }

            f->cache_data[2] = read(f->fd, f->cache, CACHE_SIZE);

            if (f->cache_data[2] < 0) {
                return -1;
            }

            f->cache_data[0] = 0;
        }

        WRITE:

        /* Compute space left in cache */
        size_t space = CACHE_SIZE - f->cache_data[0];

        size_t remaining = sz - total_written;

        size_t to_copy =
            (space < remaining) ?
            space : remaining;

        /* Copy into cache */
        for (size_t i = 0; i < to_copy; i++) {
            f->cache[f->cache_data[0] + i] =
                buff[total_written + i];
        }

        f->cache_data[0] += to_copy;
        f->dirty = 1;

        /* Extend valid bytes if needed */
        if (f->cache_data[0] > f->cache_data[2]) {
            f->cache_data[2] = f->cache_data[0];
        }

        total_written += to_copy;
    }

    return total_written;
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
