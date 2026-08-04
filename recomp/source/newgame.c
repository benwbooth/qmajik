#include "gstate.h"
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

extern unsigned char display_mode;
extern unsigned char m34_source_slots;
extern char far shared_message_buffer[];
#define newgame_column (*(int far *)(&display_mode + 34U))
#define newgame_line_height (*(int far *)(&display_mode + 56U))
#define newgame_output (*(int far *)(&display_mode + 44U))
#define current_actor \
    (*(struct newgame_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define player_actor \
    (*(struct newgame_actor far * far *)(&m34_source_slots + 0U))
#define newgame_elapsed \
    (*(unsigned long far *)(&m34_source_slots + 4U))
#define newgame_message_buffer shared_message_buffer

extern int initialize_alternate_text_layout(void);
extern void cleardevice(void);
extern void draw_layered_viewport_border(void);
extern void moveto(int column, int row);
extern void draw_game_text(int output, char far *text);
extern void strcpy(char far *destination, char far *source);
extern int write_message_line(char far *message);
extern int read_and_echo_key(void);
extern void draw_six_line_panel(void);
extern int random_below(int upper);
extern struct newgame_actor far *create_class_object(
    int first, int kind, int third, int fourth);
extern void apply_all_related_records(struct newgame_actor far *actor);
extern void far *create_generated_actor(int kind, int subtype, int third,
                                        int fourth, int fifth, int sixth);
extern int insert_inventory_chain();
extern int initialize_graphics_text_layout(void);

#ifndef QMAJIK_C38740_DATA_OWNER
int newgame_actor_kinds[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

int newgame_item_kinds[10] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

char newgame_first_line[] = "QUICK MAJIK";
char newgame_second_line[] = "(s)tart the game";
char newgame_third_line[] = "<ESC> out of game";
char newgame_prompt[] = "Choose one > ";
#endif

int setup_new_game(void)
{
    unsigned long capacity;
    struct newgame_actor far *actor;
    struct newgame_node far *node;
    register int index;
    register int key;

    initialize_alternate_text_layout();
    cleardevice();
    draw_layered_viewport_border();

    moveto(newgame_column, newgame_line_height);
    draw_game_text(newgame_output, newgame_first_line);
    moveto(newgame_column, newgame_line_height * 3);
    draw_game_text(newgame_output, newgame_second_line);
    moveto(newgame_column, newgame_line_height * 5);
    draw_game_text(newgame_output, newgame_third_line);

    for (;;) {
        strcpy(newgame_message_buffer, newgame_prompt);
        write_message_line(newgame_message_buffer);
        key = read_and_echo_key();
        switch (key) {
        case 0x1b:
            draw_six_line_panel();
            break;
        case 0x73:
            goto create_actor;
        }
    }

create_actor:
    actor = create_class_object(
        0, newgame_actor_kinds[random_below(16) - 1], 0, 20);
    apply_all_related_records(actor);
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

    insert_inventory_chain(
        actor,
        create_generated_actor(2, -1, -1, 31 - random_below(8), -1, -1));

    for (index = 0; index < 4; ++index) {
        insert_inventory_chain(
            actor,
            create_generated_actor(3, -1, -1, 31 - random_below(8), -1, -1));
    }

    for (index = 0; index < 5; ++index) {
        insert_inventory_chain(
            actor,
            create_generated_actor(1, random_below(7) - 1, -1,
                                   31 - random_below(8), -1, -1));
    }

    for (index = 0; index < 5; ++index) {
        insert_inventory_chain(
            actor,
            create_generated_actor(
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
    initialize_graphics_text_layout();
    return 0;
}
