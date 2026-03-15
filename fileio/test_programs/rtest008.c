/*
 * rtest001.c - basic readc 1
 */
#include <stdio.h>
#include <stdlib.h>

#include "../io300.h"
#include "unit_tests.h"

int main() {
    test_init();

    // *** For this and all unit tests, assume CACHE_SIZE == 8 ***
    assert(CACHE_SIZE == 8);

    // Create and open a test file containing the string "hello world"
    struct io300_file* f = create_file_from_string(TEST_FILE, "Today is a good day(kidding)");

    // Do some readc operations
    char buff[10];
    
    int seek = io300_seek(f, 50);
    char c = io300_readc(f);

    ssize_t bytes = io300_read(f, buff, 10);

    io300_write(f, "DO", 2);

    io300_seek(f, 48);

    ssize_t new_bytes = io300_read(f, buff, 4);

    // Make sure the results from readc are what we expect
    assert(seek == 50);
    assert(c == -1);
    assert(bytes == 0);
    assert(new_bytes == 4);
    assert(strncmp(buff, "\0\0DO", 4) == 0);

    // Close the file
    io300_close(f);

    return 0;
}
