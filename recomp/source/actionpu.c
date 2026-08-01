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

extern struct pack_item far *select_actor_item_by_mask(
    struct pack_actor far *actor, unsigned int mask);
extern int visit_chained_owner_actions(struct pack_item far *item,
                                       int wanted_kind);
extern int insert_inventory_chain(struct pack_actor far *actor,
                                  struct pack_item far *item);
extern char far *format_item_display_name(struct pack_item far *item);
extern void copy_text(char far *buffer, char far *text);
extern void append_text(char far *buffer, char far *text);
extern int write_message_line(char far *text);
extern int play_sound_effect(int effect);
extern int actor_minimum_value(struct pack_actor far *actor);
extern char far message_buffer[];

static char pack_article[] = "the";
static char pack_suffix_text[] = " goes in the pack.";
static char pack_nothing_text[] = "Nothing chosen.";
static char pack_no_hands[] =
    "having no hands, you can't put items in a pack!";
static char pack_remove_prefix[] = "You must take off the";
static char pack_remove_suffix[] = " first";
static char far *pack_suffix = pack_suffix_text;
static char far *pack_nothing = pack_nothing_text;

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
        copy_text(message_buffer, pack_remove_prefix);
        append_text(message_buffer, format_item_display_name(selected));
        append_text(message_buffer, pack_remove_suffix);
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

    copy_text(message_buffer, pack_article);
    append_text(message_buffer, format_item_display_name(selected));
    append_text(message_buffer, pack_suffix);
    write_message_line(message_buffer);
    play_sound_effect(0);
    actor->action_count += actor_minimum_value(actor);
    return 1;
}
