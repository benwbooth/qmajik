#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "legacyio.h"
/* Definition-driven spell effect and feedback recovered from MAJIK.EXE. */

enum spell_effect_rule {
    SPELL_INTERRUPTED_STATE = 1,
    SPELL_DURATION_BASE = 10,
    SPELL_EFFECT_HANDLER = 139,
    SPELL_EXPIRY_CALLBACK = 142
};

extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define spell_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define shared_spell_state shared_game_state
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
#ifndef __clang__
extern int handle_spoken_command(qmajik_actor far *actor,
                                 char far *command);
#endif
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifndef __clang__
extern int create_event_record();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char spell_message_buffer[157];
char spell_command_die[] = "a command is spoken: DIE!";
char spell_command_give_up[] = "a command is spoken: GIVE UP!";
char spell_command_halt[] = "a command is spoken: HALT!";
char spell_interrupted_message[] = "the spellcast is interrupted";
char spell_player_format[] = "you feel %s";
char spell_actor_format[] = "the %s feels %s";
#endif

/* Spoken-command variants may be resisted. Any target caught casting is
   interrupted and charged a move; the ordinary effect then expires after
   its amount-scaled definition duration and reports the definition text. */
int apply_definition_spell(qmajik_actor far *actor,
                           qmajik_pool_record far *source)
{
    qmajik_pool_record far *spell;
    register unsigned int definition;

    switch (source->kind) {
    case QMAJIK_COMMAND_DIE_EFFECT:
        if (handle_spoken_command(actor, spell_command_die) == 1)
            return 1;
        break;
    case QMAJIK_COMMAND_GIVE_UP_EFFECT:
        if (handle_spoken_command(actor, spell_command_give_up) == 1)
            return 1;
        break;
    case QMAJIK_COMMAND_HALT_EFFECT:
        if (handle_spoken_command(actor, spell_command_halt) == 1)
            return 1;
        break;
    }

    if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
        write_message_line(spell_interrupted_message);
        set_record_state(actor, SPELL_INTERRUPTED_STATE);
        actor->stored_moves += pace_after_effects(actor);
    }

    definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    spell = prepend_effect_record(actor, definition, 0, source->magnitude,
                               QMAJIK_TAG_ACTION_PHASE,
                               SPELL_EFFECT_HANDLER);
    create_event_record(0, actor, 0, 0, spell,
                   source->magnitude * QMAJIK_ACTION_DURATION_SCALE(
                       &spell_definitions[definition]) +
                       SPELL_DURATION_BASE,
                   SPELL_EXPIRY_CALLBACK, 0);

    if (shared_spell_state.hero == actor) {
        sprintf(spell_message_buffer, spell_player_format,
                             spell_definitions[definition].gone_text);
    } else {
        sprintf(spell_message_buffer, spell_actor_format,
                             describe_related_owner(actor),
                             spell_definitions[definition].gone_text);
    }
    write_message_line(spell_message_buffer);
    return 1;
}
