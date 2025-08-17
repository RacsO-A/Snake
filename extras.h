struct coord;
struct snake_segment;
struct tile;
struct board;



int coord_equal(struct coord c1, struct coord c2);
struct board* make_empty_board(int size);
void print_char_color(char c, char* color);
void update_char_board(char* char_board, struct coord update_coord, 
	const char* topc, const char* bottomc, int size);
void print_board (struct board* b);
char get_input();
int is_wasd(char c);
struct coord find_snake_segment(struct board* game, int seg_num);
int is_opposite_move(struct board* game, char c);
void increment_all_snake_segment(struct board* game);
struct coord rand_non_snake_coord(struct board* game);
void berry_action(struct board* game);
int move_snake(struct board* game, char move);
