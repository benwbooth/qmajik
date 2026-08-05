#include "gstate.h"
/* New-game actor and starting-inventory setup recovered from MAJIK.EXE. */

/* Full 28-byte statistics block; new-game setup writes experience only. */
typedef struct newgame_stats {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];         /* +0x00: working copies of the six stats */
    unsigned char stat_base[8];         /* +0x06: six base stats, to-hit, damage */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10 */
    unsigned char morale;               /* +0x12 */
    unsigned char mana;                 /* +0x13 */
    unsigned long experience;           /* +0x14 */
    unsigned char pace_now;             /* +0x18 */
    unsigned char pace;                 /* +0x19 */
    unsigned char stealth;              /* +0x1a */
    unsigned char armour_base;          /* +0x1b */
} newgame_stats;

/* Item record view; the identified flag (bit 2) is set on each pack item. */
typedef struct newgame_item {
    struct newgame_item far *next;      /* +0x00 */
    struct newgame_item far *previous;  /* +0x04 */
    unsigned int level;                 /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10 */
    unsigned char kind;                 /* +0x12 */
    unsigned char item_class;           /* +0x13 */
} newgame_item;

/* Creature record view (recomp/NAMING.md). */
typedef struct newgame_actor {
    struct newgame_actor far *next;      /* +0x00 */
    struct newgame_actor far *previous;  /* +0x04 */
    void far *effects;                   /* +0x08 */
    struct newgame_actor far *leader;    /* +0x0c */
    void far *quarry;                    /* +0x10 */
    newgame_stats far *stats;            /* +0x14 */
    newgame_item far *pack;              /* +0x18: carried-item chain */
    void far *equipment_slots;           /* +0x1c: sixteen slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];      /* +0x20 */
    int stored_moves;                    /* +0x24: starting turn credit */
    unsigned char variant;               /* +0x26 */
    unsigned char kind_index;            /* +0x27 */
    unsigned char level;                 /* +0x28 */
    unsigned char armour;                /* +0x29 */
    unsigned char shield;                /* +0x2a */
    unsigned char row;                   /* +0x2b */
    unsigned char column;                /* +0x2c */
    unsigned char state_flags;           /* +0x2d */
    unsigned char glyph;                 /* +0x2e */
    unsigned char temperament;           /* +0x2f */
    unsigned char modes;                 /* +0x30 */
} newgame_actor;

extern unsigned char video_class;
extern unsigned char parley_party_slots;
extern char far shared_message_buffer[];
/* Display setup words (base 0x5_1940): message x, char height, text colour. */
#define newgame_message_x (*(int far *)(&video_class + 34U))
#define newgame_char_height (*(int far *)(&video_class + 56U))
#define newgame_text_color (*(int far *)(&video_class + 44U))
#define hero \
    (*(struct newgame_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* Party slot array (parley.c): slot 0 carries the player, slot 1 is
   zeroed to end the list. */
#define player_actor \
    (*(struct newgame_actor far * far *)(&parley_party_slots + 0U))
#define party_list_terminator \
    (*(unsigned long far *)(&parley_party_slots + 4U))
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
extern newgame_actor far *create_creature(
    int kind_index, int variant, int form, int level);
extern void apply_all_related_records(newgame_actor far *actor);
extern newgame_item far *manufacture_item(int item_class, int kind,
                                         int variant_index, int level,
                                         int enchantment_index,
                                         int property_group);
extern int insert_inventory_chain();
extern int initialize_graphics_text_layout(void);

#ifndef QMAJIK_STATUS_VIEW_DATA_OWNER
int newgame_actor_variants[QMAJIK_HERO_VARIANT_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

int newgame_item_kinds[QMAJIK_NEWGAME_ITEM_KIND_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

char newgame_first_line[] = "QUICK MAJIK";
char newgame_second_line[] = "(s)tart the game";
char newgame_third_line[] = "<ESC> out of game";
char newgame_prompt[] = "Choose one > ";
#endif

/* Show the title menu ((s)tart / escape to the exit panel), then build
   the hero: kind zero with one of sixteen starting variants, hunting
   (state bit 1) with ten turn credits, experience seeded at 50 doubled
   once per level past two (additions capped at 524288), and a pack of
   one class-2 item, four class-3 items, five random class-1 items and
   five class-1 items from the kind table - all marked identified.  The
   hero lands in the hero pointer and the first party slot. */
int setup_new_game(void)
{
    unsigned long experience_points;
    newgame_actor far *hero_actor;
    newgame_item far *pack_item;
    register int loop_index;
    register int menu_key;

    initialize_alternate_text_layout();
    cleardevice();
    draw_layered_viewport_border();

    moveto(newgame_message_x, newgame_char_height);
    draw_game_text(newgame_text_color, newgame_first_line);
    moveto(newgame_message_x,
           newgame_char_height * QMAJIK_TITLE_SECOND_LINE);
    draw_game_text(newgame_text_color, newgame_second_line);
    moveto(newgame_message_x,
           newgame_char_height * QMAJIK_TITLE_THIRD_LINE);
    draw_game_text(newgame_text_color, newgame_third_line);

    for (;;) {
        strcpy(newgame_message_buffer, newgame_prompt);
        write_message_line(newgame_message_buffer);
        menu_key = read_and_echo_key();
        switch (menu_key) {
        case QMAJIK_TITLE_ESCAPE_KEY:
            draw_six_line_panel();
            break;
        case QMAJIK_TITLE_START_KEY:
            goto create_hero;
        }
    }

create_hero:
    hero_actor = create_creature(
        QMAJIK_HERO_KIND,
        newgame_actor_variants[
            random_below(QMAJIK_HERO_VARIANT_COUNT) - 1],
        QMAJIK_HERO_FORM, QMAJIK_HERO_START_LEVEL);
    apply_all_related_records(hero_actor);
    hero_actor->state_flags |= QMAJIK_CREATURE_HUNTING;
    hero_actor->stored_moves = QMAJIK_HERO_START_MOVES;

    experience_points = QMAJIK_HERO_START_EXPERIENCE;
    for (loop_index = 0;
         loop_index < hero_actor->level - QMAJIK_HERO_EXP_LEVEL_BASE;
         ++loop_index) {
        if (experience_points < QMAJIK_HERO_EXPERIENCE_STEP)
            experience_points += experience_points;
        else
            experience_points += QMAJIK_HERO_EXPERIENCE_STEP;
    }
    hero_actor->stats->experience = experience_points;

    insert_inventory_chain(
        hero_actor,
        manufacture_item(
            QMAJIK_START_FIXED_ITEM_CLASS,
            QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE,
            QMAJIK_START_ITEM_LEVEL_BASE -
                random_below(QMAJIK_START_ITEM_LEVEL_ROLL),
            QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE));

    for (loop_index = 0;
         loop_index < QMAJIK_START_SECOND_ITEM_COUNT; ++loop_index) {
        insert_inventory_chain(
            hero_actor,
            manufacture_item(
                QMAJIK_START_SECOND_ITEM_CLASS,
                QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE,
                QMAJIK_START_ITEM_LEVEL_BASE -
                    random_below(QMAJIK_START_ITEM_LEVEL_ROLL),
                QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE));
    }

    for (loop_index = 0;
         loop_index < QMAJIK_START_COMMON_ITEM_COUNT; ++loop_index) {
        insert_inventory_chain(
            hero_actor,
            manufacture_item(
                QMAJIK_START_COMMON_ITEM_CLASS,
                random_below(QMAJIK_START_RANDOM_KIND_COUNT) - 1,
                QMAJIK_RANDOM_CHOICE,
                QMAJIK_START_ITEM_LEVEL_BASE -
                    random_below(QMAJIK_START_ITEM_LEVEL_ROLL),
                QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE));
    }

    for (loop_index = 0;
         loop_index < QMAJIK_START_COMMON_ITEM_COUNT; ++loop_index) {
        insert_inventory_chain(
            hero_actor,
            manufacture_item(
                QMAJIK_START_COMMON_ITEM_CLASS,
                newgame_item_kinds[
                    random_below(QMAJIK_NEWGAME_ITEM_KIND_COUNT) - 1],
                QMAJIK_RANDOM_CHOICE,
                QMAJIK_START_ITEM_LEVEL_BASE -
                    random_below(QMAJIK_START_ITEM_LEVEL_ROLL),
                QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE));
    }

    pack_item = hero_actor->pack;
    while (pack_item != 0) {
        pack_item->flags |= QMAJIK_ITEM_IDENTIFIED;
        pack_item = pack_item->next;
    }

    hero = hero_actor;
    player_actor = hero;
    party_list_terminator = 0;
    initialize_graphics_text_layout();
    return 0;
}
