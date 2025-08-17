#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <unistd.h>
#include <time.h>
#include "textures.h"
#include "extras.h"

// Refresh rate in hundreth of seconds
const int refreshrate = 10;
const int board_size = 15;

struct coord {
	int x;
	int y;
};

// This represents one segment of the snake - 
// pos - The distance from the head of the snake, head = 0
struct snake_segment {
	int pos;
	char dir; // The direction that the next segment is: wasd or o for head
};


/* This represents a tile on the board
 * type: 's' - snake segment
 *	 'b' - berry
 *       'o' - open space
 */
struct tile {
	char type;
	struct snake_segment* element;
};

struct board {
	struct tile** data; // 2D Array of all the game tiles
	int size; // Size of board
	int segment_num; // How long snake is
	int score; // Score
	struct coord b_coord; // Coords of the berry
	char dir; // What direction snake is moving, wasd
};

// If the coords are equal, returns 1
int coord_equal(struct coord c1, struct coord c2) {
	if (c1.x == c2.x && c1.y == c2.y) {
		return 1;
	}
	return 0;
}

struct board* make_empty_board(int size) {
	struct board* game = malloc(sizeof(struct board));
	struct tile** tiles = malloc(sizeof(struct tile*) * size);
	
	for (int i = 0; i < size; i++) {
		tiles[i] = malloc(sizeof(struct tile) * size);
		for (int j = 0; j < size; j++) {
			tiles[i][j].type = 'o';
			tiles[i][j].element = NULL;
		}
	}
	
	// Inits the head of the snake on the board
	struct snake_segment* s = malloc(sizeof(struct snake_segment));
	s->pos = 0;
	s->dir = 'o';
	tiles[0][0] = (struct tile){ .type = 's', .element = s };
	
	// Inits the berry on the board
	tiles[size - 1][size - 1] = (struct tile){ .type = 'b', .element = NULL };

	game->data = tiles;
	game->size = size;
	game->segment_num = 1;
	game->score = 0;
	game->b_coord = (struct coord){.x = size - 1, .y = size - 1};
	game->dir = 'd';

	return game;
}


// Board printing

// Updates a character on the 2d array with cells of size 2x4 with a coordinate
// and a top and bottom texture(each a string 4 chars long)
void update_char_board(char* char_board, struct coord update_coord, 
	const char* topc, const char* bottomc, int size) {
	
	// Converts coordinates for a 2d array into ones for a 1d array, 
	// assuming that the char_board is characters of size 2x4
		   // Size t_boarder + Size of 2x4 row* amount of rows + x offset
	int top_idx = (size * 4 + 4) + (8 * size + 6) * update_coord.y + update_coord.x * 4;
	int bottom_idx = top_idx + size * 4 + 3; // Top idx plus a row of single chars

	for (int i = 0; i < 4; i++) {
		char_board[top_idx + i] = topc[i];
	}
	for (int i = 0; i < 4; i++) {
		char_board[bottom_idx + i] = bottomc[i];
	}
}

// Stupid math to translate a 2d array with cells of size 1x1 to a 1d array with
// cells of size 2x4
void init_char_board(char* char_board, int size) {
	// Makes the top boarder
	char_board[0] = '+';
	for (int i = 1; i < size * 4 + 1; i++) {
		char_board[i] = '-';
	}
	char_board[size * 4 + 1] = '+';
	char_board[size * 4 + 2] = '\n';

	// Draws a full row per 2 iteration (a row of 2x4 'textures')
	for (int i = 0; i < size * 2; i++) {
		char_board[(i + 1) * (size * 4 + 3)] = '|'; // Boarder
		for (int j = 1; j < size * 4 + 1; j++) { // Empty space
			char_board[(i + 1) * (size * 4 + 3) + j] = ' ';
		}
		char_board[(i + 2) * (size * 4 + 3) - 2] = '|'; // Boarder
		char_board[(i + 2) * (size * 4 + 3) - 1] = '\n'; // Newline
	}

	// Makes the bottom boarder
	int last_row_idx = (3 + 4 * size) * (size * 2 + 1);
	char_board[last_row_idx] = '+';
	for (int i = 1; i < size * 4 + 1; i++) {
		char_board[last_row_idx + i] = '-';
	}
	char_board[(3 + 4 * size) * (size * 2 + 2) - 2] = '+';
	char_board[(3 + 4 * size) * (size * 2 + 2) - 1] = '\n';

}

void print_board (struct board* b) {
	// Inits the char board as a border (1 width all round) with empty 
	// cells of size 2x4 for each texture
	char char_board[10000];
	init_char_board(char_board, b->size);
		
	// Draws the berry on the char board
	update_char_board(char_board, b->b_coord, berry_T, berry_B, b->size);
	
	struct coord head = find_snake_segment(b, 0);

	// Draws the head depending on direction it's facing
	if (b->dir == 'w') {
		update_char_board(char_board, head, head_u_T, head_u_B, b->size);
	} else if (b->dir == 'a') {
		update_char_board(char_board, head, head_l_T, head_l_B, b->size);
	} else if (b->dir == 's') {
		update_char_board(char_board, head, head_d_T, head_d_B, b->size);
	} else if (b->dir == 'd') {
		update_char_board(char_board, head, head_r_T, head_r_B, b->size);
	} 
	

	for (int i = 1; i < b->segment_num - 1; i++) {
		struct coord bodyp = find_snake_segment(b, i); // Body seg to update
		struct coord bodyb = find_snake_segment(b, i + 1); // Body seg before
		
		char c_dir = b->data[bodyp.x][bodyp.y].element->dir; // Current dir
		char b_dir = b->data[bodyb.x][bodyb.y].element->dir; // Before dir
		
		// Snake going up and up or down and down
		if ((c_dir == 'w' && b_dir == 'w') ||
		    (c_dir == 's' && b_dir == 's')) {
			update_char_board(char_board, bodyp, body_v_T, body_v_B, b->size);
		} 
		// Snake going left and left or right and right
		else if ((c_dir == 'a' && b_dir == 'a') ||
			 (c_dir == 'd' && b_dir == 'd')){
			update_char_board(char_board, bodyp, body_h_T, body_h_B, b->size);
		}
		// Snake going from top to right or right to top
		else if ((c_dir == 'w' && b_dir == 'a') ||
			 (c_dir == 'd' && b_dir == 's')) { 
			update_char_board(char_board, bodyp, body_ur_T, body_ur_B, b->size);	
		} 
		// Snake going from top to left or left to top
		else if ((c_dir == 'w' && b_dir == 'd') ||
			 (c_dir == 'a' && b_dir == 's')) { 
			update_char_board(char_board, bodyp, body_ul_T, body_ul_B, b->size);	
		} 
		// Snake going from bottom to right or right to bottom
		else if ((c_dir == 's' && b_dir == 'a') ||
			 (c_dir == 'd' && b_dir == 'w')) { 
			update_char_board(char_board, bodyp, body_dr_T, body_dr_B, b->size);	
		} 
		// Snake going from bottom to left or left to bottom
		else if ((c_dir == 's' && b_dir == 'd') ||
			 (c_dir == 'a' && b_dir == 'w')) { 
			update_char_board(char_board, bodyp, body_dl_T, body_dl_B, b->size);	
		}
	}

	// Draws the tail if there is one
	if (b->segment_num >= 2) {
		struct coord tail = find_snake_segment(b, b->segment_num - 1);
	
		char t_dir = b->data[tail.x][tail.y].element->dir;	
		
		if (t_dir == 'w') {
			update_char_board(char_board, tail, tail_d_T, tail_d_B, b->size);
		} else if (t_dir == 'a') {
			update_char_board(char_board, tail, tail_r_T, tail_r_B, b->size);
		} else if (t_dir == 's') {
			update_char_board(char_board, tail, tail_u_T, tail_u_B, b->size);
		} else if (t_dir == 'd') {
			update_char_board(char_board, tail, tail_l_T, tail_l_B, b->size);
		} 
	}
	
	printf("%s", char_board);	
}


// Game doing

char get_input() {
	char c = 127;
	if (_kbhit()) {
		c = _getch();  // Reads keypress immediately, doesn't echo				    
	}
	return c;
}

int is_wasd(char c) {
	if (c == 'w' || c == 'a' || c == 's' || c == 'd') {
		return 1;
	}
	return 0;
}

// Finds the coords of a snake segment based off of distance from head, 
// For head, seg_num == 0
// For tail, seg_num == game->segment_num - 1
struct coord find_snake_segment(struct board* game, int seg_num) {
	if (seg_num > game->segment_num) {
		printf("INVALID USE OF FIND SNAKE SEGMENT FUNC");
		exit(EXIT_FAILURE);
	}

	struct tile** tiles = game->data;
	
	for (int i = 0; i < game->size; i++) {
		for (int j = 0; j < game->size; j++) {
			// If not a snake segment continue
			if (tiles[i][j].type != 's') {
				continue;
			}
			if (tiles[i][j].element->pos == seg_num) {
				return (struct coord){.x = i, .y = j};
			}
		}
	}
	// Should never print since bounding is checked at start
	printf("UNABLE TO FIND SNAKE ANYWHERE IN THE BOARD");
	exit(EXIT_FAILURE);
}

int is_opposite_move(struct board* game, char c) {
	if ( (c == 'w' && game->dir == 's') ||
	     (c == 'a' && game->dir == 'd') ||
	     (c == 's' && game->dir == 'w') ||
	     (c == 'd' && game->dir == 'a')) {
		return 1;
	}
	return 0;
}

void increment_all_snake_segment(struct board* game) {
	for (int i = 0; i < game->size; i++) {
		for (int j = 0; j < game->size; j++) {
			// If a tile is a snake, increment it's pos
			if (game->data[i][j].type == 's') {
				game->data[i][j].element->pos++;
			}
		}
	}
	return;
}

struct coord rand_non_snake_coord(struct board* game) {
	int tempx = rand() % (game->size - 1);
	int tempy = rand() % (game->size - 1); 

	while (game->data[tempx][tempy].type == 's') {
		tempx = rand() % (game->size - 1);
		tempy = rand() % (game->size - 1); 
	}
	return (struct coord){.x = tempx, .y = tempy}; 
}

void berry_action(struct board* game) {
	struct coord new_b_coord = rand_non_snake_coord(game);

	game->b_coord = new_b_coord;
	game->data[new_b_coord.x][new_b_coord.y] = (struct tile){.type = 'b', .element = NULL};
	game->score++;

	return;
}

// Returns 1 if snake ran into itself, 0 otherwise
int move_snake(struct board* game, char move) {
	// If move is not wasd
	if (is_wasd(move) != 1 || is_opposite_move(game, move) == 1) {
		move = game->dir;
	} 
	game->dir = move;
	// Finds head coord of snake
	struct coord head = find_snake_segment(game, 0);
	increment_all_snake_segment(game);

	// Updates where the new head segment should be placed
	if (move == 'w') {
		if (head.y == 0) {
			head.y = game->size - 1;
		} else {
			head.y--;
		}

	} else if (move == 'a') {
		if (head.x == 0) {
			head.x = game->size - 1;
		} else {
			head.x--;
		}

	} else if (move == 's') {
		if (head.y == game->size - 1) {
			head.y = 0;
		} else {
			head.y++;
		}

	} else if (move == 'd') {
		if (head.x == game->size - 1) {
			head.x = 0;
		} else {
			head.x++;	
		}
	} 
	
	// Checks if where snake head is going is the berry
	if (coord_equal(head, game->b_coord) != 1) {

		// Finds and erases the tail
		struct coord tail = find_snake_segment(game, game->segment_num);
		free(game->data[tail.x][tail.y].element);
		game->data[tail.x][tail.y] = (struct tile){.type = 'o', .element = NULL};

		// If where head is going is another snake seg, game over
		if (game->data[head.x][head.y].type == 's') {
			return 1;
		}
		
		// Makes new head and adds it to the board
		struct snake_segment* new_head = malloc(sizeof(struct snake_segment));
		new_head->pos = 0;
		new_head->dir = 'o';
		game->data[head.x][head.y] = (struct tile){.type = 's', .element = new_head};
		
	} else {

		// Makes new head and adds it to the board
		struct snake_segment* new_head = malloc(sizeof(struct snake_segment));
		new_head->pos = 0;
		new_head->dir = 'o';
		game->data[head.x][head.y] = (struct tile){.type = 's', .element = new_head};
		game->segment_num++;

		// Spawns a new berry and adds to score
		berry_action(game);
	}
	
	// Updates the dir of the previous segment if there is one
	if (game->segment_num >= 2) {
		struct coord bhead = find_snake_segment(game, 1);
		game->data[bhead.x][bhead.y].element->dir = move;
	} 
	return 0;
}

int main() {
	srand(time(NULL));
	struct board* game = make_empty_board(board_size);
	int c;
	clock_t t;
	double time_taken;
	
	printf("\x1B[2J\x1B[H");

	while (1) {
		t = clock();

		c = get_input();
		int game_over = move_snake(game, c);
		
		if (game_over) {
			printf("\nYou ran into yourself\nGAME OVER");
			return 0;
		}
		
		printf("\x1B[2J\x1B[H");					
		print_board(game);
		printf("Score: %i", game->score);

		t = clock() - t;
		time_taken = ((double)t)/CLOCKS_PER_SEC; // Time it took in seconds
		time_taken = time_taken * 1000000; // Time it took in Millionths of a second
		
		usleep(10000 * refreshrate - time_taken); // Sleeps for a consistant amount of time = refreshrate
	}

	return 0;
}
