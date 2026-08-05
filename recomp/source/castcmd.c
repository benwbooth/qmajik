#include "gstate.h"
#include "effects.h"
/* Spell-casting command. Recovered from MAJIK.EXE. */

enum spell_cast_layout {
    SPELL_CAST_CLASS_GROUPS_DATA_OFFSET = 12612,
    SPELL_CAST_MENU_COUNT_DATA_OFFSET = 3780
};

#define SPELL_CAST_FIELD_LIST_POINTER_OFFSET 8U
#define SPELL_CAST_MINIMUM_ACTION_BACK_OFFSET 462U

enum spell_cast_message_offset {
    SPELL_CAST_ACTION_BLOCKED_MENU_OFFSET = 20,
    SPELL_CAST_UNAVAILABLE_TEXT_OFFSET = 2,
    SPELL_CAST_DARK_TEXT_OFFSET = 21,
    SPELL_CAST_SWIMMING_WORDS_TEXT_OFFSET = 53,
    SPELL_CAST_BLIND_TEXT_OFFSET = 87,
    SPELL_CAST_FLYING_TEXT_OFFSET = 119,
    SPELL_CAST_CONFUSED_TEXT_OFFSET = 151,
    SPELL_CAST_NO_BOOK_TEXT_OFFSET = 173,
    SPELL_CAST_BOOK_PROMPT_OFFSET = 194,
    SPELL_CAST_NONE_TEXT_OFFSET = 206,
    SPELL_CAST_UNREADABLE_BOOK_TEXT_OFFSET = 211,
    SPELL_CAST_NO_PAGES_TEXT_OFFSET = 238,
    SPELL_CAST_PAGE_PROMPT_OFFSET = 261,
    SPELL_CAST_HEADACHE_TEXT_OFFSET = 273,
    SPELL_CAST_SPELL_PROMPT_OFFSET = 302,
    SPELL_CAST_LEVEL_PROMPT_OFFSET = 315,
    SPELL_CAST_LEVEL_LIMIT_TEXT_OFFSET = 345,
    SPELL_CAST_ABORTED_TEXT_OFFSET = 370,
    SPELL_CAST_MANA_TEXT_OFFSET = 378,
    SPELL_CAST_SILENCE_TEXT_OFFSET = 395,
    SPELL_CAST_BEGIN_TEXT_OFFSET = 441
};

enum spell_cast_rule {
    SPELL_CAST_LIGHT_ROLL_FACES = 100,
    SPELL_CAST_HERO_LEVELS_PER_SPELL_LEVEL = 3,
    SPELL_CAST_LEVEL_BASE = 1,
    SPELL_CAST_MAXIMUM_LEVEL = 30,
    SPELL_CAST_HEADACHE_VARIANT_INDEX = 115,
    SPELL_CAST_COMPLETION_EVENT = 133
};

#define SPELL_CAST_ANY_TRADITION_MASK 0x0018U
#define SPELL_CAST_FIRST_TRADITION_MASK 0x0008U
#define SPELL_CAST_SECOND_TRADITION_MASK 0x0010U
#define SPELL_CAST_FIRST_BOOK_FLAG 0x0040U

/* Pool record reused as the pending-cast event: the kind slot holds
   the completion time and the tag/strength slots the spell pointer. */
struct cast_event {
    struct cast_event far *next;
    struct cast_event far *previous;
    int scheduled_at;           /* +0x08: banked-move total the cast completes at */
    int handler;                /* +0x0a */
    int event_code;             /* +0x0c: 0x85 - spell completion */
    qmajik_pool_record far *spell;  /* +0x0e: the chosen spell record */
    int magnitude;              /* +0x12 */
    void far *contents;         /* +0x14 */
    int event_state_word;       /* +0x18: pending-cast event extension word */
    int level;                  /* +0x1a: the level it will be cast at */
};

extern unsigned char bestiary_data;
#define name_group_table_base \
    ((unsigned char far *)&bestiary_data + \
     SPELL_CAST_CLASS_GROUPS_DATA_OFFSET)
extern unsigned char master_variant_table_end;
extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define cast_class_groups \
    ((qmajik_actor_kind far *)name_group_table_base)
#define cast_spell_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define cast_map \
    (*(qmajik_index_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define cast_hero \
    (*(qmajik_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define special_field_lists \
    (*(qmajik_pool_record far * far * far *) \
         (&floor_list_table + SPELL_CAST_FIELD_LIST_POINTER_OFFSET))
#define SPELL_ACTION_COST(definition) ((definition)->definition_parameters[0])
#define SPELL_MANA_COST(definition) ((definition)->definition_parameters[1])
#define SPELL_REQUIRED_LEVEL(definition) ((definition)->definition_parameters[2])
extern int menu_list_count;
extern char far *action_blocked_message;
extern unsigned char far menu_display_data;
#define menu_list_count \
    (*(int far *)(&menu_display_data + SPELL_CAST_MENU_COUNT_DATA_OFFSET))
#define action_blocked_message \
    (*(char far * far *)(&menu_display_data + \
                         SPELL_CAST_ACTION_BLOCKED_MENU_OFFSET))
#define message_buffer shared_message_buffer
#define minimum_action_value \
    (*(unsigned char far *)(&master_variant_table_end - \
                            SPELL_CAST_MINIMUM_ACTION_BACK_OFFSET))

extern int write_message_line(char far *message);
extern int noticing_roll(int row, int column);
extern int effective_seeing(void far *record);
extern void far *find_record_by_kind(void far *records, int kind);
extern int clear_screen_entries(void);
#ifdef QMAJIK_CAST_SELECTION_TRANSLATION_UNIT
#define list_pack_spellbooks(actor)                                      \
    ((qmajik_item far *)list_pack_spellbooks(                            \
        (struct item_holder far *)(actor)))
#define list_spellbook_pages(item)                                       \
    ((qmajik_item far *)list_spellbook_pages(                            \
        (struct flagged_node far *)(item)))
#else
extern qmajik_item far *list_pack_spellbooks(qmajik_actor far *actor);
#endif
extern void far *select_menu_list_record(char far *prompt, int silent);
#ifndef QMAJIK_CAST_SELECTION_TRANSLATION_UNIT
extern qmajik_item far *list_spellbook_pages(qmajik_item far *item);
#endif
extern int create_actor_attachment(qmajik_actor far *actor,
                                   int selector);
extern int add_text_list_entry(void far *object, char far *suffix);
extern qmajik_pool_record far *select_ability_from_menu(
    char far *prompt, int show_details);
extern int sprintf(char far *destination, char far *format, ...);
extern char far *read_text_input(char far *text);
extern int atol(char far *text);
extern int set_record_state(void far *record, int mode);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern int play_sound_effect(qmajik_sound_effect effect);
extern struct cast_event far *allocate_event_record(void);
extern int free_event(void far *record);

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define default_spellcast_option \
    (*(int near *)((unsigned char near *)&command_message_data + 0))
#define cast_unavailable \
    ((char near *)&command_message_data + \
     SPELL_CAST_UNAVAILABLE_TEXT_OFFSET)
#define cast_too_dark \
    ((char near *)&command_message_data + SPELL_CAST_DARK_TEXT_OFFSET)
#define cast_words_swim \
    ((char near *)&command_message_data + \
     SPELL_CAST_SWIMMING_WORDS_TEXT_OFFSET)
#define cast_blind \
    ((char near *)&command_message_data + SPELL_CAST_BLIND_TEXT_OFFSET)
#define cast_flying \
    ((char near *)&command_message_data + SPELL_CAST_FLYING_TEXT_OFFSET)
#define cast_confused \
    ((char near *)&command_message_data + SPELL_CAST_CONFUSED_TEXT_OFFSET)
#define cast_no_book \
    ((char near *)&command_message_data + SPELL_CAST_NO_BOOK_TEXT_OFFSET)
#define cast_which_book \
    ((char near *)&command_message_data + SPELL_CAST_BOOK_PROMPT_OFFSET)
#define cast_none \
    ((char near *)&command_message_data + SPELL_CAST_NONE_TEXT_OFFSET)
#define cast_cannot_read \
    ((char near *)&command_message_data + \
     SPELL_CAST_UNREADABLE_BOOK_TEXT_OFFSET)
#define cast_no_pages \
    ((char near *)&command_message_data + SPELL_CAST_NO_PAGES_TEXT_OFFSET)
#define cast_which_page \
    ((char near *)&command_message_data + SPELL_CAST_PAGE_PROMPT_OFFSET)
#define cast_headache \
    ((char near *)&command_message_data + SPELL_CAST_HEADACHE_TEXT_OFFSET)
#define cast_which_spell \
    ((char near *)&command_message_data + SPELL_CAST_SPELL_PROMPT_OFFSET)
#define cast_level_prompt \
    ((char near *)&command_message_data + SPELL_CAST_LEVEL_PROMPT_OFFSET)
#define cast_level_too_high \
    ((char near *)&command_message_data + SPELL_CAST_LEVEL_LIMIT_TEXT_OFFSET)
#define cast_aborted \
    ((char near *)&command_message_data + SPELL_CAST_ABORTED_TEXT_OFFSET)
#define cast_not_enough_mana \
    ((char near *)&command_message_data + SPELL_CAST_MANA_TEXT_OFFSET)
#define cast_silence \
    ((char near *)&command_message_data + SPELL_CAST_SILENCE_TEXT_OFFSET)
#define cast_begin \
    ((char near *)&command_message_data + SPELL_CAST_BEGIN_TEXT_OFFSET)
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
int cast_spell(qmajik_actor far *actor)
{
    qmajik_item far *selected_book_or_page;
    qmajik_pool_record far *spell_record;
    int minimum_level;
    struct cast_event far *pending_event;
    qmajik_actor_template far *class_definition;
    register int cast_level;
    register int actor_level;

    class_definition =
        cast_class_groups[actor->kind_index].variants;
    class_definition += actor->variant;
    if ((class_definition->traits & SPELL_CAST_ANY_TRADITION_MASK) == 0) {
        write_message_line(cast_unavailable);
        goto failed;
    }
    if (noticing_roll(actor->row, actor->column) <
        SPELL_CAST_LIGHT_ROLL_FACES - effective_seeing(actor)) {
        write_message_line(cast_too_dark);
        goto failed;
    }
    if ((actor->state_flags & QMAJIK_CREATURE_CONFUSED) != 0) {
        write_message_line(cast_words_swim);
        goto failed;
    }
    if (actor == cast_hero &&
        (actor->modes & QMAJIK_CREATURE_CASTING) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0) {
        write_message_line(cast_blind);
        goto failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(cast_flying);
        goto failed;
    }
    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(cast_confused);
        goto failed;
    }

    clear_screen_entries();
    selected_book_or_page = list_pack_spellbooks(actor);
    if (menu_list_count == 0) {
        write_message_line(cast_no_book);
        goto failed;
    }
    if (menu_list_count > 1)
        selected_book_or_page =
            select_menu_list_record(cast_which_book, 0);
    if (selected_book_or_page == 0)
        goto none_selected;

    if ((class_definition->traits & SPELL_CAST_ANY_TRADITION_MASK) !=
            SPELL_CAST_ANY_TRADITION_MASK &&
        (((class_definition->traits & SPELL_CAST_FIRST_TRADITION_MASK) != 0 &&
          (selected_book_or_page->flags & SPELL_CAST_FIRST_BOOK_FLAG) == 0) ||
         ((class_definition->traits & SPELL_CAST_SECOND_TRADITION_MASK) != 0 &&
          (selected_book_or_page->flags &
           QMAJIK_ITEM_BOOK_TRADITION_TWO) == 0))) {
        write_message_line(cast_cannot_read);
        goto failed;
    }

    clear_screen_entries();
    selected_book_or_page = list_spellbook_pages(selected_book_or_page);
    if (menu_list_count == 0) {
        write_message_line(cast_no_pages);
        goto failed;
    }
    if (menu_list_count > 1)
        selected_book_or_page =
            select_menu_list_record(cast_which_page, 0);
    if (selected_book_or_page == 0)
        goto none_selected;

    if ((spell_record = selected_book_or_page->effects) != 0) {
        while (spell_record != 0) {
            if ((spell_record->kind & QMAJIK_MASTER_VARIANT_MARK) != 0) {
                if (SPELL_REQUIRED_LEVEL(&cast_spell_definitions[
                        spell_record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]) >
                    actor->level / SPELL_CAST_HERO_LEVELS_PER_SPELL_LEVEL +
                        SPELL_CAST_LEVEL_BASE) {
                    write_message_line(cast_headache);
                    create_actor_attachment(
                        actor, QMAJIK_MASTER_VARIANT_MARK |
                                   SPELL_CAST_HEADACHE_VARIANT_INDEX);
                    actor->stored_moves += minimum_action_value;
                    goto succeeded;
                }
                break;
            }
            spell_record = spell_record->next;
        }
    }

build_spell_menu:
    clear_screen_entries();
    spell_record = selected_book_or_page->effects;
    goto continue_spell_scan;

add_spell_entry:
    if ((spell_record->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
        add_text_list_entry(spell_record, 0);
    while ((spell_record->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
        spell_record = spell_record->next;
    if (spell_record != 0)
        spell_record = spell_record->next;

continue_spell_scan:
    if (spell_record != 0)
        goto add_spell_entry;

    spell_record = select_ability_from_menu(cast_which_spell, 1);
    if (spell_record != 0)
        goto spell_selected;

none_selected:
    write_message_line(cast_none);
    goto failed;

spell_selected:
    if (default_spellcast_option == 0)
        goto default_level;

    minimum_level =
        (SPELL_REQUIRED_LEVEL(&cast_spell_definitions[
             spell_record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]) -
         SPELL_CAST_LEVEL_BASE) *
            SPELL_CAST_HERO_LEVELS_PER_SPELL_LEVEL +
        SPELL_CAST_LEVEL_BASE;
    actor_level = actor->level;
    sprintf(message_buffer, cast_level_prompt,
                   minimum_level, actor_level);
    write_message_line(message_buffer);
    read_text_input(message_buffer);
    if (message_buffer[0] == '\0')
        cast_level = actor_level;
    else
        cast_level = atol(message_buffer);
    if (cast_level < SPELL_CAST_LEVEL_BASE ||
        cast_level > SPELL_CAST_MAXIMUM_LEVEL) {
        if (cast_level > SPELL_CAST_MAXIMUM_LEVEL)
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
        SPELL_ACTION_COST(&cast_spell_definitions[
            spell_record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]);
    if (actor->stats->mana <
        SPELL_MANA_COST(&cast_spell_definitions[
            spell_record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK])) {
        write_message_line(cast_not_enough_mana);
        goto succeeded;
    }
    actor->stats->mana -=
        SPELL_MANA_COST(&cast_spell_definitions[
            spell_record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]);

    if (find_record_by_kind(
            special_field_lists[
                cast_map[actor->row][actor->column].record_list],
            QMAJIK_EFFECT_SILENCING_FIELD) != 0) {
        write_message_line(cast_silence);
        goto succeeded;
    }

    set_record_state(actor, QMAJIK_CREATURE_CASTING);
    strcpy(message_buffer, cast_begin);
    strcat(message_buffer,
                cast_spell_definitions[
                    spell_record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                    .name);
    write_message_line(message_buffer);
    play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
    pending_event = allocate_event_record();
    pending_event->scheduled_at = actor->stored_moves;
    pending_event->event_code = SPELL_CAST_COMPLETION_EVENT;
    pending_event->spell = spell_record;
    pending_event->level = cast_level;
    if (actor->pending_action.record != 0)
        free_event(actor->pending_action.record);
    actor->pending_action.record = pending_event;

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
#undef SPELL_REQUIRED_LEVEL
#undef SPELL_MANA_COST
#undef SPELL_ACTION_COST
