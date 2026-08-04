/* G get-item-from-pack action recovered from MAJIK.EXE. */

/* Effect record view; the magnitude holds the quantity. */
struct get_record {
    struct get_record far *next;
    char record_middle[0x0e];   /* +0x04 previous, then kind/handler/flags/tag/strength */
    int magnitude;              /* +0x12 */
};

/* Item record view (recomp/NAMING.md item family). */
struct get_item {
    struct get_item far *next;
    struct get_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: bit 1 fastens the next item on,
                                   0x10 buried in a pile */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct get_record far *effects;     /* +0x14 */
};

/* The first three equipment slots; the captions at nd005+0x12da name
   them right hand, left hand, shield arm. */
struct get_hands {
    struct get_item far *right_hand;
    struct get_item far *left_hand;
    struct get_item far *shield_arm;
};

/* Creature record view (recomp/NAMING.md). */
struct get_actor {
    char record_head[0x18];     /* header, effects, owner, quarry, stats */
    unsigned long pack;         /* +0x18: carried-item chain */
    struct get_hands far *hands;        /* +0x1c: equipment-slot pointers */
    char spare_bytes[4];        /* +0x20 */
    int action_count;           /* +0x24: turn credit spent by acting */
    char variant_to_shield[5];  /* +0x26..+0x2a */
    unsigned char row;          /* +0x2b */
    unsigned char column;       /* +0x2c */
    char state_glyph_rank[3];   /* +0x2d..+0x2f */
    unsigned char modes;        /* +0x30: 0x10 airborne (flying) */
};

/* 33-byte variant descriptor; the categories word carries the
   two-handed bit (0x800). */
struct get_descriptor {
    char name_dice_and_rank[0x1d];
    unsigned int categories;    /* +0x1d: 0x800 = requires both hands */
    char flag_word[2];          /* +0x1f */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct get_definition {
    char undecoded[5];
    struct get_descriptor far *descriptors;     /* +0x05 */
    char rank_flags[2];         /* +0x09 */
};

extern unsigned char nd003a;
#define definition_groups \
    ((struct get_definition far * far *)(&nd003a + 16765U))
extern char far message_buffer[];
extern char far *pack_suffix;
extern int far menu_list_count;
extern unsigned char far nd005;
/* " is put in the pack." caption (nd005+12) and the text-list count. */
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

/* The G (get from pack) action: list the unburied pack items, let the
   player pick one and possibly split a stacked quantity, then put it in
   a hand.  hand_state sums 1 right hand full, 2 left full, 4 left is
   the shield arm's item, 8 left equals right; two-handed items
   (categories bit 0x800) empty both hands first.  A displaced item's
   kind-0x3eb handlers may veto letting go (the take is undone); the
   clone of a split stack runs its kind-0x3f0 arrival actions and the
   taken item its kind-0x3ec actions.  Taking costs one action's worth
   of turn credit. */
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

    if ((selected = (struct get_item far *)actor->pack) == 0)
        goto nothing_in_pack;
    if ((actor->modes & 0x10) != 0) {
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
             SELECTED->effects, 10)) != 0 &&
        amount_record->magnitude > 1) {
        write_message_line(format_item_display_name(SELECTED));
        sprintf(message_buffer, get_amount_prompt,
                       amount_record->magnitude);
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
        definition_groups[SELECTED->item_class][SELECTED->kind]
            .descriptors;
    descriptor = descriptor + SELECTED->variant;

    hand_state = 0;
    if (hands->right_hand != 0)
        hand_state += 1;
    if (hands->left_hand != 0)
        hand_state += 2;
    if (hands->left_hand == hands->shield_arm)
        hand_state += 4;
    if (hands->left_hand == hands->right_hand)
        hand_state += 8;

    if (amount_record != 0 && amount_record->magnitude > amount) {
        /* split the stack: the clone leaves the pack with the amount */
        copy = clone_object_record(SELECTED);
        copy->row = actor->row;
        copy->column = actor->column;
        visit_chained_owner_actions(copy, 0x3f0);
        amount_record->magnitude -= amount;
        if ((amount_record = find_record_by_key_8(
                 copy->effects, 10)) != 0) {
            if (amount > 1)
                amount_record->magnitude = amount;
            else
                detach_and_free_object_run(copy, amount_record);
        }
        selected = copy;
    } else if (unlink_actor_node(actor, SELECTED) != 0) {
        report_cell_group_failure(get_error_one);
    }

    if ((descriptor->categories & 0x800) != 0) {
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
            if (visit_chained_owner_actions(hands->right_hand,
                                            0x3eb) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->right_hand);
            strcpy(message_buffer, get_article);
            strcat(message_buffer,
                        format_item_display_name(hands->right_hand));
            strcat(message_buffer, pack_suffix);
            write_message_line(message_buffer);
        }
        if (hand_state == 2 || hand_state == 3) {
            if (visit_chained_owner_actions(hands->left_hand,
                                            0x3eb) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->left_hand);
            strcpy(message_buffer, get_article);
            strcat(message_buffer,
                        format_item_display_name(hands->left_hand));
            strcat(message_buffer, pack_suffix);
            write_message_line(message_buffer);
        }
        if (hand_state == 6 || hand_state == 7) {
            strcpy(message_buffer, get_remove_prefix);
            strcat(message_buffer,
                        format_item_display_name(hands->shield_arm));
            strcat(message_buffer, get_remove_suffix);
            write_message_line(message_buffer);
            insert_inventory_chain(actor, SELECTED);
            return 0;
        }
        hands->left_hand = SELECTED;
        hands->right_hand = SELECTED;
        goto item_taken;
    }

    if (hand_state == 9 || hand_state == 10 || hand_state == 13 ||
        hand_state == 14 || hand_state == 15)
        report_cell_group_failure(get_error_three);

    if (hand_state == 1 || hand_state == 5)
        hands->left_hand = SELECTED;
    if (hand_state == 0 || hand_state == 2 || hand_state == 4 ||
        hand_state == 6 || hand_state == 8 || hand_state == 12)
        hands->right_hand = SELECTED;

    if (hand_state == 7) {
        if (visit_chained_owner_actions(hands->right_hand, 0x3eb) != 0)
            goto restore_selected;
        insert_inventory_chain(actor, hands->right_hand);
        strcpy(message_buffer, get_article);
        strcat(message_buffer,
                    format_item_display_name(hands->right_hand));
        strcat(message_buffer, pack_suffix);
        write_message_line(message_buffer);
        hands->right_hand = SELECTED;
    }

    if (hand_state == 3) {
        write_message_line(get_which_hand);
        copy = select_actor_item_by_mask(actor, 0);
        if (hands->right_hand == copy) {
            if (visit_chained_owner_actions(hands->right_hand,
                                            0x3eb) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->right_hand);
            strcpy(message_buffer, get_article);
            strcat(message_buffer,
                        format_item_display_name(hands->right_hand));
            strcat(message_buffer, pack_suffix);
            write_message_line(message_buffer);
            hands->right_hand = SELECTED;
        } else if (hands->left_hand == copy) {
            if (visit_chained_owner_actions(hands->left_hand,
                                            0x3eb) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->left_hand);
            strcpy(message_buffer, get_article);
            strcat(message_buffer,
                        format_item_display_name(hands->left_hand));
            strcat(message_buffer, pack_suffix);
            write_message_line(message_buffer);
            hands->left_hand = SELECTED;
        } else {
            insert_inventory_chain(actor, SELECTED);
            write_message_line(get_aborted);
            return 0;
        }
    }

    if (hand_state == 11) {
        if (visit_chained_owner_actions(hands->left_hand, 0x3eb) != 0) {
restore_selected:
            insert_inventory_chain(actor, SELECTED);
            goto action_finished;
        }
        insert_inventory_chain(actor, hands->left_hand);
        strcpy(message_buffer, get_article);
        strcat(message_buffer,
                    format_item_display_name(hands->left_hand));
        strcat(message_buffer, pack_suffix);
        write_message_line(message_buffer);
        hands->right_hand = SELECTED;
        hands->left_hand = 0;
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
