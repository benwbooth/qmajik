/* Ctrl-C prayer and sacrifice action recovered from MAJIK.EXE. */

struct prayer_record {
    struct prayer_record far *next;
    char unused_0004[4];
    unsigned int flags;
};

struct prayer_item {
    struct prayer_item far *next;
    struct prayer_item far *previous;
    char unused_0008[5];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int chain_flags;
    unsigned char type;
    unsigned char group;
    struct prayer_record far *records;
};

struct prayer_hands {
    struct prayer_item far *primary;
    struct prayer_item far *secondary;
};

struct prayer_actor {
    char unused_0000[0x1c];
    struct prayer_hands far *hands;
    char unused_0020[4];
    int action_count;
    unsigned char actor_class;
    char unused_0027;
    unsigned char devotion;
    char unused_0029[2];
    unsigned char row;
    unsigned char column;
    char unused_002d[2];
    unsigned char deity;
};

struct prayer_descriptor {
    char unused_0000[0x10];
    int value;
    char unused_0012[0x0f];
};

struct prayer_definition {
    char unused_0000[5];
    struct prayer_descriptor far *descriptors;
    char unused_0009[2];
};

struct prayer_deity {
    char far *name;
    int favor;
};

extern struct prayer_definition far * far definition_groups[];
extern char far message_buffer[];

extern int copy_text(char far *destination, char far *source);
extern int append_text(char far *destination, char far *source);
extern int write_message_line(char far *message);
extern unsigned int read_key_code(void);
extern unsigned long notify_matching_items(
    struct prayer_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
extern int unlink_actor_node(struct prayer_actor far *actor,
                             struct prayer_item far *item);
extern struct prayer_record far *find_record_by_key_8(
    struct prayer_record far *records, int kind);
extern int visit_chained_owner_actions(struct prayer_item far *item,
                                       int wanted_kind);
extern int place_map_object(int row, int column,
                            struct prayer_item far *item);
extern void far *remove_actor_record(struct prayer_item far *item,
                                     int announce_source);
extern int random_below(int upper);
extern int actor_minimum_value(struct prayer_actor far *actor);

static char odin_name[] = "Odin";
static char zeus_name[] = "Zeus";
static char freya_name[] = "Freya";
static char crom_name[] = "Crom";
static char gaia_name[] = "Gaia";
static char frigga_name[] = "Frigga";
static char apollo_name[] = "Apollo";
static char mars_name[] = "Mars";
static char loki_name[] = "Loki";

static struct prayer_deity prayer_deities[] = {
    {odin_name, 50},   {zeus_name, 50},  {freya_name, 50},
    {crom_name, 50},   {gaia_name, 50},  {frigga_name, 50},
    {apollo_name, 50}, {mars_name, 50},  {loki_name, 50}
};

static int selected_deity = 4;
static char mood_angry[] = " angry";
static char mood_irate[] = " irate";
static char mood_concerned[] =
    " concerned about your lack of piety";
static char mood_noncommittal[] = " noncommittal";
static char mood_pleased[] = " mostly pleased";
static char mood_exalted[] = " exalted";
static char far *prayer_moods[] = {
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

int action_c_upper(struct prayer_actor far *actor)
{
    int favor;
    char far *deity_name;
    unsigned long selected;
    struct prayer_record far *record;
    register int item_value;
    register int increment;

#define SELECTED_ITEM ((struct prayer_item far *)selected)

    copy_text(message_buffer, prayer_prefix);
    deity_name = prayer_deities[actor->deity].name;
    append_text(message_buffer, deity_name);
    write_message_line(message_buffer);

    if (actor->actor_class == 6 || actor->actor_class == 12 ||
        actor->actor_class == 14 || actor->actor_class == 15 ||
        actor->actor_class == 20 || actor->actor_class == 22 ||
        actor->actor_class == 23) {
        increment = actor->devotion / 10 + 1;
        deity_name = prayer_deities[selected_deity].name;
        copy_text(message_buffer, deity_name);
        append_text(message_buffer, control_suffix);
        write_message_line(message_buffer);

        favor = prayer_deities[actor->deity].favor;
        copy_text(message_buffer, prayer_deities[actor->deity].name);
        append_text(message_buffer, favor_join);
        append_text(message_buffer, prayer_moods[favor / 20]);
        write_message_line(message_buffer);
    } else {
        increment = 1;
    }

    copy_text(message_buffer, sacrifice_prefix);
    append_text(message_buffer, prayer_deities[actor->deity].name);
    append_text(message_buffer, sacrifice_prompt_suffix);
    write_message_line(message_buffer);

    item_value = 0;
    while ((item_value = read_key_code()) != 'y' &&
           item_value != 'n')
        write_message_line(message_buffer);

    if (item_value == 'y') {
        selected = notify_matching_items(actor, 0, 0);
        if (selected == 0L)
            goto sacrifice_done;

        if (actor->hands->primary != SELECTED_ITEM &&
            actor->hands->secondary != SELECTED_ITEM) {
            unlink_actor_node(actor, SELECTED_ITEM);
            goto calculate_value;
        }

        if (find_record_by_key_8(SELECTED_ITEM->records, 0x80) != 0) {
            write_message_line(sacrifice_cursed);
            goto finished;
        }

        if (actor->hands->primary == SELECTED_ITEM) {
            visit_chained_owner_actions(actor->hands->primary, 0x3eb);
            actor->hands->primary = 0;
            if (actor->hands->secondary == SELECTED_ITEM)
                actor->hands->secondary = 0;
        }
        if (actor->hands->secondary == SELECTED_ITEM) {
            /* Preserve the original game's primary-slot cleanup call. */
            visit_chained_owner_actions(actor->hands->primary, 0x3eb);
            actor->hands->secondary = 0;
        }

calculate_value:
        item_value =
            definition_groups[SELECTED_ITEM->group][SELECTED_ITEM->type]
                .descriptors[SELECTED_ITEM->variant].value;
        record = SELECTED_ITEM->records;
        while (record != 0) {
            if ((record->flags & 0x8000) != 0)
                item_value += 500;
            record = record->next;
        }

        increment += item_value / 500;
        place_map_object(actor->row, actor->column, SELECTED_ITEM);
        remove_actor_record(SELECTED_ITEM, 1);
        write_message_line(sacrifice_vanished);
        if (item_value < 40) {
            increment -= 10;
            write_message_line(sacrifice_low_value);
        }
    }

sacrifice_done:
    selected_deity = actor->deity;
    if (random_below(20) < 18) {
        prayer_deities[selected_deity].favor += increment;
        prayer_deities[selected_deity].favor =
            prayer_deities[selected_deity].favor > 100
                ? 100 : prayer_deities[selected_deity].favor;
    }

finished:
    actor->action_count += actor_minimum_value(actor) * 3;
#undef SELECTED_ITEM
    return 1;
}
