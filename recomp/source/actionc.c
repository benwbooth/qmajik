#include "gstate.h"
/* C cast-spell action recovered from MAJIK.EXE. */

struct cast_record {
    struct cast_record far *next;
    char unused_0004[4];
    unsigned int kind;
    char unused_000a[2];
    unsigned int flags;
};

struct cast_item {
    char unused_0000[0x10];
    unsigned int flags;
    char unused_0012[2];
    struct cast_record far *records;
};

struct cast_stats {
    char unused_0000[0x13];
    unsigned char mana;
};

struct cast_event {
    struct cast_event far *next;
    struct cast_event far *previous;
    int scheduled_at;
    int unused_000a;
    int event_code;
    struct cast_record far *spell;
    char unused_0012[8];
    int level;
};

struct cast_actor {
    char unused_0000[8];
    struct cast_record far *records;
    char unused_000c[8];
    struct cast_stats far *stats;
    char unused_0018[8];
    struct cast_event far *cast_event;
    int action_count;
    unsigned char class_index;
    unsigned char class_group;
    unsigned char level;
    char unused_0029[2];
    unsigned char row;
    unsigned char column;
    unsigned char condition_flags;
    char unused_002e[2];
    unsigned char state_flags;
};

struct cast_class_definition {
    char unused_0000[0x2e];
    unsigned int spell_flags;
    char unused_0030[2];
};

struct cast_class_group {
    struct cast_class_definition far *definitions;
    char unused_0004[8];
};

struct cast_spell_definition {
    unsigned char action_cost;
    unsigned char mana_cost;
    unsigned char required_level;
    char unused_0003[2];
    char far *name;
    char unused_0009[0x18];
};

struct cast_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct cast_cell cast_map_row[50];

struct cast_shared_state {
    char unused_0000[0x108];
    cast_map_row far *map;
    char unused_010c[0x37];
    struct cast_actor far *current_actor;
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
#define cast_current_actor \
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
        cast_class_groups[actor->class_group].definitions;
    class_definition += actor->class_index;
    if ((class_definition->spell_flags & 0x18) == 0) {
        write_message_line(cast_unavailable);
        goto failed;
    }
    if (calculate_cell_value(actor->row, actor->column) <
        100 - evaluate_record_target(actor)) {
        write_message_line(cast_too_dark);
        goto failed;
    }
    if ((actor->condition_flags & 0x10) != 0) {
        write_message_line(cast_words_swim);
        goto failed;
    }
    if (actor == cast_current_actor &&
        (actor->state_flags & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }
    if ((actor->state_flags & 0x80) != 0) {
        write_message_line(cast_blind);
        goto failed;
    }
    if ((actor->state_flags & 0x10) != 0) {
        write_message_line(cast_flying);
        goto failed;
    }
    if (find_record_by_key_8(actor->records, 0x89) != 0) {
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

    if ((class_definition->spell_flags & 0x18) != 0x18 &&
        (((class_definition->spell_flags & 8) != 0 &&
          (selected->flags & 0x40) == 0) ||
         ((class_definition->spell_flags & 0x10) != 0 &&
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

    if ((record = selected->records) != 0) {
        while (record != 0) {
            if ((record->kind & 0x8000) != 0) {
                if (cast_spell_definitions[record->kind & 0x7fff]
                        .required_level >
                    actor->level / 3 + 1) {
                    write_message_line(cast_headache);
                    create_actor_attachment(actor, 0x8073);
                    actor->action_count += minimum_action_value;
                    goto succeeded;
                }
                break;
            }
            record = record->next;
        }
    }

requirement_done:
    clear_screen_entries();
    record = selected->records;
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

    actor->action_count +=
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
    event->scheduled_at = actor->action_count;
    event->event_code = 0x85;
    event->spell = record;
    event->level = cast_level;
    if (actor->cast_event != 0)
        prepend_wide_link(actor->cast_event);
    actor->cast_event = event;

succeeded:
    return 1;
}

#undef action_blocked_message
#undef menu_list_count
#undef minimum_action_value
#undef message_buffer
#undef special_field_lists
#undef cast_current_actor
#undef cast_map
#undef cast_spell_definitions
#undef cast_class_groups
