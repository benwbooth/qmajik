/* Uppercase-P pack action recovered from MAJIK.EXE. */

struct pack_item {
    char unused_0000[1];
};

struct pack_hands {
    struct pack_item far *primary;
    struct pack_item far *secondary;
    struct pack_item far *paired;
};

struct pack_actor {
    char unused_0000[0x1c];
    struct pack_hands far *hands;
    char unused_0020[4];
    int action_count;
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
    if (hands->secondary == selected && hands->paired == selected) {
        strcpy(message_buffer, pack_remove_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, pack_remove_suffix);
        write_message_line(message_buffer);
        return 0;
    }

    if (hands->primary == selected) {
        if (visit_chained_owner_actions(hands->primary, 0x3eb) != 0)
            return 1;
        insert_inventory_chain(actor, selected);
        hands->primary = 0;
        if (hands->secondary == selected)
            hands->secondary = 0;
    }

    if (hands->secondary == selected) {
        if (visit_chained_owner_actions(hands->secondary, 0x3eb) != 0)
            return 1;
        insert_inventory_chain(actor, selected);
        hands->secondary = 0;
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
