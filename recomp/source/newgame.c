#include "qapi.h"
#include "gstate.h"
/* New-game actor and starting-inventory setup recovered from MAJIK.EXE. */

/* Contextual name for a canonical starting-inventory item. */
typedef qmajik_item newgame_item;

extern unsigned char video_class;
extern unsigned char parley_party_slots;
extern char far shared_message_buffer[];
/* Display setup words (base 0x5_1940): message x, char height, text colour. */
#define newgame_message_x (*(int far *)(&video_class + 34U))
#define newgame_char_height (*(int far *)(&video_class + 56U))
#define newgame_text_color (*(int far *)(&video_class + 44U))
#define hero \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* Party slot array (parley.c): slot 0 carries the player, slot 1 is
   zeroed to end the list. */
#define player_actor \
    (*(qmajik_actor far * far *)(&parley_party_slots + 0U))
#define party_list_terminator \
    (*(unsigned long far *)(&parley_party_slots + 4U))
#define newgame_message_buffer shared_message_buffer

#ifndef __clang__
extern int initialize_alternate_text_layout(void);
#endif
#ifndef __clang__
extern void cleardevice(void);
#endif
#ifndef __clang__
extern void draw_layered_viewport_border(void);
#endif
#ifndef __clang__
extern void moveto(int column, int row);
#endif
#ifndef __clang__
extern void draw_game_text(int output, char far *text);
#endif
#ifndef __clang__
extern void strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int read_and_echo_key(void);
#endif
#ifndef __clang__
extern void draw_six_line_panel(void);
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern qmajik_actor far *create_creature(
    int kind_index, int variant, int form, int level);
#endif
#ifndef __clang__
extern void apply_all_related_records(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern newgame_item far *manufacture_item(int item_class, int kind,
                                         int variant_index, int level,
                                         int enchantment_index,
                                         int property_group);
#endif
#ifndef __clang__
extern int insert_inventory_chain();
#endif
#ifndef __clang__
extern int initialize_graphics_text_layout(void);
#endif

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
    qmajik_actor far *hero_actor;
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

    pack_item = hero_actor->inventory;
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
