/* New-game actor and starting-inventory setup recovered from MAJIK.EXE. */

struct newgame_stats {
    char unused_00[0x14];
    unsigned long capacity;
};

struct newgame_node {
    struct newgame_node far *next;
    char unused_04[0x0c];
    unsigned int flags;
};

struct newgame_actor {
    char unused_00[0x14];
    struct newgame_stats far *stats;
    struct newgame_node far *nodes;
    char unused_1c[8];
    int turn;
    char unused_26[2];
    unsigned char level;
    char unused_29[4];
    unsigned char flags;
};

extern int far newgame_column;
extern int far newgame_line_height;
extern int far newgame_output;
extern struct newgame_actor far * far current_actor;
extern struct newgame_actor far * far player_actor;
extern unsigned long far newgame_elapsed;
extern char far newgame_message_buffer[];

extern void begin_newgame_screen(void);
extern void clear_newgame_screen(void);
extern void prepare_newgame_screen(void);
extern void position_newgame_cursor(int column, int row);
extern void write_newgame_text(int output, char far *text);
extern void copy_newgame_text(char far *destination, char far *source);
extern void display_newgame_message(char far *message);
extern int read_newgame_key(void);
extern void handle_newgame_escape(void);
extern int random_below(int upper);
extern struct newgame_actor far *create_newgame_actor(
    int first, int kind, int third, int fourth);
extern void initialize_newgame_actor(struct newgame_actor far *actor);
extern void far *create_newgame_item(int kind, int subtype, int third,
                                     int fourth, int fifth, int sixth);
extern void attach_newgame_item(struct newgame_actor far *actor,
                                void far *item);
extern void finish_newgame_setup(void);

int newgame_actor_kinds[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

int newgame_item_kinds[10] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

char newgame_first_line[1] = {0};
char newgame_second_line[1] = {0};
char newgame_third_line[1] = {0};
char newgame_prompt[1] = {0};

int setup_new_game(void)
{
    unsigned long capacity;
    struct newgame_actor far *actor;
    struct newgame_node far *node;
    register int index;
    register int key;

    begin_newgame_screen();
    clear_newgame_screen();
    prepare_newgame_screen();

    position_newgame_cursor(newgame_column, newgame_line_height);
    write_newgame_text(newgame_output, newgame_first_line);
    position_newgame_cursor(newgame_column, newgame_line_height * 3);
    write_newgame_text(newgame_output, newgame_second_line);
    position_newgame_cursor(newgame_column, newgame_line_height * 5);
    write_newgame_text(newgame_output, newgame_third_line);

    for (;;) {
        copy_newgame_text(newgame_message_buffer, newgame_prompt);
        display_newgame_message(newgame_message_buffer);
        key = read_newgame_key();
        switch (key) {
        case 0x1b:
            handle_newgame_escape();
            break;
        case 0x73:
            goto create_actor;
        }
    }

create_actor:
    actor = create_newgame_actor(
        0, newgame_actor_kinds[random_below(16) - 1], 0, 20);
    initialize_newgame_actor(actor);
    actor->flags |= 1;
    actor->turn = 10;

    capacity = 50L;
    for (index = 0; index < actor->level - 2; ++index) {
        if (capacity < 0x80000L)
            capacity += capacity;
        else
            capacity += 0x80000L;
    }
    actor->stats->capacity = capacity;

    attach_newgame_item(
        actor,
        create_newgame_item(2, -1, -1, 31 - random_below(8), -1, -1));

    for (index = 0; index < 4; ++index) {
        attach_newgame_item(
            actor,
            create_newgame_item(3, -1, -1, 31 - random_below(8), -1, -1));
    }

    for (index = 0; index < 5; ++index) {
        attach_newgame_item(
            actor,
            create_newgame_item(1, random_below(7) - 1, -1,
                                31 - random_below(8), -1, -1));
    }

    for (index = 0; index < 5; ++index) {
        attach_newgame_item(
            actor,
            create_newgame_item(
                1, newgame_item_kinds[random_below(10) - 1], -1,
                31 - random_below(8), -1, -1));
    }

    node = actor->nodes;
    while (node != 0) {
        node->flags |= 2;
        node = node->next;
    }

    current_actor = actor;
    player_actor = current_actor;
    newgame_elapsed = 0;
    finish_newgame_setup();
    return 0;
}
