#include "gstate.h"
/* C cast-spell action recovered from MAJIK.EXE. */

/* Record header view of a spellbook page's effects: a kind word with
   the top bit set indexes the spell table with its low fifteen bits. */
struct cast_record {
    struct cast_record far *next;
    struct cast_record far *previous;   /* +0x04 */
    unsigned int kind;          /* +0x08: 0x8000 | spell number on a spell record */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c: bit 0 groups followers */
};

/* Item record for the spellbook (recomp/NAMING.md item family). */
struct cast_item {
    struct cast_item far *next;
    struct cast_item far *previous;
    int level;                  /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: bits 0x40/0x80 mark which casting
                                   tradition can read the book */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct cast_record far *effects;    /* +0x14: the book's page/spell records */
};

/* Stats block at creature+0x14 (catalog 4). */
struct cast_stats {
    unsigned char stat_copy[6]; /* +0x00: working copies of the six stats */
    unsigned char strength;     /* +0x06 */
    unsigned char dexterity;    /* +0x07 */
    unsigned char constitution; /* +0x08 */
    unsigned char intelligence; /* +0x09 */
    unsigned char wisdom;       /* +0x0a */
    unsigned char charisma;     /* +0x0b */
    unsigned char to_hit;       /* +0x0c */
    unsigned char to_damage;    /* +0x0d */
    int maximum_hit_points;     /* +0x0e */
    int hit_points;             /* +0x10 */
    unsigned char morale;       /* +0x12 */
    unsigned char mana;         /* +0x13: casting pays from here */
};

/* Pool record reused as the pending-cast event: the kind slot holds
   the completion time and the tag/strength slots the spell pointer. */
struct cast_event {
    struct cast_event far *next;
    struct cast_event far *previous;
    int scheduled_at;           /* +0x08: banked-move total the cast completes at */
    int handler;                /* +0x0a */
    int event_code;             /* +0x0c: 0x85 - spell completion */
    struct cast_record far *spell;  /* +0x0e: the chosen spell record */
    int magnitude;              /* +0x12 */
    void far *contents;         /* +0x14 */
    int spare_word;             /* +0x18: no reader found */
    int level;                  /* +0x1a: the level it will be cast at */
};

/* Creature record (catalog 3). */
struct cast_actor {
    struct cast_actor far *next;        /* +0x00 */
    struct cast_actor far *previous;    /* +0x04 */
    struct cast_record far *effects;    /* +0x08: its effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    struct cast_stats far *stats;       /* +0x14 */
    void far *pack;                     /* +0x18: pack chain */
    void far *hands;                    /* +0x1c: equipment-slot pointers */
    struct cast_event far *pending_cast; /* +0x20: the spell event being cast */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: which variant template (the class) */
    unsigned char kind_index;           /* +0x27: creature kind */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 0x10 confused */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: bit 4 blocks actions, 0x10
                                           flying, 0x80 blind */
};

/* Fifty-byte creature template (catalog 5): the traits word at +0x2e
   gates spellcasting. */
struct cast_class_definition {
    char template_head[0x2e];   /* numbers, dice, glyph, stats, grants */
    unsigned int traits;        /* +0x2e: bits 8 and 0x10 name the two casting
                                   traditions the class can use */
    unsigned int template_flags; /* +0x30 */
};

/* Twelve-byte creature-kind entry (catalog 5): opens with the far
   pointer to the kind's variant templates. */
struct cast_class_group {
    struct cast_class_definition far *definitions;  /* +0x00 */
    int count;                  /* +0x04: how many templates */
    char undecoded[6];          /* +0x06 */
};

/* 33-byte master-variant entry (catalog 7) read as a spell: costs,
   the level it asks for, and the name shown when casting begins. */
struct cast_spell_definition {
    unsigned char action_cost;  /* +0x00: moves the cast takes */
    unsigned char mana_cost;    /* +0x01 */
    unsigned char required_level; /* +0x02: in spell levels (3 hero levels each) */
    char undecoded[2];          /* +0x03 */
    char far *name;             /* +0x05: the spell's name */
    char effect_fields[0x18];   /* +0x09: the entry's expiry/handler words */
};

/* One 8-byte grid entry (catalog 9). */
struct cast_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct cast_cell cast_map_row[50];

/* Game-state block at DS 4057 (catalog 11). */
struct cast_shared_state {
    char game_state_head[0x108];        /* DGROUP prefix, steps, glyphs, images */
    cast_map_row far *map;              /* +0x108: the 100x50 grid */
    char view_and_event_state[0x37];    /* +0x10c view corner, clock, events,
                                           screen and creature pointers */
    struct cast_actor far *hero;        /* +0x143: the hero pointer (0x4_06B3) */
};

extern unsigned char nd004;
#define name_group_table_base ((unsigned char far *)&nd004 + 0x3144)
extern unsigned char type_data_tail;
extern unsigned char actor_detach_error;
extern char far shared_message_buffer[];
#define cast_class_groups \
    ((struct cast_class_group far *)name_group_table_base)
#define cast_spell_definitions \
    ((struct cast_spell_definition far *) \
         (&type_data_tail - 4257U))
#define cast_map \
    (*(cast_map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define cast_hero \
    (*(struct cast_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define special_field_lists \
    (*(struct cast_record far * far * far *) \
         (&actor_detach_error + 8U))
extern int menu_list_count;
extern char far *action_blocked_message;
extern unsigned char far nd005;
#define menu_list_count (*(int far *)(&nd005 + 3780))
#define action_blocked_message (*(char far * far *)(&nd005 + 20))
#define message_buffer shared_message_buffer
#define minimum_action_value \
    (*(unsigned char far *)(&type_data_tail - 462U))

extern int write_message_line(char far *message);
extern int calculate_cell_value(int row, int column);
extern int evaluate_record_target(void far *record);
extern void far *find_record_by_key_8(void far *records, int kind);
extern int clear_screen_entries(void);
#ifdef QMAJIK_CAST_SELECTION_TRANSLATION_UNIT
#define select_special_item(actor)                                      \
    ((struct cast_item far *)select_special_item(                       \
        (struct item_holder far *)(actor)))
#define select_flagged_node(item)                                       \
    ((struct cast_item far *)select_flagged_node(                       \
        (struct flagged_node far *)(item)))
#else
extern struct cast_item far *select_special_item(
    struct cast_actor far *actor);
#endif
extern void far *select_menu_list_record(char far *prompt, int silent);
#ifndef QMAJIK_CAST_SELECTION_TRANSLATION_UNIT
extern struct cast_item far *select_flagged_node(
    struct cast_item far *item);
#endif
extern int create_actor_attachment(struct cast_actor far *actor,
                                   int selector);
extern int add_text_list_entry(void far *object, char far *suffix);
extern struct cast_record far *select_actor_from_menu(
    char far *prompt, int show_details);
extern int sprintf(char far *destination, char far *format, ...);
extern char far *read_text_input(char far *text);
extern int atol(char far *text);
extern int select_record_mode(void far *record, int mode);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern int play_sound_effect(int effect);
extern struct cast_event far *allocate_event_record(void);
extern int prepend_wide_link(void far *record);

#ifdef QMAJIK_NATIVE_DATA_C172
#define default_spellcast_option \
    (*(int near *)((unsigned char near *)&nd006 + 0))
#define cast_unavailable ((char near *)&nd006 + 2)
#define cast_too_dark ((char near *)&nd006 + 21)
#define cast_words_swim ((char near *)&nd006 + 53)
#define cast_blind ((char near *)&nd006 + 87)
#define cast_flying ((char near *)&nd006 + 119)
#define cast_confused ((char near *)&nd006 + 151)
#define cast_no_book ((char near *)&nd006 + 173)
#define cast_which_book ((char near *)&nd006 + 194)
#define cast_none ((char near *)&nd006 + 206)
#define cast_cannot_read ((char near *)&nd006 + 211)
#define cast_no_pages ((char near *)&nd006 + 238)
#define cast_which_page ((char near *)&nd006 + 261)
#define cast_headache ((char near *)&nd006 + 273)
#define cast_which_spell ((char near *)&nd006 + 302)
#define cast_level_prompt ((char near *)&nd006 + 315)
#define cast_level_too_high ((char near *)&nd006 + 345)
#define cast_aborted ((char near *)&nd006 + 370)
#define cast_not_enough_mana ((char near *)&nd006 + 378)
#define cast_silence ((char near *)&nd006 + 395)
#define cast_begin ((char near *)&nd006 + 441)
#else
int default_spellcast_option = 0;
static char cast_unavailable[] = "can't cast spells!";
static char cast_too_dark[] = "too dark to read the spellbook!";
static char cast_words_swim[] = "the words swim around on the page";
static char cast_blind[] = "can't cast a spell while blind!";
static char cast_flying[] = "can't cast a spell while flying";
static char cast_confused[] = "too confused to cast!";
static char cast_no_book[] = "no spellbook in pack";
static char cast_which_book[] = "which book?";
static char cast_none[] = "none";
static char cast_cannot_read[] = "can't read this spellbook!";
static char cast_no_pages[] = "no pages in spellbook!";
static char cast_which_page[] = "which page?";
static char cast_headache[] = "the effort causes a headache";
static char cast_which_spell[] = "which spell?";
static char cast_level_prompt[] = "Cast at what level? [%d - %d]";
static char cast_level_too_high[] = "level must be 30 or less";
static char cast_aborted[] = "aborted";
static char cast_not_enough_mana[] = "not enough mana!";
static char cast_silence[] =
    "no spell can be cast in the profound silence!";
static char cast_begin[] = "begin casting";
#endif

/* The 'c' command: cast from a spellbook. The class template's traits
   word must allow casting; light, sight, calm (no kind-0x89 confusion)
   and freedom from mode bits 4/0x10/0x80 are all required. The caster
   picks a book from the pack (its flags 0x40/0x80 must suit the class
   tradition), then a page, then a spell record (kind 0x8000|n indexes
   the 33-byte spell table). A page above the caster's spell level (one
   per three hero levels) only causes a headache (master-variant 0x73).
   Casting pays the spell's move and mana costs -- a kind-0x98 muffling
   field on the square silences it -- and queues a kind-0x85 completion
   event holding the spell and the chosen level. */
int action_c(struct cast_actor far *actor)
{
    struct cast_item far *selected;
    struct cast_record far *record;
    int minimum_level;
    struct cast_event far *event;
    struct cast_class_definition far *class_definition;
    register int cast_level;
    register int actor_level;

    class_definition =
        cast_class_groups[actor->kind_index].definitions;
    class_definition += actor->variant;
    if ((class_definition->traits & 0x18) == 0) {
        write_message_line(cast_unavailable);
        goto failed;
    }
    if (calculate_cell_value(actor->row, actor->column) <
        100 - evaluate_record_target(actor)) {
        write_message_line(cast_too_dark);
        goto failed;
    }
    if ((actor->state_flags & 0x10) != 0) {
        write_message_line(cast_words_swim);
        goto failed;
    }
    if (actor == cast_hero &&
        (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }
    if ((actor->modes & 0x80) != 0) {
        write_message_line(cast_blind);
        goto failed;
    }
    if ((actor->modes & 0x10) != 0) {
        write_message_line(cast_flying);
        goto failed;
    }
    if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        write_message_line(cast_confused);
        goto failed;
    }

    clear_screen_entries();
    selected = select_special_item(actor);
    if (menu_list_count == 0) {
        write_message_line(cast_no_book);
        goto failed;
    }
    if (menu_list_count > 1)
        selected = select_menu_list_record(cast_which_book, 0);
    if (selected == 0)
        goto none_selected;

    if ((class_definition->traits & 0x18) != 0x18 &&
        (((class_definition->traits & 8) != 0 &&
          (selected->flags & 0x40) == 0) ||
         ((class_definition->traits & 0x10) != 0 &&
          (selected->flags & 0x80) == 0))) {
        write_message_line(cast_cannot_read);
        goto failed;
    }

    clear_screen_entries();
    selected = select_flagged_node(selected);
    if (menu_list_count == 0) {
        write_message_line(cast_no_pages);
        goto failed;
    }
    if (menu_list_count > 1)
        selected = select_menu_list_record(cast_which_page, 0);
    if (selected == 0)
        goto none_selected;

    if ((record = selected->effects) != 0) {
        while (record != 0) {
            if ((record->kind & 0x8000) != 0) {
                if (cast_spell_definitions[record->kind & 0x7fff]
                        .required_level >
                    actor->level / 3 + 1) {
                    write_message_line(cast_headache);
                    create_actor_attachment(actor, 0x8073);
                    actor->stored_moves += minimum_action_value;
                    goto succeeded;
                }
                break;
            }
            record = record->next;
        }
    }

requirement_done:
    clear_screen_entries();
    record = selected->effects;
    goto list_condition;

list_body:
    if ((record->kind & 0x8000) != 0)
        add_text_list_entry(record, 0);
    while ((record->flags & 1) != 0)
        record = record->next;
    if (record != 0)
        record = record->next;

list_condition:
    if (record != 0)
        goto list_body;

    record = select_actor_from_menu(cast_which_spell, 1);
    if (record != 0)
        goto spell_selected;

none_selected:
    write_message_line(cast_none);
    goto failed;

spell_selected:
    if (default_spellcast_option == 0)
        goto default_level;

    minimum_level =
        (cast_spell_definitions[record->kind & 0x7fff]
             .required_level -
         1) *
            3 +
        1;
    actor_level = actor->level;
    sprintf(message_buffer, cast_level_prompt,
                   minimum_level, actor_level);
    write_message_line(message_buffer);
    read_text_input(message_buffer);
    if (message_buffer[0] == '\0')
        cast_level = actor_level;
    else
        cast_level = atol(message_buffer);
    if (cast_level < 1 || cast_level > 30) {
        if (cast_level > 30)
            write_message_line(cast_level_too_high);
        else
            write_message_line(cast_aborted);
        goto failed;
    }
    goto level_ready;

failed:
    return 0;

default_level:
    cast_level = actor->level;

level_ready:

    actor->stored_moves +=
        cast_spell_definitions[record->kind & 0x7fff].action_cost;
    if (actor->stats->mana <
        cast_spell_definitions[record->kind & 0x7fff].mana_cost) {
        write_message_line(cast_not_enough_mana);
        goto succeeded;
    }
    actor->stats->mana -=
        cast_spell_definitions[record->kind & 0x7fff].mana_cost;

    if (find_record_by_key_8(
            special_field_lists[
                cast_map[actor->row][actor->column].fields],
            0x98) != 0) {
        write_message_line(cast_silence);
        goto succeeded;
    }

    select_record_mode(actor, 4);
    strcpy(message_buffer, cast_begin);
    strcat(message_buffer,
                cast_spell_definitions[record->kind & 0x7fff].name);
    write_message_line(message_buffer);
    play_sound_effect(7);
    event = allocate_event_record();
    event->scheduled_at = actor->stored_moves;
    event->event_code = 0x85;
    event->spell = record;
    event->level = cast_level;
    if (actor->pending_cast != 0)
        prepend_wide_link(actor->pending_cast);
    actor->pending_cast = event;

succeeded:
    return 1;
}

#undef action_blocked_message
#undef menu_list_count
#undef minimum_action_value
#undef message_buffer
#undef special_field_lists
#undef cast_hero
#undef cast_map
#undef cast_spell_definitions
#undef cast_class_groups
