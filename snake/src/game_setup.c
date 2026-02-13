#include "game_setup.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

#include "game.h"
#include "common.h"

// Some handy dandy macros for decompression
#define E_CAP_HEX 0x45
#define E_LOW_HEX 0x65
#define G_CAP_HEX 0x47
#define G_LOW_HEX 0x67
#define S_CAP_HEX 0x53
#define S_LOW_HEX 0x73
#define W_CAP_HEX 0x57
#define W_LOW_HEX 0x77
#define DIGIT_START 0x30
#define DIGIT_END 0x39

/** Initializes the board with walls around the edge of the board, and a ring
 * of grass just inside the wall.
 *
 * Modifies values pointed to by cells_p, width_p, and height_p and initializes
 * cells array to reflect this default board.
 *
 * Returns INIT_SUCCESS to indicate that it was successful.
 *
 * Arguments:
 *  - cells_p: a pointer to a memory location where a pointer to the first
 *             element in a newly initialized array of cells should be stored.
 *  - width_p: a pointer to a memory location where the newly initialized
 *             width should be stored.
 *  - height_p: a pointer to a memory location where the newly initialized
 *              height should be stored.
 */
enum board_init_status initialize_default_board(int** cells_p, size_t* width_p,
                                                size_t* height_p) {
    *width_p = 20;
    *height_p = 10;
    int* cells = malloc(20 * 10 * sizeof(int));
    *cells_p = cells;
    for (int i = 0; i < 20 * 10; i++) {
        cells[i] = PLAIN_CELL;
    }

    // Set edge cells!
    // Top and bottom edges:
    for (int i = 0; i < 20; ++i) {
        cells[i] = FLAG_WALL;
        cells[i + (20 * (10 - 1))] = FLAG_WALL;
    }
    // Left and right edges:
    for (int i = 0; i < 10; ++i) {
        cells[i * 20] = FLAG_WALL;
        cells[i * 20 + 20 - 1] = FLAG_WALL;
    }

    // Set grass cells!
    // Top and bottom edges:
    for (int i = 1; i < 19; ++i) {
        cells[i + 20] = FLAG_GRASS;
        cells[i + (20 * (9 - 1))] = FLAG_GRASS;
    }
    // Left and right edges:
    for (int i = 1; i < 9; ++i) {
        cells[i * 20 + 1] = FLAG_GRASS;
        cells[i * 20 + 19 - 1] = FLAG_GRASS;
    }

    // Add snake
    cells[20 * 2 + 2] = FLAG_SNAKE;

    return INIT_SUCCESS;
}

/** Initialize variables relevant to the game board.
 * Arguments:
 *  - cells_p: a pointer to a memory location where a pointer to the first
 *             element in a newly initialized array of cells should be stored.
 *  - width_p: a pointer to a memory location where the newly initialized
 *             width should be stored.
 *  - height_p: a pointer to a memory location where the newly initialized
 *              height should be stored.
 *  - snake_p: a pointer to your snake struct (not used until part 3!)
 *  - board_rep: a string representing the initial board. May be NULL for
 * default board.
 */
enum board_init_status initialize_game(int** cells_p, size_t* width_p,
                                       size_t* height_p, snake_t* snake_p,
                                       char* board_rep) {
    // TODO: implement!
    if (board_rep != NULL){
        return decompress_board_str(cells_p, width_p, height_p, snake_p, board_rep);
    }

    segment_data_t* seg = malloc(sizeof(segment_data_t));
    if (!seg) return INIT_UNIMPLEMENTED;

    seg->row = 2;
    seg->column = 2;
    seg->direction = INPUT_RIGHT;

    snake_p->snake_head = NULL;
    ll_insert_first(&snake_p->snake_head, seg);

    enum board_init_status board_initialization = initialize_default_board(cells_p, width_p, height_p);

    place_food(*cells_p, *width_p, *height_p);

    return board_initialization;
}

/** Takes in a string `compressed` and initializes values pointed to by
 * cells_p, width_p, and height_p accordingly. Arguments:
 *      - cells_p: a pointer to the pointer representing the cells array
 *                 that we would like to initialize.
 *      - width_p: a pointer to the width variable we'd like to initialize.
 *      - height_p: a pointer to the height variable we'd like to initialize.
 *      - snake_p: a pointer to your snake struct (not used until part 3!)
 *      - compressed: a string that contains the representation of the board.
 * Note: We assume that the string will be of the following form:
 * B24x80|E5W2E73|E5W2S1E72... To read it, we scan the string row-by-row
 * (delineated by the `|` character), and read out a letter (E, S or W) a number
 * of times dictated by the number that follows the letter.
 */

enum board_init_status decompress_board_str(int** cells_p, size_t* width_p,
                                            size_t* height_p, snake_t* snake_p,
                                            char* compressed) {
    // TODO: implement!

    size_t i = 0;

    /* ---- Parse dimensions ---- */
    if (compressed[i] != 'B') {
        return INIT_ERR_BAD_CHAR;
    }
    i++;

    size_t height = 0;
    while (compressed[i] >= '0' && compressed[i] <= '9') {
        height = height * 10 + (compressed[i] - '0');
        i++;
    }

    if (compressed[i] != 'x') {
        return INIT_ERR_BAD_CHAR;
    }
    i++;

    size_t width = 0;
    while (compressed[i] >= '0' && compressed[i] <= '9') {
        width = width * 10 + (compressed[i] - '0');
        i++;
    }

    if (compressed[i] != '|') {
        return INIT_ERR_BAD_CHAR;
    }
    i++;

    *width_p = width;
    *height_p = height;


    *cells_p = malloc(width * height * sizeof(int));
    if (*cells_p == NULL) {
        return INIT_ERR_INCORRECT_DIMENSIONS; 
    }

    size_t row = 0;
    size_t col = 0;
    int snake_count = 0;

    // Decode the board string 
    while (compressed[i] != '\0') {

        if (compressed[i] == '|') {
            if (col != width) {
                return INIT_ERR_INCORRECT_DIMENSIONS;
            }
            row++;
            col = 0;
            i++;
            continue;
        }

        char type_char = compressed[i];
        i++;

        int cell_val;
        if (type_char == 'W') {
            cell_val = FLAG_WALL;
        } else if (type_char == 'E') {
            cell_val = PLAIN_CELL;
        } else if (type_char == 'G') {
            cell_val = FLAG_GRASS;
        } else if (type_char == 'S') {
            cell_val = FLAG_SNAKE;
        } else {
            return INIT_ERR_BAD_CHAR;
        }

        size_t count = 0;
        while (compressed[i] >= '0' && compressed[i] <= '9') {
            count = count * 10 + (compressed[i] - '0');
            i++;
        }

        for (size_t k = 0; k < count; k++) {
            if (row >= height || col >= width) {
                return INIT_ERR_INCORRECT_DIMENSIONS;
            }

            (*cells_p)[row * width + col] = cell_val;

            if (cell_val == FLAG_SNAKE) { // edge cases with walls in different places around the spawning point to be defined later
                snake_count++;
                segment_data_t* seg = malloc(sizeof(segment_data_t));
                if (!seg){
                    free(seg);
                    return INIT_UNIMPLEMENTED;
                }

                seg->row = row;
                seg->column = col;
                seg->direction = INPUT_RIGHT; 

                if (compressed[i+1] != 'W'){
                    seg->direction = INPUT_RIGHT;
                } else {
                    seg->direction = INPUT_UP;
                }

                snake_p->snake_head = NULL;
                ll_insert_first(&snake_p->snake_head, seg);
            }

            
            col++;
        }
    }

    if (row != height - 1 || col != width) {
        return INIT_ERR_INCORRECT_DIMENSIONS;
    }

    if (snake_count != 1) {
        return INIT_ERR_WRONG_SNAKE_NUM;
    }

    place_food(*cells_p, *width_p, *height_p);
    return INIT_SUCCESS;
}
