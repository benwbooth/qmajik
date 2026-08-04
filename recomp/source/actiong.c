/* G get-item-from-pack action recovered from MAJIK.EXE. */

struct get_record {
    struct get_record far *next;
    char unused_0004[0x0e];
    int amount;
};

struct get_item {
    struct get_item far *next;
    struct get_item far *previous;
    char unused_0008[5];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int flags;
    unsigned char type;
    unsigned char group;
    struct get_record far *records;
};

struct get_hands {
    struct get_item far *primary;
    struct get_item far *secondary;
    struct get_item far *paired;
};

struct get_actor {
    char unused_0000[0x18];
    unsigned long inventory;
    struct get_hands far *hands;
    char unused_0020[4];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    char unused_002d[3];
    unsigned char state_flags;
};

struct get_descriptor {
    char unused_0000[0x1d];
    unsigned int flags;
    char unused_001f[2];
};

struct get_definition {
    char unused_0000[5];
    struct get_descriptor far *descriptors;
    char unused_0009[2];
};

extern unsigned char nd003a;
#define definition_groups \
    ((struct get_definition far * far *)(&nd003a + 16765U))
extern char far message_buffer[];
extern char far *pack_suffix;
extern int far menu_list_count;
extern unsigned char far nd005;
#define pack_suffix (*(char far * far *)(&nd005 + 12))
#define menu_list_count (*(int far *)(&nd005 + 3780))

extern int write_message_line(char far *message);
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern struct get_item far *select_menu_list_record(
    char far *prompt, int silent);
extern void far *find_record_by_key_8();
extern char far *format_item_display_name(struct get_item far *item);
extern void sprintf(char far *destination, char far *format, ...);
extern char far *read_text_input(char far *text);
extern int atol(char far *text);
extern struct get_item far *clone_object_record(
    struct get_item far *item);
extern int detach_and_free_object_run(struct get_item far *item,
                                      struct get_record far *record);
extern int unlink_actor_node(struct get_actor far *actor,
                             struct get_item far *item);
extern int report_cell_group_failure(char far *name);
extern int visit_chained_owner_actions(struct get_item far *item,
                                       int wanted_kind);
extern int insert_inventory_chain(struct get_actor far *actor,
                                  struct get_item far *item);
extern void strcpy(char far *destination, char far *source);
extern void strcat(char far *destination, char far *source);
extern struct get_item far *select_actor_item_by_mask(
    struct get_actor far *actor, unsigned int mask);
extern int play_sound_effect(int effect);
extern int walk_mutating_effects(struct get_item far *item,
                                 int wanted_kind);
extern int actor_minimum_value(struct get_actor far *actor);

#ifndef QMAJIK_C38740_DATA_OWNER
static char get_no_hands[] = "monster has no hands or is crippled";
static char get_nothing_in_pack[] = "nothing in pack";
static char get_while_flying[] =
    "too hard to rummage in pack while flying ";
static char get_prompt[] = "Get what from pack?";
static char get_amount_prompt[] = "How many? [0 - %d] ";
static char get_nothing_taken[] = "nothing taken";
static char get_error_one[] = "gt1";
static char get_error_two[] = "gt2";
static char get_article[] = "the";
static char get_two_hands[] = " requires two hands.";
static char get_remove_prefix[] = "You will have to remove the";
static char get_remove_suffix[] = " first";
static char get_error_three[] = "gt3";
static char get_which_hand[] = "Put in which hand? ";
static char get_aborted[] = "aborted";
static char get_taken_suffix[] = " is taken from the pack.";
static char get_nothing_removed[] = "nothing removed";
#endif

int action_g(struct get_actor far *actor)
{
    struct get_item far *selected;
    struct get_item far *copy;
    struct get_hands far *hands;
    struct get_record far *amount_record;
    struct get_descriptor far *descriptor;
    char input[8];
    register int hand_state;
    register int amount;

#define SELECTED ((struct get_item far *)selected)

    if (actor->hands == 0) {
        write_message_line(get_no_hands);
        return 0;
    }

    if ((selected = (struct get_item far *)actor->inventory) == 0)
        goto nothing_in_pack;
    if ((actor->state_flags & 0x10) != 0) {
        write_message_line(get_while_flying);
        return 0;
    }

    clear_screen_entries();
    while (selected != 0) {
        if ((SELECTED->flags & 0x10) == 0)
            add_text_list_entry(SELECTED, 0);
        while (SELECTED->next != 0 &&
               (SELECTED->flags & 1) != 0)
            selected = SELECTED->next;
        if (selected != 0)
            selected = SELECTED->next;
    }
    if (menu_list_count == 0) {
nothing_in_pack:
        write_message_line(get_nothing_in_pack);
        return 0;
    }

    selected = select_menu_list_record(get_prompt, 1);
    if (selected == 0)
        goto nothing_removed;

    amount = 1;
    if ((amount_record = find_record_by_key_8(
             SELECTED->records, 10)) != 0 &&
        amount_record->amount > 1) {
        write_message_line(format_item_display_name(SELECTED));
        sprintf(message_buffer, get_amount_prompt,
                       amount_record->amount);
        write_message_line(message_buffer);
        read_text_input(input);
        amount = atol(input);
        if (amount == 0) {
            write_message_line(get_nothing_taken);
            return 0;
        }
    }

    hands = actor->hands;
    descriptor =
        definition_groups[SELECTED->group][SELECTED->type]
            .descriptors;
    descriptor = descriptor + SELECTED->variant;

    hand_state = 0;
    if (hands->primary != 0)
        hand_state += 1;
    if (hands->secondary != 0)
        hand_state += 2;
    if (hands->secondary == hands->paired)
        hand_state += 4;
    if (hands->secondary == hands->primary)
        hand_state += 8;

    if (amount_record != 0 && amount_record->amount > amount) {
        copy = clone_object_record(SELECTED);
        copy->row = actor->row;
        copy->column = actor->column;
        visit_chained_owner_actions(copy, 0x3f0);
        amount_record->amount -= amount;
        if ((amount_record = find_record_by_key_8(
                 copy->records, 10)) != 0) {
            if (amount > 1)
                amount_record->amount = amount;
            else
                detach_and_free_object_run(copy, amount_record);
        }
        selected = copy;
    } else if (unlink_actor_node(actor, SELECTED) != 0) {
        report_cell_group_failure(get_error_one);
    }

    if ((descriptor->flags & 0x800) != 0) {
        if (hand_state == 9 || hand_state == 10 ||
            hand_state == 13 || hand_state == 14 ||
            hand_state == 15)
            report_cell_group_failure(get_error_two);

        strcpy(message_buffer, get_article);
        strcat(message_buffer, format_item_display_name(SELECTED));
        strcat(message_buffer, get_two_hands);
        write_message_line(message_buffer);

        if (hand_state == 1 || hand_state == 3 ||
            hand_state == 5 || hand_state == 11) {
            if (visit_chained_owner_actions(hands->primary,
                                            0x3eb) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->primary);
            strcpy(message_buffer, get_article);
            strcat(message_buffer,
                        format_item_display_name(hands->primary));
            strcat(message_buffer, pack_suffix);
            write_message_line(message_buffer);
        }
        if (hand_state == 2 || hand_state == 3) {
            if (visit_chained_owner_actions(hands->secondary,
                                            0x3eb) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->secondary);
            strcpy(message_buffer, get_article);
            strcat(message_buffer,
                        format_item_display_name(hands->secondary));
            strcat(message_buffer, pack_suffix);
            write_message_line(message_buffer);
        }
        if (hand_state == 6 || hand_state == 7) {
            strcpy(message_buffer, get_remove_prefix);
            strcat(message_buffer,
                        format_item_display_name(hands->paired));
            strcat(message_buffer, get_remove_suffix);
            write_message_line(message_buffer);
            insert_inventory_chain(actor, SELECTED);
            return 0;
        }
        hands->secondary = SELECTED;
        hands->primary = SELECTED;
        goto item_taken;
    }

    if (hand_state == 9 || hand_state == 10 || hand_state == 13 ||
        hand_state == 14 || hand_state == 15)
        report_cell_group_failure(get_error_three);

    if (hand_state == 1 || hand_state == 5)
        hands->secondary = SELECTED;
    if (hand_state == 0 || hand_state == 2 || hand_state == 4 ||
        hand_state == 6 || hand_state == 8 || hand_state == 12)
        hands->primary = SELECTED;

    if (hand_state == 7) {
        if (visit_chained_owner_actions(hands->primary, 0x3eb) != 0)
            goto restore_selected;
        insert_inventory_chain(actor, hands->primary);
        strcpy(message_buffer, get_article);
        strcat(message_buffer,
                    format_item_display_name(hands->primary));
        strcat(message_buffer, pack_suffix);
        write_message_line(message_buffer);
        hands->primary = SELECTED;
    }

    if (hand_state == 3) {
        write_message_line(get_which_hand);
        copy = select_actor_item_by_mask(actor, 0);
        if (hands->primary == copy) {
            if (visit_chained_owner_actions(hands->primary,
                                            0x3eb) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->primary);
            strcpy(message_buffer, get_article);
            strcat(message_buffer,
                        format_item_display_name(hands->primary));
            strcat(message_buffer, pack_suffix);
            write_message_line(message_buffer);
            hands->primary = SELECTED;
        } else if (hands->secondary == copy) {
            if (visit_chained_owner_actions(hands->secondary,
                                            0x3eb) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->secondary);
            strcpy(message_buffer, get_article);
            strcat(message_buffer,
                        format_item_display_name(hands->secondary));
            strcat(message_buffer, pack_suffix);
            write_message_line(message_buffer);
            hands->secondary = SELECTED;
        } else {
            insert_inventory_chain(actor, SELECTED);
            write_message_line(get_aborted);
            return 0;
        }
    }

    if (hand_state == 11) {
        if (visit_chained_owner_actions(hands->secondary, 0x3eb) != 0) {
restore_selected:
            insert_inventory_chain(actor, SELECTED);
            goto action_finished;
        }
        insert_inventory_chain(actor, hands->secondary);
        strcpy(message_buffer, get_article);
        strcat(message_buffer,
                    format_item_display_name(hands->secondary));
        strcat(message_buffer, pack_suffix);
        write_message_line(message_buffer);
        hands->primary = SELECTED;
        hands->secondary = 0;
    }

item_taken:
    play_sound_effect(0);
    strcpy(message_buffer, get_article);
    strcat(message_buffer, format_item_display_name(SELECTED));
    strcat(message_buffer, get_taken_suffix);
    write_message_line(message_buffer);
    SELECTED->row = actor->row;
    SELECTED->column = actor->column;
    walk_mutating_effects(SELECTED, 0x3ec);

action_finished:
    actor->action_count += actor_minimum_value(actor);
    return 1;

nothing_removed:
    write_message_line(get_nothing_removed);
    return 0;

#undef SELECTED
}

#undef pack_suffix
#undef menu_list_count
#undef definition_groups
