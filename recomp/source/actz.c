#include "gstate.h"
/* Zap-item keyboard action recovered from MAJIK.EXE. */

struct action_z_effect {
    char unused_0000[0x12];
    int charges;
};

struct action_z_item {
    char unused_0000[0x14];
    void far *effects;
};

struct action_z_actor {
    char unused_0000[8];
    void far *records;
    char unused_000c[8];
    void far *attributes;
    char unused_0018[4];
    void far *hands;
    char unused_0020[4];
    int action_count;
    char unused_0026[0x0a];
    unsigned char flags;
};

#define current_actor \
    (*(struct action_z_actor far * near *) \
          (QMAJIK_GAME_DATA_BASE + 323U))

extern int write_message_line(char far *text);
extern void far *find_record_by_key_8();
extern int clear_screen_entries(void);
extern void far *select_actor_item_by_mask();
extern int actor_minimum_value();
extern int visit_chained_owner_actions();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define action_z_nothing (*(char far * near *)((unsigned char near *)&nd005 + 16))
#define action_z_blocked (*(char far * near *)((unsigned char near *)&nd005 + 20))
#define action_z_no_hands ((char near *)&nd005 + 5518)
#define action_z_confused ((char near *)&nd005 + 5581)
#define action_z_no_charges ((char near *)&nd005 + 5602)
#define action_z_zero_charges ((char near *)&nd005 + 5628)
#else
static char action_z_nothing_text[] = "Nothing chosen.";
static char action_z_blocked_text[] =
    "Hey! NO horsing around near my stuff!";
static char far *action_z_nothing = action_z_nothing_text;
static char far *action_z_blocked = action_z_blocked_text;
static char action_z_no_hands[] = "You have no hands!";
static char action_z_confused[] = "too confused to zap!";
static char action_z_no_charges[] = "No charges on this puppy!";
static char action_z_zero_charges[] = "Zero charges left!";
#endif

int action_z(struct action_z_actor far *actor)
{
    struct action_z_effect far *effect;
    struct action_z_item far *item;
    if (actor == current_actor && (actor->flags & 4) != 0) {
        write_message_line(action_z_blocked);
        goto done;
    }
    if (find_record_by_key_8(actor->records, 0x89) != 0) {
        write_message_line(action_z_confused);
        goto done;
    }
    if (actor->hands == 0)
        goto no_hands;
    clear_screen_entries();
    item = select_actor_item_by_mask(actor, 0x8000);
    if (item == 0) {
        write_message_line(action_z_nothing);
        goto done;
    }
    effect = find_record_by_key_8(item->effects, 12);
    if (effect == 0) {
        write_message_line(action_z_no_charges);
        goto done;
    }
    if (effect->charges == 0) {
        write_message_line(action_z_zero_charges);
        actor->action_count += actor_minimum_value(actor) / 2 + 1;
    } else {
        visit_chained_owner_actions(item, 0x3fc);
        --effect->charges;
        actor->action_count += actor_minimum_value(actor);
    }
    return 1;

no_hands:
    write_message_line(action_z_no_hands);

done:
    return 0;
}

#undef current_actor
