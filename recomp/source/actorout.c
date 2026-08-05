#include "qapi.h"
#include "gstate.h"
/* Record destruction, its message, and name-slot cleanup recovered from MAJIK.EXE. */

extern unsigned char item_definition_data;
/* Far-pointer table at item_definition_data+16944 (flat 0x44D10): each slot addresses a
   forty-byte player-given-name block, indexed by a name effect's magnitude. */
#define effect_action_table \
    ((void far * far *) \
        (&item_definition_data + QMAJIK_ITEM_NAME_SLOT_TABLE_OFFSET))
#ifndef __clang__
extern int detach_object_chain();
#endif
#ifndef __clang__
extern int can_see_coordinate();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern char far *format_item_display_name();
#endif
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#else
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#endif
#ifndef __clang__
extern int clear_bytes();
#endif
#ifndef __clang__
extern int release_item_chain();
#endif

char actor_removal_prefix[] = "The";
char actor_removal_suffix[] = " is destroyed";
#ifndef actor_removal_message
extern char far shared_message_buffer[];
#define actor_removal_message shared_message_buffer
#endif

/* Destroy a record and everything chained behind it: detach it from its
   square when it stands on one, announce "The <name> is destroyed" when
   asked to and the hero has line of sight, blank the forty-byte name slot
   of every chained record that carries a name-slot effect, and hand
   the whole chain back to the pool.  A freed record (+0x10 flags == 0x80)
   is left alone. */
void far *remove_actor_record(qmajik_item far *actor,
                              void far *announce_source)
{
    qmajik_item far *cursor;
    qmajik_pool_record far *effect;

    if (actor->flags == QMAJIK_RECORD_FREED)
        return 0;

    if (actor->row != 0 && actor->column != 0)
        detach_object_chain(actor);

    if (announce_source != 0 &&
        can_see_coordinate(shared_game_state.hero,
                      actor->row, actor->column) != 0) {
        strcpy(actor_removal_message,
                            actor_removal_prefix);
        strcat(actor_removal_message, format_item_display_name(actor));
        strcat(actor_removal_message,
                             actor_removal_suffix);
        write_message_line(actor_removal_message);
    }

    cursor = actor;
    while (cursor != 0) {
        if ((effect = find_record_by_kind(
                 cursor->effects, QMAJIK_EFFECT_NAME_SLOT)) != 0)
            clear_bytes(effect_action_table[effect->magnitude],
                        QMAJIK_ITEM_NAME_BYTES);
        cursor = cursor->next;
    }
    release_item_chain(actor);
    return 0;
}
