#include "gstate.h"
/* X examine-map-cell action recovered from MAJIK.EXE. */

/* Record header view of the hunger record (kind 0x59). */
struct examine_status_record {
    struct examine_status_record far *next;     /* +0x00 */
    struct examine_status_record far *previous; /* +0x04 */
    unsigned int kind;          /* +0x08: 0x59 on the hunger record */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int satiation;              /* +0x12: magnitude - hungry when under 100 */
};

/* Item record (recomp/NAMING.md item family). */
struct examine_object {
    struct examine_object far *next;
    struct examine_object far *previous;
    int level;                  /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: bit 0 groups followers, 0x10 inside a container */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    void far *effects;          /* +0x14: the item's effect chain */
};

/* The first two of the sixteen equipment slots; the report strings fix
   the order as right hand then left hand. */
struct examine_equipment {
    struct examine_object far *right_hand;  /* +0x00 */
    struct examine_object far *left_hand;   /* +0x04 */
};

/* Creature record (catalog 3). A tame creature keeps its master's far
   pointer where the flags and tag words normally live. */
struct examine_actor {
    struct examine_actor far *next;         /* +0x00 */
    struct examine_actor far *previous;     /* +0x04 */
    void far *effects;                      /* +0x08: its effect chain */
    struct examine_actor far *owner;        /* +0x0c: master when tame, else null */
    struct examine_actor far *target;       /* +0x10: quarry - what it has fixed on */
    void far *stats;                        /* +0x14 */
    void far *pack;                         /* +0x18: pack chain */
    struct examine_equipment far *equipment; /* +0x1c: equipment-slot pointers */
    void far *pending_cast;                 /* +0x20: spell event being cast (actionc.c) */
    int stored_moves;                       /* +0x24: banked turn credit */
    unsigned char variant;                  /* +0x26 */
    unsigned char kind_index;               /* +0x27 */
    unsigned char level;                    /* +0x28 */
    unsigned char armour;                   /* +0x29 */
    unsigned char shield;                   /* +0x2a */
    unsigned char row;                      /* +0x2b */
    unsigned char column;                   /* +0x2c */
    unsigned char state_flags;              /* +0x2d: 1 hunting, 4 casting, 0x10
                                               confused, 0x20 hidden, 0x40 sees hidden */
    unsigned char glyph;                    /* +0x2e */
    unsigned char temperament;              /* +0x2f */
    unsigned char modes;                    /* +0x30: 0x10 flying, 0x20 levitated,
                                               0x80 blind */
};

/* One 8-byte grid entry (catalog 9). */
struct examine_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct examine_cell examine_map_row[50];

/* Game-state block at DS 4057 (catalog 11). */
struct examine_shared_state {
    char game_state_head[0x108];        /* DGROUP prefix, steps, glyphs, images */
    examine_map_row far *map;           /* +0x108: the 100x50 grid */
    char view_and_event_state[0x37];    /* +0x10c view corner, clock, events,
                                           screen and creature pointers */
    struct examine_actor far *hero;     /* +0x143: the hero pointer (0x4_06B3) */
};

/* 33-byte variant descriptor (catalog 7): only the flag word at +0x1f
   is read here (0x8000: a closed container ends its listing). */
struct examine_descriptor {
    unsigned char dice_and_pointer_fields[0x1d]; /* armour dice, rank/grade,
                                                    enchantment and property pointers */
    unsigned int categories;    /* +0x1d */
    unsigned int flags;         /* +0x1f */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct examine_definition {
    unsigned char undecoded[5];
    struct examine_descriptor far *descriptors; /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
};

/* One 64-byte menu-list entry (nd005+178). */
struct examine_menu_entry {
    unsigned char key;          /* the selection letter */
    char caption[59];           /* the listed text */
    struct examine_object far *record;  /* the listed object */
};

/* Display setup block at 0x51940 (catalog 12); only the video class
   at +0x971 (0x522B1) is read. */
struct examine_menu_screen {
    char setup_head[0x971];     /* line limits, pacing, glyph remap, layers */
    int video_class;            /* 0 CGA mono, 1 EGA/VGA, 2 CGA colour */
};

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
extern unsigned char display_mode;
extern char far shared_message_buffer[];
#define examine_map \
    (*(examine_map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define examine_hero \
    (*(struct examine_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define special_object_lists \
    (*(struct examine_object far * far * far *)&actor_detach_error)
#define special_actor_lists \
    (*(struct examine_actor far * far * far *) \
         (&actor_detach_error + 4U))
#define special_field_lists \
    (*(struct examine_object far * far * far *) \
         (&actor_detach_error + 8U))
#define definition_groups \
    ((struct examine_definition far * far *) \
         (&nd003a + 16765U))
extern struct examine_menu_entry menu_list_entries[];
extern int menu_list_count;
extern unsigned char far nd005;
#define menu_list_entries \
    ((struct examine_menu_entry far *)(&nd005 + 178))
#define menu_list_count (*(int far *)(&nd005 + 3780))
#define menu_list_screen \
    (*(struct examine_menu_screen far *) \
         ((unsigned char far *)&display_mode - 2417U))
#define message_buffer shared_message_buffer

extern int pick_map_target(struct examine_actor far *actor,
                           int far *row, int far *column);
extern int calculate_cell_value(int row, int column);
extern int evaluate_record_target(void far *record);
extern int path_reaches_coordinate(void far *actor, int row, int column);
extern int write_message_line(char far *message);
extern int random_below(int upper);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern char far *describe_related_owner(void far *actor);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *find_record_by_key_8(void far *records, int kind);
#endif
extern int blink_visible_target(struct examine_actor far *actor);
extern long find_visible_actor(int first_row, int first_column, int second_row, int second_column);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern char far *format_item_display_name(void far *item);
#endif
extern int clear_screen_entries(void);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
extern int read_and_echo_key(void);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *select_menu_list_record(char far *prompt, int silent);
#endif
extern int sprintf(char far *destination, char far *format, ...);
extern unsigned int map_cell_glyph(int row, int column);

#ifdef QMAJIK_NATIVE_DATA_C172
#define examine_darkness ((char near *)&nd006 + 1312)
#define examine_cannot_see ((char near *)&nd006 + 1353)
#define examine_blind ((char near *)&nd006 + 1387)
#define examine_colors ((char near *)&nd006 + 1402)
#define examine_actor_prefix ((char near *)&nd006 + 1445)
#define examine_tame ((char near *)&nd006 + 1456)
#define examine_looks ((char near *)&nd006 + 1462)
#define examine_stunned ((char near *)&nd006 + 1472)
#define examine_blinded ((char near *)&nd006 + 1482)
#define examine_paralyzed ((char near *)&nd006 + 1492)
#define examine_confused ((char near *)&nd006 + 1504)
#define examine_levitated ((char near *)&nd006 + 1515)
#define examine_alert ((char near *)&nd006 + 1527)
#define examine_flying ((char near *)&nd006 + 1534)
#define examine_after_you ((char near *)&nd006 + 1549)
#define examine_attacking ((char near *)&nd006 + 1566)
#define examine_wandering ((char near *)&nd006 + 1585)
#define examine_target_visible ((char near *)&nd006 + 1601)
#define examine_target_hidden ((char near *)&nd006 + 1624)
#define examine_casting ((char near *)&nd006 + 1649)
#define examine_sleepy ((char near *)&nd006 + 1663)
#define examine_holding ((char near *)&nd006 + 1676)
#define examine_right_hand ((char near *)&nd006 + 1685)
#define examine_left_hand ((char near *)&nd006 + 1704)
#define examine_hungry ((char near *)&nd006 + 1722)
#define examine_items_key ((char near *)&nd006 + 1735)
#define examine_items_prompt ((char near *)&nd006 + 1764)
#define examine_one_item ((char near *)&nd006 + 1787)
#define examine_cloud ((char near *)&nd006 + 1799)
#define examine_pool ((char near *)&nd006 + 1815)
#define examine_floor ((char near *)&nd006 + 1830)
#define examine_wall ((char near *)&nd006 + 1848)
#else
static char examine_darkness[] =
    "you peer into the darkness, to no avail!";
static char examine_cannot_see[] = "you can't see that spot very well";
static char examine_blind[] = "you are blind!";
static char examine_colors[] =
    "you gaze at the pretty colors for a while!";
static char examine_actor_prefix[] = "you see a ";
static char examine_tame[] = "tame ";
static char examine_looks[] = "it looks ";
static char examine_stunned[] = "stunned! ";
static char examine_blinded[] = "blinded! ";
static char examine_paralyzed[] = "paralyzed! ";
static char examine_confused[] = "confused! ";
static char examine_levitated[] = "levitated! ";
static char examine_alert[] = "alert!";
static char examine_flying[] = " it is flying!";
static char examine_after_you[] = "it is after you!";
static char examine_attacking[] = "it is attacking a ";
static char examine_wandering[] = "it is wandering";
static char examine_target_visible[] = "it can see its target!";
static char examine_target_hidden[] = "it can't see its target!";
static char examine_casting[] = "it is casting";
static char examine_sleepy[] = "it is sleepy";
static char examine_holding[] = "it has a";
static char examine_right_hand[] = " in its right hand";
static char examine_left_hand[] = " in its left hand";
static char examine_hungry[] = "it is hungry";
static char examine_items_key[] = "hit any key to see the items";
static char examine_items_prompt[] = "you see the following:";
static char examine_one_item[] = "you see a%s";
static char examine_cloud[] = "you see a cloud";
static char examine_pool[] = "you see a pool";
static char examine_floor[] = "you see the floor";
static char examine_wall[] = "you see a forbidding stone wall";
#endif

/* The 'x' command: examine a picked square. Needs light, a clear line
   of sight and eyesight; a confused examiner just gazes at the pretty
   colors. A creature there (if not hidden, or the examiner sees the
   hidden) is described: tameness, conditions (stunned 0x4a, paralyzed
   0x4b, confused 0x89 records; blind/levitated/flying mode bits),
   what it hunts, what its hands hold, hunger (kind 0x59 under 100).
   The square's visible items are then listed (a closed container's
   contents stay unlisted), and failing all else a cloud (0x46), pool
   (0x429), rubble-floor glyph or wall glyph is reported. */
int action_x(struct examine_actor far *actor)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    int target_glyph;               /* assigned, never read - recovered as-is */
    struct examine_actor far *target;
    struct examine_status_record far *status;
    struct examine_object far *head;
    struct examine_object far *cursor;
    struct examine_descriptor far *descriptor;
    struct examine_definition far *definition;
    register int object_count;      /* the hidden bit, the item count, then the glyph */
    register int found_condition;

    row_pointer = &row;
    column_pointer = &column;
    if (pick_map_target(actor, row_pointer, column_pointer) == 0)
        goto failed;
    if (calculate_cell_value(*row_pointer, *column_pointer) <=
        100 - evaluate_record_target(actor)) {
        write_message_line(examine_darkness);
        goto failed;
    }
    if (path_reaches_coordinate(actor, *row_pointer,
                                *column_pointer) == 0) {
        write_message_line(examine_cannot_see);
        goto failed;
    }
    if ((actor->modes & 0x80) != 0) {
        write_message_line(examine_blind);
failed:
        return 0;
    }
    if ((actor->state_flags & 0x10) != 0) {
        write_message_line(examine_colors);
        actor->stored_moves += random_below(15);
        goto succeeded;
    }

    ++actor->stored_moves;
    target = special_actor_lists[
        examine_map[*row_pointer][*column_pointer].actors];
    if (target != 0) {
        if ((object_count = target->state_flags & 0x20) == 0 ||
            (object_count &&
             (actor->state_flags & 0x40) != 0)) {
        strcpy(message_buffer, examine_actor_prefix);
        if (target->owner != 0)
            strcat(message_buffer, examine_tame);
        strcat(message_buffer, describe_related_owner(target));
        write_message_line(message_buffer);
        target_glyph = target->glyph;

        if ((target->state_flags & 1) != 0) {
            found_condition = 0;
            strcpy(message_buffer, examine_looks);
            if (find_record_by_key_8(target->effects, 0x4a) != 0) {
                strcat(message_buffer, examine_stunned);
                found_condition = 1;
            }
            if ((target->modes & 0x80) != 0) {
                strcat(message_buffer, examine_blinded);
                found_condition = 1;
            }
            if (find_record_by_key_8(target->effects, 0x4b) != 0) {
                strcat(message_buffer, examine_paralyzed);
                found_condition = 1;
            }
            if (find_record_by_key_8(target->effects, 0x89) != 0) {
                strcat(message_buffer, examine_confused);
                found_condition = 1;
            }
            if ((target->modes & 0x20) != 0) {
                strcat(message_buffer, examine_levitated);
                found_condition = 1;
            }
            if (found_condition == 0)
                strcat(message_buffer, examine_alert);
            if ((target->modes & 0x10) != 0)
                strcat(message_buffer, examine_flying);
            write_message_line(message_buffer);

            if (target->target == examine_hero) {
                write_message_line(examine_after_you);
            } else if (target->target != 0) {
                strcpy(message_buffer, examine_attacking);
                strcat(message_buffer, describe_related_owner(target->target));
                write_message_line(message_buffer);
                blink_visible_target(target);
            } else if (target != examine_hero) {
                write_message_line(examine_wandering);
            }
            if (target->target != 0) {
                if (find_visible_actor(target->row, target->column,
                                       target->target->row,
                                       target->target->column) != 0)
                    write_message_line(examine_target_visible);
                else
                    write_message_line(examine_target_hidden);
            }
        } else if ((target->state_flags & 4) != 0) {
            write_message_line(examine_casting);
        } else {
            write_message_line(examine_sleepy);
        }

        if (target->equipment != 0) {
            if (target->equipment->right_hand != 0) {
                strcpy(message_buffer, examine_holding);
                strcat(message_buffer,
                            format_item_display_name(
                                target->equipment->right_hand));
                strcat(message_buffer, examine_right_hand);
                write_message_line(message_buffer);
            }
            if (target->equipment->left_hand != 0 &&
                target->equipment->left_hand !=
                    target->equipment->right_hand) {
                strcpy(message_buffer, examine_holding);
                strcat(message_buffer,
                            format_item_display_name(
                                target->equipment->left_hand));
                strcat(message_buffer, examine_left_hand);
                write_message_line(message_buffer);
            }
        }
        if ((status = find_record_by_key_8(
                 target->effects, 0x59)) != 0 &&
            status->satiation < 100)
            write_message_line(examine_hungry);
        }
    }

    head = special_object_lists[
        examine_map[*row_pointer][*column_pointer].objects];
    clear_screen_entries();
    object_count = 0;
    cursor = head;
    goto scan_condition;

scan_body:
    definition = &definition_groups[cursor->item_class][cursor->kind];
    descriptor = &definition->descriptors[cursor->variant];
    if (find_record_by_key_8(cursor->effects, 0x55) != 0) {
        if ((descriptor->flags & 0x8000) != 0) {
            while (cursor != 0) {
                if (cursor->next != 0 &&
                    (cursor->next->flags & 0x10) == 0)
                    break;
                while (cursor != 0 &&
                       (cursor->flags & 1) != 0)
                    cursor = cursor->next;
                if (cursor != 0)
                    cursor = cursor->next;
            }
        }
        while (cursor != 0 && (cursor->flags & 1) != 0)
            cursor = cursor->next;
    } else {
        add_text_list_entry(cursor, 0);
        ++object_count;
        definition = &definition_groups[cursor->item_class][cursor->kind];
        descriptor = &definition->descriptors[cursor->variant];
        if ((descriptor->flags & 0x8000) != 0 &&
            find_record_by_key_8(cursor->effects, 0x54) != 0) {
            while (cursor != 0) {
                if (cursor->next != 0 &&
                    (cursor->next->flags & 0x10) == 0)
                    break;
                while (cursor != 0 &&
                       (cursor->flags & 1) != 0)
                    cursor = cursor->next;
                if (cursor != 0)
                    cursor = cursor->next;
            }
        }
        while (cursor != 0 && (cursor->flags & 1) != 0)
            cursor = cursor->next;
    }
    if (cursor != 0)
        cursor = cursor->next;

scan_condition:
    if (cursor != 0)
        goto scan_body;

    if (target != 0 && menu_list_count != 0 &&
        menu_list_screen.video_class == 2) {
        write_message_line(examine_items_key);
        read_and_echo_key();
    }
    if (menu_list_count > 1) {
        head = select_menu_list_record(examine_items_prompt, 1);
        goto succeeded;
    }
    if (menu_list_count == 1) {
        sprintf(message_buffer, examine_one_item,
                       format_item_display_name(
                           menu_list_entries[0].record));
        write_message_line(message_buffer);
        goto succeeded;
    }
    if (find_record_by_key_8(
            special_field_lists[
                examine_map[*row_pointer][*column_pointer].fields],
            0x46) != 0) {
        write_message_line(examine_cloud);
        goto succeeded;
    }
    if (find_record_by_key_8(
            special_field_lists[
                examine_map[*row_pointer][*column_pointer].fields],
            0x429) != 0) {
        write_message_line(examine_pool);
        goto succeeded;
    }
    object_count = map_cell_glyph(*row_pointer, *column_pointer);
    if ((object_count &= 0xff) == 0xfa || object_count == 0xf2 ||
        object_count == 0xf3 || object_count == 0xf4 ||
        object_count == 0xf5)
        write_message_line(examine_floor);
    else if (object_count == 0xdb)
        write_message_line(examine_wall);

succeeded:
    return 1;
}

#undef menu_list_entries
#undef menu_list_count
#undef message_buffer
#undef menu_list_screen
#undef definition_groups
#undef special_field_lists
#undef special_actor_lists
#undef special_object_lists
#undef examine_hero
#undef examine_map
