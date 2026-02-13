#include "game.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <stddef.h>
#include <assert.h>

#include "linked_list.h"
#include "mbstrings.h"
#include "common.h"

/** Updates the game by a single step, and modifies the game information
 * accordingly. Arguments:
 *  - cells: a pointer to the first integer in an array of integers representing
 *    each board cell.
 *  - width: width of the board.
 *  - height: height of the board.
 *  - snake_p: pointer to your snake struct (not used until part 3!)
 *  - input: the next input.
 *  - growing: 0 if the snake does not grow on eating, 1 if it does.
 */
void update(int* cells, size_t width, size_t height, snake_t* snake_p,
            enum input_key input, int growing) {
    // `update` should update the board, your snake's data, and global
    // variables representing game information to reflect new state. If in the
    // updated position, the snake runs into a wall or itself, it will not move
    // and global variable g_game_over will be 1. Otherwise, it will be moved
    // to the new position. If the snake eats food, the game score (`g_score`)
    // increases by 1. This function assumes that the board is surrounded by
    // walls, so it does not handle the case where a snake runs off the board.

    // TODO: implement:

    if (g_game_over) return;


   // Get current head
   segment_data_t* head =
       (segment_data_t*) snake_p->snake_head->data;

   // Determine direction
   enum input_key direction = head->direction;


   // Care for incorrect directions
   if( growing && (((input == INPUT_UP) && (direction == INPUT_DOWN)) ||
	((input == INPUT_DOWN) && (direction == INPUT_UP)) ||
	((input == INPUT_RIGHT) && (direction == INPUT_LEFT)) ||
	((input == INPUT_LEFT) && (direction == INPUT_RIGHT))) ){
	    input = INPUT_NONE;
   }


   if (input != INPUT_NONE) {
       direction = input;
   }   


   // Compute new head position (DO NOT modify old head yet)
   size_t new_row = head->row;
   size_t new_col = head->column;


   if (direction == INPUT_RIGHT) new_col++;
   else if (direction == INPUT_LEFT) new_col--;
   else if (direction == INPUT_UP) new_row--;
   else if (direction == INPUT_DOWN) new_row++;


   int target_cell = cells[width * new_row + new_col];

   // check collision with wall
   if ((target_cell & FLAG_WALL)){
        g_game_over = 1;
        return;
   }

   // Handle food
   if (target_cell & FLAG_FOOD) {

        // Allocate new head segment
        segment_data_t* new_head = malloc(sizeof(segment_data_t));
        new_head->row = new_row;
        new_head->column = new_col;
        new_head->direction = direction; 

        // Insert new head into linked list
        ll_insert_first(&snake_p->snake_head, new_head);

        // Set new head cell
        cells[width * new_row + new_col] |= FLAG_SNAKE;

        g_score++;
        cells[width * new_row + new_col] ^= FLAG_FOOD;
        if (growing == 0){
            segment_data_t* tail = (segment_data_t*) ll_remove_last(&snake_p->snake_head);
            // Clear old tail cell
            cells[width * tail->row + tail->column] &= ~FLAG_SNAKE;
            free(tail);
        }

        place_food(cells, width, height);
        return;
   }

    segment_data_t* tail = (segment_data_t*) ll_remove_last(&snake_p->snake_head);

    int is_snake = target_cell & FLAG_SNAKE;
    int is_tail = (new_row == tail->row && new_col == tail->column);

    if (is_snake && !(is_tail)) {
        free(tail);
        g_game_over = 1;
        return;
    }

    // Clear old tail cell
    cells[width * tail->row + tail->column] &= ~FLAG_SNAKE;
    free(tail);


   // Allocate new head segment
   segment_data_t* new_head = malloc(sizeof(segment_data_t));
   new_head->row = new_row;
   new_head->column = new_col;
   new_head->direction = direction;    


    // Insert new head into linked list
    ll_insert_first(&snake_p->snake_head, new_head);

    // Set new head cell
    cells[width * new_row + new_col] |= FLAG_SNAKE;
                
}

/** Sets a random space on the given board to food.
 * Arguments:
 *  - cells: a pointer to the first integer in an array of integers representing
 *    each board cell.
 *  - width: the width of the board
 *  - height: the height of the board
 */
void place_food(int* cells, size_t width, size_t height) {
    /* DO NOT MODIFY THIS FUNCTION */
    size_t max = width * height;
    size_t attempts = 0;

    while(attempts < max) {
        unsigned int food_index = generate_index(width * height);
        // check that the cell is empty or only contains grass
        if ((*(cells + food_index) == PLAIN_CELL) ||
            (*(cells + food_index) == FLAG_GRASS)) {
            *(cells + food_index) |= FLAG_FOOD;
            return;
        }
        attempts++;
    }

    assert(0 && "ERROR:  No empty or grass-only cells to place food on board.  Are you sure the board has been initialized correctly?");
    /* DO NOT MODIFY THIS FUNCTION */
}

/** Prompts the user for their name and saves it in the given buffer.
 * Arguments:
 *  - `write_into`: a pointer to the buffer to be written into.
 */
void read_name(char* write_into) {
    // TODO: implement! (remove the call to strcpy once you begin your
    // implementation)
    //strcpy(write_into, "placeholder");

    printf("Player Name ->\t");
    fflush(stdout);
    size_t len = read(0, write_into, 1000);

    while((len > 0) && (write_into[len - 1] == '\n')){
        write_into[len - 1] = '\0';
        if (len > 1){
            return;
        }
        printf("Name Invalid: must be longer than 0 characters.\n");

        printf("Player Name ->\t");
        fflush(stdout);
        len = read(0, write_into, 1000);
        write_into[len] = '\0';
    }

    return;
}

/** Cleans up on game over — should free any allocated memory so that the
 * LeakSanitizer doesn't complain.
 * Arguments:
 *  - cells: a pointer to the first integer in an array of integers representing
 *    each board cell.
 *  - snake_p: a pointer to your snake struct. (not needed until part 3)
 */
void teardown(int* cells, snake_t* snake_p) {  
    // TODO: Free the board

    //for (int i = 0; i < 20 * 10; i++) {
      //  cells[i] = PLAIN_CELL;
   // }

    // TODO: implement! (part 3A)


     // Free snake segments
    while (snake_p->snake_head) {
        segment_data_t* seg =
            (segment_data_t*) ll_remove_first(&snake_p->snake_head);
        free(seg);
    }

    free(snake_p->snake_head);
}
