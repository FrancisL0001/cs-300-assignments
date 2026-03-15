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
    struct io300_file* f = create_file_from_string(TEST_FILE, "hello world");

    // Do some readc operations
    char buff[10];
    
    io300_seek(f, 10);

    ssize_t bytes = io300_read(f, buff, 10);

    io300_write(f, "DO", 2);

    io300_seek(f, 10);

    ssize_t new_bytes = io300_read(f, buff, 10);

    // Make sure the results from readc are what we expect
    assert(bytes == 1);
    assert(new_bytes == 3);

    // Close the file
    io300_close(f);

    return 0;
}
