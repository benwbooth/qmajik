#include "qapi.h"
#include "items.h"
#include "actors.h"
#include "deities.h"
/* Prayer and sacrifice command. Recovered from MAJIK.EXE. */

enum prayer_rule {
    PRAYER_DEFAULT_FAVOR_INCREMENT = 1,
    PRAYER_EFFECT_VALUE = 500,
    PRAYER_LOW_VALUE_THRESHOLD = 40,
    PRAYER_LOW_VALUE_PENALTY = 10,
    PRAYER_FAVOR_ROLL = 20,
    PRAYER_FAVOR_ROLL_LIMIT = 18,
    PRAYER_REMOVE_ITEM_ANNOUNCED = 1,
    PRAYER_MOVE_COST = 3
};

typedef unsigned long prayer_item_address;

extern unsigned char item_definition_data;
/* The per-class kind tables at 0x4_4C67 (catalog 7). */
#define class_tables \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer

#ifndef __clang__
extern unsigned int read_key_code(void);
#endif
#ifndef __clang__
extern unsigned long notify_matching_items(
    qmajik_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
#endif
#ifndef __clang__
extern int unlink_actor_node(qmajik_actor far *actor,
                             qmajik_item far *item);
#endif
#ifndef __clang__
extern int run_tag_items(qmajik_item far *item,
                                       int wanted_kind);
#endif
#ifndef __clang__
extern int place_on_map(int row, int column,
                            qmajik_item far *item);
#endif
#ifndef __clang__
extern void far *remove_actor_record(qmajik_item far *item,
                                     int announce_source);
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif

#ifndef QMAJIK_DEITY_DATA_OWNER
static char odin_name[] = "Odin";
static char zeus_name[] = "Zeus";
static char freya_name[] = "Freya";
static char crom_name[] = "Crom";
static char gaia_name[] = "Gaia";
static char frigga_name[] = "Frigga";
static char apollo_name[] = "Apollo";
static char mars_name[] = "Mars";
static char loki_name[] = "Loki";

static qmajik_deity prayer_deities[] = {
    {odin_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {zeus_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {freya_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {crom_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {gaia_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {frigga_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {apollo_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {mars_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {loki_name, QMAJIK_INITIAL_DEITY_FAVOR}
};

static int selected_deity = QMAJIK_INITIAL_CONTROLLING_DEITY;
static char mood_angry[] = " angry";
static char mood_irate[] = " irate";
static char mood_concerned[] =
    " concerned about your lack of piety";
static char mood_noncommittal[] = " noncommittal";
static char mood_pleased[] = " mostly pleased";
static char mood_exalted[] = " exalted";
static char far *prayer_moods[QMAJIK_DEITY_MOOD_COUNT] = {
    mood_angry, mood_irate, mood_concerned,
    mood_noncommittal, mood_pleased, mood_exalted
};

static char prayer_prefix[] = "you kneel and pray to ";
static char control_suffix[] = " was in control over the world";
static char favor_join[] = " was";
static char sacrifice_prefix[] = "sacrifice an item to ";
static char sacrifice_prompt_suffix[] = "? (y/n)";
static char sacrifice_cursed[] = "A POX ON YOU!!!";
static char sacrifice_vanished[] =
    "the item vanished with a puff of blue smoke";
static char sacrifice_low_value[] = "(a very low value...)";
#else
#define prayer_deities ((qmajik_deity near *)shared_deity_events)
#define selected_deity shared_deity_selection
#define prayer_moods shared_deity_moods
#endif

/* The upper-case C prayer command.  Priestly character classes learn
   who rules the world and their god's mood, and earn level-scaled
   favor; everyone may sacrifice an item — a cursed wielded item is
   refused, a wielded one is unequipped, and the rest vanishes for favor
   worth its descriptor value plus 500 per master-variant effect, minus ten favor when the
   lot came to less than forty.  Praying costs three moves. */
int pray_or_sacrifice(qmajik_actor far *actor)
{
    int deity_favor;
    char far *deity_name;
    prayer_item_address selected_item_address;
    qmajik_pool_record far *record;
    register int input_or_item_value;
    register int favor_increment;

#define SELECTED_ITEM ((qmajik_item far *)selected_item_address)

    strcpy(message_buffer, prayer_prefix);
    deity_name = prayer_deities[actor->temperament].name;
    strcat(message_buffer, deity_name);
    write_message_line(message_buffer);

    if (actor->variant == QMAJIK_CLASS_ROW_06 ||
        actor->variant == QMAJIK_CLASS_ROW_12 ||
        actor->variant == QMAJIK_CLASS_ROW_14 ||
        actor->variant == QMAJIK_CLASS_ROW_15 ||
        actor->variant == QMAJIK_CLASS_ROW_20 ||
        actor->variant == QMAJIK_CLASS_ROW_22 ||
        actor->variant == QMAJIK_CLASS_ROW_23) {
        favor_increment =
            actor->level / QMAJIK_PRIEST_FAVOR_LEVEL_DIVISOR +
            QMAJIK_PRIEST_FAVOR_BASE;
        deity_name = prayer_deities[selected_deity].name;
        strcpy(message_buffer, deity_name);
        strcat(message_buffer, control_suffix);
        write_message_line(message_buffer);

        deity_favor = prayer_deities[actor->temperament].favor;
        strcpy(message_buffer, prayer_deities[actor->temperament].name);
        strcat(message_buffer, favor_join);
        strcat(message_buffer,
               prayer_moods[deity_favor / QMAJIK_DEITY_MOOD_FAVOR_BAND]);
        write_message_line(message_buffer);
    } else {
        favor_increment = PRAYER_DEFAULT_FAVOR_INCREMENT;
    }

    strcpy(message_buffer, sacrifice_prefix);
    strcat(message_buffer, prayer_deities[actor->temperament].name);
    strcat(message_buffer, sacrifice_prompt_suffix);
    write_message_line(message_buffer);

    input_or_item_value = 0;
    while ((input_or_item_value = read_key_code()) != 'y' &&
           input_or_item_value != 'n')
        write_message_line(message_buffer);

    if (input_or_item_value == 'y') {
        selected_item_address = notify_matching_items(actor, 0, 0);
        if (selected_item_address == 0L)
            goto sacrifice_done;

        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != SELECTED_ITEM &&
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != SELECTED_ITEM) {
            unlink_actor_node(actor, SELECTED_ITEM);
            goto calculate_value;
        }

        if (find_record_by_kind(SELECTED_ITEM->effects,
                                QMAJIK_EFFECT_CURSE_INVERSION) != 0) {
            write_message_line(sacrifice_cursed);
            goto prayer_finished;
        }

        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == SELECTED_ITEM) {
            run_tag_items(actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT], QMAJIK_TAG_FASTENED_ITEM);
            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == SELECTED_ITEM)
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == SELECTED_ITEM) {
            /* Preserve the original game's main-hand cleanup call. */
            run_tag_items(actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT], QMAJIK_TAG_FASTENED_ITEM);
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        }

calculate_value:
        input_or_item_value =
            class_tables[SELECTED_ITEM->item_class][SELECTED_ITEM->kind]
                .variants[SELECTED_ITEM->variant].base_value;
        record = SELECTED_ITEM->effects;
        while (record != 0) {
            if ((record->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
                input_or_item_value += PRAYER_EFFECT_VALUE;
            record = record->next;
        }

        favor_increment += input_or_item_value / PRAYER_EFFECT_VALUE;
        place_on_map(actor->row, actor->column, SELECTED_ITEM);
        remove_actor_record(SELECTED_ITEM, PRAYER_REMOVE_ITEM_ANNOUNCED);
        write_message_line(sacrifice_vanished);
        if (input_or_item_value < PRAYER_LOW_VALUE_THRESHOLD) {
            favor_increment -= PRAYER_LOW_VALUE_PENALTY;
            write_message_line(sacrifice_low_value);
        }
    }

sacrifice_done:
    selected_deity = actor->temperament;
    if (random_below(PRAYER_FAVOR_ROLL) < PRAYER_FAVOR_ROLL_LIMIT) {
        prayer_deities[selected_deity].favor += favor_increment;
        prayer_deities[selected_deity].favor =
            prayer_deities[selected_deity].favor > QMAJIK_MAXIMUM_DEITY_FAVOR
                ? QMAJIK_MAXIMUM_DEITY_FAVOR
                : prayer_deities[selected_deity].favor;
    }

prayer_finished:
    actor->stored_moves += pace_after_effects(actor) * PRAYER_MOVE_COST;
#undef SELECTED_ITEM
    return 1;
}
