/* Random charm escape recovered from MAJIK.EXE. */

struct shared_position_record {
    char unused_0000[0x143];
    void far *current_position;
};

extern struct shared_position_record shared_position;
extern int random_below(int upper);
extern void display_message(char far *message);
extern void clear_charm_source(void far *position, int enabled);
extern void move_position(void far *position, int direction);
extern void update_position(void far *position);

static char charmed_text[] = "you are still charmed";

int possibly_escape_charm(void far *position)
{
    int direction;

    if (random_below(20) < 2) {
        if (shared_position.current_position == position) {
            display_message(charmed_text);
            clear_charm_source(position, 1);
        }
        while ((direction = random_below(9)) == 5)
            ;
        move_position(position, direction);
        update_position(position);
        return 1;
    }
    return 0;
}
