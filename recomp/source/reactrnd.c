#include "qapi.h"
#include "bestaddr.h"
#include "gstate.h"
/* Random visible-actor reaction recovered from MAJIK.EXE. */

/*
 * Twelve-byte bestiary kind entry (bestiary_data+0x313e); the far pointer at the
 * head of each stride is the kind's display name.
 */
struct reaction_actor_definition {
    char far *description;                /* the kind's display name */
    char stride_tail[8];                  /* remainder of the twelve-byte stride */
};

extern struct reaction_actor_definition far reaction_actor_definitions[];

#define reaction_definition_base \
    ((unsigned char far *)&bestiary_data + \
     QMAJIK_BESTIARY_KIND_TABLE_OFFSET - \
     QMAJIK_CREATURE_KIND_METADATA_BYTES)
extern char far shared_message_buffer[];
#define reaction_actor_definitions \
    ((struct reaction_actor_definition far *)reaction_definition_base)

#include "typeview.h"
#define reaction_scream \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_SCREAM_OFFSET))
#define reaction_twitch \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_TWITCH_OFFSET))
#define reaction_spin \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_SPIN_OFFSET))
#define reaction_jump \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_JUMP_OFFSET))
#define reaction_hiss \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_HISS_OFFSET))
#define reaction_growl \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_GROWL_OFFSET))
#define reaction_run \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_RUN_OFFSET))
#define reaction_sway \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_SWAY_OFFSET))
#define reaction_aggressive \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_AGGRESSIVE_OFFSET))
#define reaction_flinch \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_FLINCH_OFFSET))
#define reaction_tantrum \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_TANTRUM_OFFSET))
#define reaction_moan \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_MOAN_OFFSET))
#define reaction_charge \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_CHARGE_OFFSET))
#define reaction_messages \
    ((char far * near *)(QMAJIK_TYPE_BYTES + \
                         QMAJIK_TYPE_REACTION_POINTER_TABLE_OFFSET))
#define reaction_blocked_message \
    ((char near *)QMAJIK_TYPE_REACTION_BLOCKED_MESSAGE_ADDRESS)
#define reaction_distant_message \
    ((char near *)QMAJIK_TYPE_REACTION_DISTANT_MESSAGE_ADDRESS)
#define reaction_near_message \
    ((char near *)QMAJIK_TYPE_REACTION_NEAR_MESSAGE_ADDRESS)
#define reaction_message_buffer shared_message_buffer


/* Report a random reaction of a creature the hero's sight path reaches
   (never the hero itself).  The subject reads "The Human" when the
   creature carries a kind-0x43d effect and the hero has no kind-0x39
   effect, "It" when no unblocked line of sight exists, otherwise
   "The <kind name>".  One of thirteen reaction lines is appended; the
   scream / spin / growl / moan reactions (indexes 0, 2, 5, 11) also
   broadcast a position record around the creature. */
int visible_actor_reaction(qmajik_actor far *actor)
{
    register int choice;

    if (shared_game_state.hero != actor &&
        can_see_coordinate(shared_game_state.hero,
                                actor->row, actor->column) != 0) {
        if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CREATURE_DISGUISE) != 0 &&
            find_record_by_kind(shared_game_state.hero->effects,
                                QMAJIK_EFFECT_TRUE_SIGHT) == 0) {
            strcpy(shared_message_buffer, reaction_blocked_message);
        } else {
            if (find_visible_actor(
                    shared_game_state.hero->row,
                    shared_game_state.hero->column,
                    actor->row, actor->column) == 0) {
                strcpy(shared_message_buffer,
                       reaction_distant_message);
            } else {
                strcpy(shared_message_buffer, reaction_near_message);
                strcat(
                    shared_message_buffer,
                    reaction_actor_definitions[actor->kind_index].description);
            }
        }

        choice = random_below(13) - 1;
        strcat(shared_message_buffer, reaction_messages[choice]);
        if (choice == 0 || choice == 2 || choice == 5 || choice == 11)
            create_actor_position_record(actor);
        write_message_line(shared_message_buffer);
    }
    return 0;
}
