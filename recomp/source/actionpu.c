/* Uppercase-P pack action recovered from MAJIK.EXE. */

/* Opaque view of an item record; this action never reads its fields. */
struct pack_item {
    char opaque;
};

/* The first three of the sixteen equipment slots; the captions at
   nd005+0x12da name them right hand, left hand, shield arm. */
struct pack_hands {
    struct pack_item far *right_hand;
    struct pack_item far *left_hand;
    struct pack_item far *shield_arm;
};

/* Partial view of a creature record (recomp/NAMING.md). */
struct pack_actor {
    struct pack_actor far *next;
    struct pack_actor far *previous;
    void far *effects;          /* +0x08: the creature's own effect chain */
    void far *active_state;     /* +0x0c: header flags/tag words */
    void far *quarry;           /* +0x10 */
    void far *stats;            /* +0x14 */
    void far *pack;             /* +0x18: carried-inventory chain */
    struct pack_hands far *hands;       /* +0x1c: equipment-slot pointers */
    unsigned char spare_bytes[4];       /* +0x20: cleared on reuse; no recovered reader */
    int action_count;           /* +0x24: turn credit spent by acting */
};

extern void far *select_actor_item_by_mask();
extern int visit_chained_owner_actions();
extern int insert_inventory_chain();
extern char far *format_item_display_name();
extern int strcpy();
extern int strcat();
extern int write_message_line(char far *text);
extern int play_sound_effect();
extern int actor_minimum_value();
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer

#ifdef QMAJIK_NATIVE_DATA_MENU
#define pack_article ((char near *)&nd005 + 4750)
#define pack_no_hands ((char near *)&nd005 + 6049)
#define pack_remove_prefix ((char near *)&nd005 + 6097)
#define pack_remove_suffix ((char near *)&nd005 + 6119)
#define pack_suffix (*(char far * near *)((unsigned char near *)&nd005 + 12))
#define pack_nothing (*(char far * near *)((unsigned char near *)&nd005 + 16))
#else
static char pack_article[] = "the";
static char pack_suffix_text[] = " goes in the pack.";
static char pack_nothing_text[] = "Nothing chosen.";
static char pack_no_hands[] =
    "having no hands, you can't put items in a pack!";
static char pack_remove_prefix[] = "You must take off the";
static char pack_remove_suffix[] = " first";
static char far *pack_suffix = pack_suffix_text;
static char far *pack_nothing = pack_nothing_text;
#endif

/* P command: move an item held in a hand into the pack. A strapped item
   (filling the left hand and the shield arm) must be taken off instead;
   tag 0x3eb lets the item's own chain veto leaving the hand. */
int action_p_upper(struct pack_actor far *actor)
{
    struct pack_item far *selected;
    struct pack_hands far *hands;

    if (actor->hands == 0) {
        write_message_line(pack_no_hands);
        return 0;
    }

    selected = select_actor_item_by_mask(actor, 0);
    if (selected == 0) {
        write_message_line(pack_nothing);
        return 0;
    }

    hands = actor->hands;
    if (hands->left_hand == selected && hands->shield_arm == selected) {
        strcpy(message_buffer, pack_remove_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, pack_remove_suffix);
        write_message_line(message_buffer);
        return 0;
    }

    if (hands->right_hand == selected) {
        if (visit_chained_owner_actions(hands->right_hand, 0x3eb) != 0)
            return 1;
        insert_inventory_chain(actor, selected);
        hands->right_hand = 0;
        if (hands->left_hand == selected)
            hands->left_hand = 0;
    }

    if (hands->left_hand == selected) {
        if (visit_chained_owner_actions(hands->left_hand, 0x3eb) != 0)
            return 1;
        insert_inventory_chain(actor, selected);
        hands->left_hand = 0;
    }

    strcpy(message_buffer, pack_article);
    strcat(message_buffer, format_item_display_name(selected));
    strcat(message_buffer, pack_suffix);
    write_message_line(message_buffer);
    play_sound_effect(0);
    actor->action_count += actor_minimum_value(actor);
    return 1;
}

#undef message_buffer
