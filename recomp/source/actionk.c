#include "gstate.h"
/* K kick action recovered from MAJIK.EXE. */

/* Item record (recomp/NAMING.md item family); kicking spends the
   quality byte as the object's durability. */
struct kick_record {
    struct kick_record far *next;
    struct kick_record far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a: kick damage lands here; below zero destroys it */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: bit 0 groups followers, 0x10 inside a container */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct kick_record far *effects;    /* +0x14: the item's effect chain */
};

/* Stats block at creature+0x14 (catalog 4). */
struct kick_stats {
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

/* Creature record (catalog 3). */
struct kick_actor {
    struct kick_actor far *next;        /* +0x00 */
    struct kick_actor far *previous;    /* +0x04 */
    void far *effects;                  /* +0x08: its effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    struct kick_stats far *stats;       /* +0x14 */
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
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: bit 4 blocks actions, 0x10 flying */
};

/* One 8-byte grid entry (catalog 9). */
struct kick_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct kick_cell kick_map_row[50];

/* One screen cell: glyph plus change/seen flag bits. */
struct kick_display_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1: changed, redraw picks it up */
};

typedef struct kick_display_cell kick_display_row[50];

/* Game-state block at DS 4057 (catalog 11). */
struct kick_shared_state {
    char glyph_and_view_size[0x10];     /* DGROUP prefix, chosen glyph, view size */
    int direction_columns[10];
    int direction_rows[10];
    char glyph_and_image_state[0xd0];   /* +0x38 output glyph, map flag, images */
    kick_map_row far *map;              /* +0x108: the 100x50 grid */
    char view_and_event_state[0x2f];    /* +0x10c view corner, clock, events */
    kick_display_row far *display_map;  /* +0x13b: the screen cell grid */
    struct kick_actor far *creature_list; /* +0x13f: live-creature chain head */
    struct kick_actor far *hero;        /* +0x143: the hero pointer (0x4_06B3) */
};

extern unsigned char nd000a;
extern unsigned char actor_detach_error;
#define kick_column_delta ((int far *)(&nd000a - 20))
#define kick_row_delta ((int far *)(&nd000a))
#define kick_map \
    (*(kick_map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define kick_display_map \
    (*(kick_display_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + 315U))
#define kick_hero \
    (*(struct kick_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define special_object_lists \
    (*(struct kick_record far * far * far *)&actor_detach_error)
#define special_actor_lists \
    (*(struct kick_actor far * far * far *) \
         (&actor_detach_error + 4U))
extern char far *action_blocked_message;
extern unsigned char far nd005;
#define action_blocked_message (*(char far * far *)(&nd005 + 20))

extern int write_message_line(char far *message);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int choose_actor_direction(struct kick_actor far *actor);
extern int resolve_actor_attack(struct kick_actor far *actor,
                                struct kick_actor far *target);
#endif
extern int play_sound_effect(int effect);
extern int random_below(int upper);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *destroy_actor(void far *actor);
extern int actor_minimum_value(void far *actor);
#endif
extern int clear_screen_entries(void);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *find_record_by_key_8(void far *records, int kind);
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *select_menu_list_record(char far *prompt, int silent);
#endif
extern int detach_object_chain(void far *record);
extern int position_in_bounds(int row, int column);
extern int create_effect406(void far *actor, void far *source, int row, int column);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *remove_actor_record(void far *actor, void far *source);
extern int detach_and_free_object_run(void far *owner, void far *record);
#endif
extern int visit_chained_owner_actions(void far *owner, int kind);

#ifdef QMAJIK_NATIVE_DATA_C172
#define kick_flying ((char near *)&nd006 + 1163)
#define kick_monster ((char near *)&nd006 + 1193)
#define kick_off_balance ((char near *)&nd006 + 1214)
#define kick_nothing ((char near *)&nd006 + 1234)
#define kick_what ((char near *)&nd006 + 1250)
#define kick_object ((char near *)&nd006 + 1261)
#define kick_ouch ((char near *)&nd006 + 1274)
#define kick_self_death ((char near *)&nd006 + 1283)
#define kick_explodes ((char near *)&nd006 + 1117)
#define kick_break_lock ((char near *)&nd006 + 1143)
#else
static char kick_flying[] = "you are flying and can't kick";
static char kick_monster[] = "you kick the monster";
static char kick_off_balance[] = "you are off balance";
static char kick_nothing[] = "nothing to kick";
static char kick_what[] = "Kick what?";
static char kick_object[] = "you kick it!";
static char kick_ouch[] = "Yoweeeee!";
static char kick_self_death[] = "you kicked yourself to death";
static char kick_explodes[] = "it explodes in your face!";
static char kick_break_lock[] = "you break the lock!";
#endif

/* The 'K' command: kick the chosen direction. A creature there takes
   d4 and may die; otherwise a visible, uncontained object is chosen,
   detached from its square and sent sliding along the kick direction
   (create_effect406 carries it toward the map edge). The kicker
   may lose his balance or hurt himself, the object loses d4 quality
   (gone when negative, with an explosion), a lock (kind 0x57) may
   break, and tag 0x3ed handlers run afterwards. */
int action_k(struct kick_actor far *actor)
{
    int target_row;
    int target_column;
    struct kick_record far *selected;
    struct kick_record far *cursor;
    struct kick_record far *found;
    struct kick_actor far *target;
    register int direction;         /* the direction, then the candidate count */
    register int saved_direction;

    if (actor == kick_hero &&
        (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }
    if ((actor->modes & 0x10) != 0) {
        write_message_line(kick_flying);
        goto failed;
    }

    direction = choose_actor_direction(actor);
    saved_direction = direction;
    if (direction == 0)
        goto failed;
    target_row = actor->row + kick_row_delta[direction];
    target_column =
        actor->column + kick_column_delta[direction];

    if ((target = special_actor_lists[
             kick_map[target_row][target_column].actors]) != 0) {
        if (resolve_actor_attack(actor, target) == 0)
            goto succeeded;
        write_message_line(kick_monster);
        play_sound_effect(5);
        target->stats->hit_points -= random_below(4);
        if (target->stats->hit_points < 0)
            destroy_actor(target);
        if (random_below(20) < 2) {
            write_message_line(kick_off_balance);
            actor->stored_moves += actor_minimum_value(actor);
        }
        goto succeeded;
    }

    selected = special_object_lists[
        kick_map[target_row][target_column].objects];
    if (selected == 0)
        goto nothing_to_kick;

    direction = 0;
    clear_screen_entries();
    cursor = selected;
    goto scan_condition;

scan_body:
    if (find_record_by_key_8(cursor->effects, 0x55) == 0 &&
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

    if (direction == 1)
        goto object_selected;
    selected = select_menu_list_record(kick_what, 0);
    if (selected != 0)
        goto object_selected;

nothing_to_kick:
    write_message_line(kick_nothing);

failed:
    return 0;

object_selected:
    play_sound_effect(5);
    write_message_line(kick_object);
    detach_object_chain(selected);
    selected->row = (unsigned char)target_row;
    selected->column = (unsigned char)target_column;
    direction = 0;
    while (position_in_bounds(target_row, target_column) != 0) {
        target_row += kick_row_delta[saved_direction];
        target_column +=
            kick_column_delta[saved_direction];
    }
    create_effect406(actor, selected, target_row, target_column);

    if (random_below(20) < 3) {
        write_message_line(kick_off_balance);
        actor->stored_moves += actor_minimum_value(actor);
    }
    if (random_below(20) < 4) {
        write_message_line(kick_ouch);
        actor->stats->hit_points -= random_below(3);
        if (actor->stats->hit_points < 0) {
            write_message_line(kick_self_death);
            destroy_actor(actor);
            goto action_done;
        }
    }

    selected->quality -= random_below(4);
    if (selected->quality < 0) {
        play_sound_effect(14);
        write_message_line(kick_explodes);
        kick_display_map[selected->row][selected->column]
            .flags |= 1;
        remove_actor_record(selected, (void far *)1L);
        goto succeeded;
    }

    if ((found = find_record_by_key_8(selected->effects, 0x57)) != 0 &&
        random_below(20) < 5) {
        play_sound_effect(9);
        write_message_line(kick_break_lock);
        detach_and_free_object_run(selected, found);
    }
    visit_chained_owner_actions(selected, 0x3ed);

succeeded:
    actor->stored_moves += actor_minimum_value(actor) / 3 + 1;

action_done:
    return 1;
}

#undef action_blocked_message
#undef special_actor_lists
#undef special_object_lists
#undef kick_hero
#undef kick_display_map
#undef kick_map
#undef kick_row_delta
#undef kick_column_delta
