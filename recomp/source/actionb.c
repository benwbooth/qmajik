#include "gstate.h"
/* B bash action recovered from MAJIK.EXE. */

/* Item record (recomp/NAMING.md item family); bashing spends the
   quality byte as the object's durability. */
struct bash_record {
    struct bash_record far *next;
    struct bash_record far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a: bash damage lands here; below zero destroys it */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: bit 0 groups followers, 0x10 inside a container */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct bash_record far *effects;    /* +0x14: the item's effect chain */
};

/* Stats block at creature+0x14 (catalog 4). */
struct bash_stats {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char strength;             /* +0x06 */
    unsigned char dexterity;            /* +0x07 */
    unsigned char constitution;         /* +0x08 */
    unsigned char intelligence;         /* +0x09 */
    unsigned char wisdom;               /* +0x0a */
    unsigned char charisma;             /* +0x0b */
    unsigned char to_hit;               /* +0x0c */
    unsigned char to_damage;            /* +0x0d */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10: current hit points */
};

/* The first three of the sixteen equipment slots (catalog 3): right
   hand, left hand, then the readied shield. */
struct bash_equipment {
    struct bash_record far *right_hand; /* +0x00 */
    struct bash_record far *left_hand;  /* +0x04 */
    struct bash_record far *shield;     /* +0x08 */
};

/* Creature record (catalog 3). */
struct bash_actor {
    struct bash_actor far *next;        /* +0x00 */
    struct bash_actor far *previous;    /* +0x04 */
    void far *effects;                  /* +0x08: its effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    struct bash_stats far *stats;       /* +0x14 */
    void far *pack;                     /* +0x18: pack chain */
    struct bash_equipment far *hands;   /* +0x1c: equipment-slot pointers */
    void far *pending_cast;             /* +0x20: spell event being cast (actionc.c) */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: 0x10 flying, 0x20 levitated */
};

/* One 8-byte grid entry (catalog 9). */
struct bash_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct bash_cell bash_map_row[50];

/* One screen cell: glyph plus change/seen flag bits. */
struct bash_display_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1: changed, redraw picks it up */
};

typedef struct bash_display_cell bash_display_row[50];

/* Game-state block at DS 4057 (catalog 11). */
struct bash_shared_state {
    char glyph_and_view_size[0x10];     /* DGROUP prefix, chosen glyph, view size */
    int direction_columns[10];
    int direction_rows[10];
    char glyph_and_image_state[0xd0];   /* +0x38 output glyph, map flag, images */
    bash_map_row far *map;              /* +0x108: the 100x50 grid */
    char view_and_event_state[0x2f];    /* +0x10c view corner, clock, events */
    bash_display_row far *display_map;  /* +0x13b: the screen cell grid */
};

extern unsigned char nd000a;
extern unsigned char actor_detach_error;
#define bash_column_delta ((int far *)(&nd000a - 20))
#define bash_row_delta ((int far *)(&nd000a))
#define bash_map \
    (*(bash_map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define bash_display_map \
    (*(bash_display_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + 315U))
#define special_object_lists \
    (*(struct bash_record far * far * far *)&actor_detach_error)
#define special_actor_lists \
    (*(struct bash_actor far * far * far *) \
         (&actor_detach_error + 4U))

extern int write_message_line(char far *message);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int choose_actor_direction(struct bash_actor far *actor);
#endif
extern int resolve_actor_attack(struct bash_actor far *actor,
                                struct bash_actor far *target);
extern int play_sound_effect(int effect);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *find_record_by_key_8(void far *records, int kind);
#endif
extern int random_below(int upper);
extern int intercept_damage_with_shield();
extern void far *create_word_record(int kind, int strength, int magnitude, int tag, int handler);
extern int apply_definition_effect(struct bash_actor far *actor,
                                   struct bash_record far *effect);
extern int recycle_node_chain(void far *record);
extern void far *destroy_actor(void far *actor);
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *select_menu_list_record(char far *prompt, int silent);
extern void far *remove_actor_record(void far *actor, void far *source);
extern int detach_and_free_object_run(void far *owner, void far *record);
extern int visit_chained_owner_actions(void far *owner, int kind);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int actor_minimum_value(void far *actor);
#endif

#ifdef QMAJIK_NATIVE_DATA_C172
#define bash_flying ((char near *)&nd006 + 926)
#define bash_levitated ((char near *)&nd006 + 951)
#define bash_target_with_shield ((char near *)&nd006 + 979)
#define bash_target ((char near *)&nd006 + 1009)
#define bash_nothing ((char near *)&nd006 + 1022)
#define bash_what ((char near *)&nd006 + 1038)
#define bash_with_shield ((char near *)&nd006 + 1049)
#define bash_ouch ((char near *)&nd006 + 1076)
#define bash_self_death ((char near *)&nd006 + 1088)
#define bash_explodes ((char near *)&nd006 + 1117)
#define bash_break_lock ((char near *)&nd006 + 1143)
#else
static char bash_flying[] = "can't bash while flying!";
static char bash_levitated[] = "can't bash while levitated!";
static char bash_target_with_shield[] =
    "you bash it with your shield!";
static char bash_target[] = "you bash it!";
static char bash_nothing[] = "nothing to bash";
static char bash_what[] = "Bash what?";
static char bash_with_shield[] = "you bash with your shield!";
static char bash_ouch[] = "owwwwwwwch!";
static char bash_self_death[] = "you bashed yourself to death";
static char bash_explodes[] = "it explodes in your face!";
static char bash_break_lock[] = "you break the lock!";
#endif

/* The 'B' command: bash the chosen direction. A creature there is
   attacked (d8 with an unbroken shield -- kind 0x8e marks a broken one
   -- else d4, with a 3-in-20 chance of a level-scaled master-variant
   0x1f effect on either side). Otherwise a visible (no kind-0x55
   marker), uncontained object is chosen and battered: its quality
   drops by d8/d4, the basher may hurt himself, a lock (kind 0x57) may
   break, and a wrecked object explodes off the map. Tag 0x3ed handlers
   run afterwards. */
int action_b(struct bash_actor far *actor)
{
    int target_column;
    struct bash_record far *selected;
    struct bash_record far *cursor;
    struct bash_record far *found;
    struct bash_record far *effect;
    struct bash_actor far *target;
    register int direction;         /* the direction, then the candidate count */
    register int target_row;

    if ((actor->modes & 0x10) != 0) {
        write_message_line(bash_flying);
        goto failed;
    }
    if ((actor->modes & 0x20) != 0) {
        write_message_line(bash_levitated);
        goto failed;
    }
    direction = choose_actor_direction(actor);
    if (direction == 0)
        goto failed;

    target_row = actor->row + bash_row_delta[direction];
    target_column =
        actor->column + bash_column_delta[direction];

    if ((target = special_actor_lists[
             bash_map[target_row][target_column].actors]) != 0) {
        if (resolve_actor_attack(actor, target) == 0)
            goto succeeded;
        play_sound_effect(5);
        if (actor->hands != 0 &&
            (selected = actor->hands->shield) != 0 &&
            find_record_by_key_8(selected->effects, 0x8e) == 0) {
            write_message_line(bash_target_with_shield);
            intercept_damage_with_shield(actor, random_below(8));
            target->stats->hit_points -= random_below(8);
        } else {
            write_message_line(bash_target);
            target->stats->hit_points -= random_below(4);
            if (random_below(20) < 3) {
                effect = create_word_record(
                    0x801f, 0, actor->level / 3 + 1, 0, 0);
                apply_definition_effect(actor, effect);
                recycle_node_chain(effect);
            }
        }
        if (random_below(20) < 3) {
            effect = create_word_record(
                0x801f, 0, actor->level / 3 + 1, 0, 0);
            apply_definition_effect(target, effect);
            recycle_node_chain(effect);
        }
        if (target->stats->hit_points < 0)
            destroy_actor(target);
        goto succeeded;
    }

    selected = special_object_lists[
        bash_map[target_row][target_column].objects];
    if (selected == 0)
        goto nothing_to_bash;

    direction = 0;
    clear_screen_entries();
    cursor = selected;
    goto scan_condition;

scan_body:
    if ((effect = find_record_by_key_8(cursor->effects, 0x55)) == 0 &&
        (cursor->flags & 0x10) == 0) {
        ++direction;
        add_text_list_entry(cursor, 0);
    }
    while (cursor != 0 && (cursor->flags & 1) != 0)
        cursor = cursor->next;
    if (cursor != 0)
        cursor = cursor->next;

scan_condition:
    if (cursor != 0)
        goto scan_body;

    cursor = selected;
    if (direction == 1)
        goto object_selected;
    selected = select_menu_list_record(bash_what, 0);
    if (selected != 0)
        goto selected_object;

nothing_to_bash:
    write_message_line(bash_nothing);

failed:
    return 0;

selected_object:
    cursor = selected;

object_selected:
    play_sound_effect(5);
    if (actor->hands != 0 &&
        (cursor = actor->hands->shield) != 0 &&
        find_record_by_key_8(cursor->effects, 0x8e) == 0) {
        write_message_line(bash_with_shield);
        intercept_damage_with_shield(actor, random_below(8));
        selected->quality -= random_below(8);
    } else {
        write_message_line(bash_target);
        selected->quality -= random_below(4);
        if (random_below(20) < 2) {
            effect = create_word_record(
                0x801f, 0, actor->level / 3 + 1, 0, 0);
            apply_definition_effect(actor, effect);
            recycle_node_chain(effect);
        }
        if (random_below(20) < 4) {
            write_message_line(bash_ouch);
            actor->stats->hit_points -= random_below(3);
            if (actor->stats->hit_points < 0) {
                write_message_line(bash_self_death);
                destroy_actor(actor);
                goto action_done;
            }
        }
    }

    if (selected->quality < 0) {
        play_sound_effect(14);
        write_message_line(bash_explodes);
        bash_display_map[selected->row][selected->column]
            .flags |= 1;
        remove_actor_record(selected, (void far *)1L);
    }

    if ((found = find_record_by_key_8(selected->effects, 0x57)) != 0 &&
        random_below(20) < 5) {
        play_sound_effect(9);
        write_message_line(bash_break_lock);
        detach_and_free_object_run(selected, found);
    }
    visit_chained_owner_actions(selected, 0x3ed);

succeeded:
    actor->stored_moves += actor_minimum_value(actor) / 3 + 1;

action_done:
    return 1;
}

#undef special_actor_lists
#undef special_object_lists
#undef bash_display_map
#undef bash_map
#undef bash_row_delta
#undef bash_column_delta
