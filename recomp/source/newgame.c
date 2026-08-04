#include "gstate.h"
/* New-game actor and starting-inventory setup recovered from MAJIK.EXE. */

/* 28-byte stats block view; only the experience dword is written. */
struct newgame_stats {
    char stats_before_experience[0x14];
    unsigned long experience;   /* +0x14 */
};

/* Item record view; the identified flag (bit 2) is set on each pack item. */
struct newgame_node {
    struct newgame_node far *next;      /* +0x00 */
    char record_middle[0x0c];   /* +0x04 previous, level, descriptor bytes, square */
    unsigned int flags;         /* +0x10: bit 2 = identified */
};

/* Creature record view (recomp/NAMING.md). */
struct newgame_actor {
    char record_head[0x14];
    struct newgame_stats far *stats;    /* +0x14 */
    struct newgame_node far *pack;      /* +0x18: carried-item chain */
    char slots_and_spare[8];    /* +0x1c slots, +0x20 spare */
    int action_count;           /* +0x24: turn credit, seeded to ten */
    char variant_and_kind[2];   /* +0x26 */
    unsigned char level;        /* +0x28 */
    char armour_to_column[4];   /* +0x29..+0x2c */
    unsigned char state_flags;  /* +0x2d: bit 1 = awake and hunting */
};

extern unsigned char display_mode;
extern unsigned char m34_source_slots;
extern char far shared_message_buffer[];
/* Display setup words (base 0x5_1940): message x, char height, text colour. */
#define newgame_message_x (*(int far *)(&display_mode + 34U))
#define newgame_char_height (*(int far *)(&display_mode + 56U))
#define newgame_text_color (*(int far *)(&display_mode + 44U))
#define hero \
    (*(struct newgame_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
/* Party slot array (m34f90.c): slot 0 carries the player, slot 1 is
   zeroed to end the list. */
#define player_actor \
    (*(struct newgame_actor far * far *)(&m34_source_slots + 0U))
#define party_list_terminator \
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
extern void far *create_generated_actor(int item_class, int kind,
                                        int variant_index, int level,
                                        int enchantment_index,
                                        int property_group);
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

/* Show the title menu ((s)tart / escape to the exit panel), then build
   the hero: a creature of one of the sixteen starting kinds, awake
   (state bit 1) with ten turn credits, experience seeded at 50 doubled
   once per level past two (additions capped at 0x80000), and a pack of
   one class-2 item, four class-3 items, five random class-1 items and
   five class-1 items from the kind table - all marked identified.  The
   hero lands in the hero pointer and the first party slot. */
int setup_new_game(void)
{
    unsigned long experience_points;
    struct newgame_actor far *actor;
    struct newgame_node far *node;
    register int index;
    register int key;

    initialize_alternate_text_layout();
    cleardevice();
    draw_layered_viewport_border();

    moveto(newgame_message_x, newgame_char_height);
    draw_game_text(newgame_text_color, newgame_first_line);
    moveto(newgame_message_x, newgame_char_height * 3);
    draw_game_text(newgame_text_color, newgame_second_line);
    moveto(newgame_message_x, newgame_char_height * 5);
    draw_game_text(newgame_text_color, newgame_third_line);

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
    actor->state_flags |= 1;
    actor->action_count = 10;

    experience_points = 50L;
    for (index = 0; index < actor->level - 2; ++index) {
        if (experience_points < 0x80000L)
            experience_points += experience_points;
        else
            experience_points += 0x80000L;
    }
    actor->stats->experience = experience_points;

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

    node = actor->pack;
    while (node != 0) {
        node->flags |= 2;
        node = node->next;
    }

    hero = actor;
    player_actor = hero;
    party_list_terminator = 0;
    initialize_graphics_text_layout();
    return 0;
}
