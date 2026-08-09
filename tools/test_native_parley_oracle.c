#include "gstate.h"
#include "itemdata.h"
#include "menudata.h"
#include "typecat.h"

int effective_seeing(qmajik_actor *actor);
int run_to_hit_handlers(void *record, qmajik_item *owner, int base_to_hit);
int attack_speed_tier(qmajik_actor *actor);
int place_near_actor(qmajik_actor *actor, qmajik_actor *payload);
int collect_party(qmajik_actor *record);
int prepend_node(qmajik_actor **head, qmajik_actor *record);
int unlink_node_from(qmajik_actor **head, qmajik_actor *record);
int find_name_template_by_letter(char command);
int pad_line_to_forty(char *text);
unsigned long appraise_item(qmajik_actor *actor, qmajik_item *object);
int resolve_actor_attack(qmajik_actor *attacker, qmajik_actor *target);

qmajik_game_state_record shared_game_state;
menu_display_data_layout menu_display_data;
qmajik_type_catalog type_catalog;
qmajik_item_catalog item_catalog;
char shared_message_buffer[256];

static int effect_adjustment;
static int random_result = 1;
static int accepted_row = -1;
static int accepted_column = -1;
static int placed_row = -1;
static int placed_column = -1;
static qmajik_actor *placed_payload;
static qmajik_actor *visible_actor;
static char described_actor[] = "ogre";
static int written_message_count;

qmajik_dos_int qmajik_far_strcpy(char *destination, char *source)
{
    char *start = destination;
    while ((*destination++ = *source++) != 0)
        ;
    return (qmajik_dos_int)(start != 0);
}

qmajik_dos_int qmajik_far_strcat(char *destination, char *source)
{
    char *cursor = destination;
    while (*cursor != 0)
        ++cursor;
    while ((*cursor++ = *source++) != 0)
        ;
    return 1;
}

int total_actor_effect(qmajik_actor *actor, int tag, int base)
{
    (void)actor;
    (void)tag;
    return base + effect_adjustment;
}

int play_sound_effect(int selector)
{
    return selector;
}

int random_below(int upper)
{
    (void)upper;
    return random_result;
}

void *find_record_by_kind(qmajik_effect_record *record, int kind)
{
    while (record != 0) {
        if (record->kind == kind)
            return record;
        record = record->next;
    }
    return 0;
}

int cell_accepts_object(int row, int column)
{
    return row == accepted_row && column == accepted_column;
}

int place_cell_payload(int row, int column, qmajik_actor *payload)
{
    placed_row = row;
    placed_column = column;
    placed_payload = payload;
    return 0;
}

qmajik_actor *find_visible_actor(int start_row, int start_column,
                                 int end_row, int end_column)
{
    (void)start_row;
    (void)start_column;
    (void)end_row;
    (void)end_column;
    return visible_actor;
}

char *describe_related_owner(void *actor)
{
    (void)actor;
    return described_actor;
}

int write_message_line(char *text)
{
    (void)text;
    ++written_message_count;
    return 0;
}

int set_record_state(qmajik_actor *actor, int state)
{
    actor->state_flags = state;
    return 0;
}

int pace_after_effects(qmajik_actor *actor)
{
    (void)actor;
    return 10;
}

int roll_dice_total(int base, int count, int faces)
{
    (void)count;
    (void)faces;
    return base;
}

qmajik_host_int main(void)
{
    qmajik_actor_stats stats = {0};
    qmajik_actor actor = {0};
    qmajik_actor payload = {0};
    qmajik_actor leader = {0};
    qmajik_actor follower = {0};
    qmajik_actor unrelated = {0};
    qmajik_actor *head = 0;
    qmajik_item right = {0};
    qmajik_item left = {0};
    qmajik_equipment_slots equipment = {{0}};
    qmajik_effect_record to_hit = {0};
    qmajik_effect_record property = {0};
    qmajik_effect_record quantity = {0};
    qmajik_effect_record helpless = {0};
    qmajik_item weapon = {0};
    qmajik_item appraisal_item = {0};
    qmajik_item_kind appraisal_kinds[1] = {{0}};
    qmajik_item_variant appraisal_variants[1] = {{0}};
    qmajik_actor attack_target = {0};
    static char labels[QMAJIK_NAME_TEMPLATE_COUNT][2];
    char line[64] = "status";
    int index;

    actor.stats = &stats;
    stats.stealth = 14;
    effect_adjustment = 3;
    if (effective_seeing(&actor) != 17)
        return 1;

    effect_adjustment = 0;
    stats.base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX] = 25;
    stats.base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX] = 10;
    right.grade = 4;
    left.grade = 20;
    equipment.hands.right_hand = &right;
    equipment.hands.left_hand = &left;
    actor.equipment_slots = &equipment;
    if (attack_speed_tier(&actor) != 3)
        return 2;

    to_hit.kind = QMAJIK_TAG_TO_HIT_BONUS;
    weapon.effects = &to_hit;
    if (run_to_hit_handlers(&actor, &weapon, 5) != 7)
        return 3;

    stats.base_stats[QMAJIK_CHARISMA_BASE_STAT_INDEX] = 12;
    item_catalog.class_tables[0] = appraisal_kinds;
    appraisal_kinds[0].variants = appraisal_variants;
    appraisal_variants[0].base_value = 100;
    appraisal_item.item_class = 0;
    appraisal_item.kind = 0;
    appraisal_item.variant = 0;
    property.kind = QMAJIK_MASTER_VARIANT_MARK | 7;
    property.magnitude = 2;
    appraisal_item.effects = &property;
    if (appraise_item(&actor, &appraisal_item) != 1100UL)
        return 4;

    appraisal_kinds[0].variants = item_catalog.coin_variants;
    item_catalog.coin_variants[0].base_value = 10;
    quantity.kind = QMAJIK_EFFECT_QUANTITY;
    quantity.magnitude = 23;
    appraisal_item.effects = &quantity;
    if (appraise_item(&actor, &appraisal_item) != 230UL)
        return 5;

    helpless.kind = QMAJIK_EFFECT_HELPLESS_PRIMARY;
    attack_target.effects = &helpless;
    attack_target.state_flags = QMAJIK_CREATURE_ASLEEP;
    attack_target.stats = &stats;
    actor.stats = &stats;
    shared_game_state.hero = &actor;
    visible_actor = &attack_target;
    random_result = 50;
    if (resolve_actor_attack(&actor, &attack_target) != 1 ||
        attack_target.quarry != &actor ||
        attack_target.state_flags != QMAJIK_CREATURE_HUNTING ||
        attack_target.stored_moves != 6 || written_message_count != 1)
        return 6;

    actor.row = 10;
    actor.column = 10;
    accepted_row = 9;
    accepted_column = 11;
    place_near_actor(&actor, &payload);
    if (placed_row != 9 || placed_column != 11 || placed_payload != &payload)
        return 7;

    leader.next = &follower;
    follower.previous = &leader;
    follower.next = &unrelated;
    follower.leader = &leader;
    unrelated.previous = &follower;
    shared_game_state.creature_list = &leader;
    leader.quarry = &unrelated;
    follower.quarry = &unrelated;
    if (collect_party(&leader) != 2 || leader.quarry != 0 ||
        follower.quarry != 0)
        return 8;

    prepend_node(&head, &leader);
    prepend_node(&head, &follower);
    if (head != &follower || follower.next != &leader ||
        leader.previous != &follower)
        return 9;
    unlink_node_from(&head, &follower);
    if (head != &leader || leader.previous != 0 ||
        follower.next != 0 || follower.previous != 0)
        return 10;

    for (index = 0; index < QMAJIK_NAME_TEMPLATE_COUNT; ++index) {
        labels[index][0] = index < 26 ? 'A' + index : 'a' + index - 26;
        labels[index][1] = 0;
        menu_display_data.label_templates[index] = labels[index];
    }
    if (find_name_template_by_letter('c') != 28 ||
        find_name_template_by_letter('?') != QMAJIK_NAME_TEMPLATE_COUNT)
        return 11;

    pad_line_to_forty(line);
    if (line[39] != ' ' || line[40] != 0)
        return 12;
    return 0;
}
