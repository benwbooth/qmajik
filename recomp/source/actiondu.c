#include "gstate.h"
/* Uppercase-D trap-disarming action recovered from MAJIK.EXE. */

/* Record header view of a trap record (kind 0x56). */
struct disarm_record {
    struct disarm_record far *next;
    struct disarm_record far *previous;
    int kind;                   /* +0x08: 0x56 marks the trap */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c: bit 0 groups the trap's records */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int magnitude;              /* +0x12 */
};

/* Item record (recomp/NAMING.md item family). */
struct disarm_item {
    struct disarm_item far *next;
    struct disarm_item far *previous;
    int level;                  /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct disarm_record far *effects;  /* +0x14: the item's effect chain */
};

/* Stats block at creature+0x14 (catalog 4). */
struct disarm_stats {
    unsigned char stat_copy[6]; /* +0x00: working copies of the six stats */
    unsigned char strength;     /* +0x06 */
    unsigned char dexterity;    /* +0x07: rolled with tag 0x41e to disarm */
};

/* Creature record (catalog 3). */
struct disarm_actor {
    struct disarm_actor far *next;      /* +0x00 */
    struct disarm_actor far *previous;  /* +0x04 */
    struct disarm_record far *effects;  /* +0x08: its effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    struct disarm_stats far *stats;     /* +0x14 */
    void far *pack;                     /* +0x18: pack chain */
    void far *hands;                    /* +0x1c: equipment-slot pointers */
    void far *pending_cast;             /* +0x20: spell event being cast (actionc.c) */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 0x80 no longer there */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: bit 4 blocks actions, 0x10 flying */
};

/* One 8-byte grid entry (catalog 9). */
struct disarm_map_cell {
    unsigned int object_list;
    unsigned int actor_list;
    unsigned int field_list;
    unsigned int terrain_definition;
};

typedef struct disarm_map_cell disarm_map_row[50];

/* Game-state block at DS 4057 (catalog 11). */
struct disarm_shared_state {
    char glyph_and_view_size[0x10];     /* DGROUP prefix, chosen glyph, view size */
    int direction_columns[10];
    int direction_rows[10];
    char glyph_and_image_state[0xd0];   /* +0x38 output glyph, map flag, images */
    disarm_map_row far *map;            /* +0x108: the 100x50 grid */
    char view_and_event_state[0x37];    /* +0x10c view corner, clock, events,
                                           screen and creature pointers */
    struct disarm_actor far *hero;      /* +0x143: the hero pointer (0x4_06B3) */
};

extern unsigned char nd000a;
extern unsigned char actor_detach_error;
#define disarm_column_delta ((int far *)(&nd000a - 20))
#define disarm_row_delta ((int far *)(&nd000a))
#define disarm_map \
    (*(disarm_map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define disarm_hero \
    (*(struct disarm_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define special_object_lists \
    (*(struct disarm_item far * far * far *)&actor_detach_error)
extern char far *action_blocked_message;
extern unsigned char far nd005;
#define action_blocked_message (*(char far * far *)(&nd005 + 20))

extern int write_message_line(char far *message);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *find_record_by_key_8(void far *records, int kind);
extern int choose_actor_direction(struct disarm_actor far *actor);
#endif
extern int clear_screen_entries(void);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *select_menu_list_record(char far *prompt, int silent);
#endif
extern int play_sound_effect(int effect);
extern int random_below(int upper);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int total_actor_effect(void far *actor, int kind, int value);
#endif
extern int detach_and_free_object_run(void far *owner, void far *record);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int visit_action_nodes(void far *records, int kind, void far *owner);
extern int actor_minimum_value(void far *actor);
#endif

#ifdef QMAJIK_NATIVE_DATA_C172
#define disarm_flying ((char near *)&nd006 + 1880)
#define disarm_confused ((char near *)&nd006 + 1913)
#define disarm_nothing_available ((char near *)&nd006 + 1937)
#define disarm_prompt ((char near *)&nd006 + 1955)
#define disarm_nothing_chosen ((char near *)&nd006 + 1973)
#define disarm_attempt ((char near *)&nd006 + 1988)
#define disarm_success ((char near *)&nd006 + 2014)
#else
static char disarm_flying[] = "can't disarm traps while flying!";
static char disarm_confused[] = "too confused to disarm!";
static char disarm_nothing_available[] = "nothing to disarm";
static char disarm_prompt[] = "disarm what trap?";
static char disarm_nothing_chosen[] = "disarm nothing";
static char disarm_attempt[] = "you attempt to disarm it!";
static char disarm_success[] = "you disarm it!";
#endif

/* The 'D' command: disarm a visible trap on an adjacent square (an
   item carrying a kind-0x56 record and no hidden 0x55 marker). Twice
   the dexterity total (tag 0x41e) must beat d100: success removes the
   trap's grouped records; failure springs its 0x45e handlers, then its
   0x45f handlers if the actor still stands. Costs a double move unless
   the trap killed the actor. */
int action_d_upper(struct disarm_actor far *actor)
{
    int target_column;
    struct disarm_item far *selected;
    struct disarm_item far *item;
    struct disarm_record far *record;
    register int direction;         /* the direction, then the candidate count */
    register int target_row;

    if (disarm_hero == actor &&
        (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
    } else if ((actor->modes & 0x10) != 0) {
        write_message_line(disarm_flying);
    } else if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        write_message_line(disarm_confused);
    } else {
        direction = choose_actor_direction(actor);
        if (direction != 0) {
            target_row = actor->row +
                         disarm_row_delta[direction];
            target_column = actor->column +
                            disarm_column_delta[direction];
            direction = 0;
            item = special_object_lists[
                disarm_map[target_row][target_column].object_list];
            clear_screen_entries();
            while (item != 0) {
                if ((record = find_record_by_key_8(
                         item->effects, 0x56)) != 0) {
                    if ((record = find_record_by_key_8(
                             item->effects, 0x55)) == 0) {
                        ++direction;
                        add_text_list_entry(item, 0);
                    }
                }
                item = item->next;
            }
            if (direction == 0) {
                write_message_line(disarm_nothing_available);
            } else {
                selected = select_menu_list_record(disarm_prompt, 0);
                if (selected == 0) {
                    write_message_line(disarm_nothing_chosen);
                    goto failed;
                }
                goto selected_trap;
            }
        }
    }
failed:
    return 0;

selected_trap:
    play_sound_effect(0);
    write_message_line(disarm_attempt);
    if (random_below(100) <
        total_actor_effect(actor, 0x41e,
                           actor->stats->dexterity) * 2) {
        play_sound_effect(9);
        write_message_line(disarm_success);
        record = find_record_by_key_8(selected->effects, 0x56);
        while (record->previous != 0 &&
               (record->previous->flags & 1) != 0)
            record = record->previous;
        detach_and_free_object_run(selected, record);
    } else {
        visit_action_nodes(selected->effects, 0x45e, actor);
        if ((actor->state_flags & 0x80) == 0)
            visit_action_nodes(selected->effects, 0x45f, actor);
    }
    if ((actor->state_flags & 0x80) == 0)
        actor->stored_moves += actor_minimum_value(actor) * 2;
    return 1;
}

#undef action_blocked_message
#undef special_object_lists
#undef disarm_hero
#undef disarm_map
#undef disarm_row_delta
#undef disarm_column_delta
