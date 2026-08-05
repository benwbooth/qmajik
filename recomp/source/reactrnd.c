#include "qapi.h"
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

extern unsigned char bestiary_data;
#define reaction_definition_base \
    ((unsigned char far *)&bestiary_data + \
     QMAJIK_BESTIARY_KIND_TABLE_OFFSET - \
     QMAJIK_CREATURE_KIND_METADATA_BYTES)
extern char far shared_message_buffer[];
#define reaction_actor_definitions \
    ((struct reaction_actor_definition far *)reaction_definition_base)

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define reaction_scream ((char far *)(QMAJIK_TYPE_BYTES + 9472))
#define reaction_twitch ((char far *)(QMAJIK_TYPE_BYTES + 9489))
#define reaction_spin ((char far *)(QMAJIK_TYPE_BYTES + 9509))
#define reaction_jump ((char far *)(QMAJIK_TYPE_BYTES + 9528))
#define reaction_hiss ((char far *)(QMAJIK_TYPE_BYTES + 9544))
#define reaction_growl ((char far *)(QMAJIK_TYPE_BYTES + 9552))
#define reaction_run ((char far *)(QMAJIK_TYPE_BYTES + 9560))
#define reaction_sway ((char far *)(QMAJIK_TYPE_BYTES + 9584))
#define reaction_aggressive ((char far *)(QMAJIK_TYPE_BYTES + 9606))
#define reaction_flinch ((char far *)(QMAJIK_TYPE_BYTES + 9624))
#define reaction_tantrum ((char far *)(QMAJIK_TYPE_BYTES + 9634))
#define reaction_moan ((char far *)(QMAJIK_TYPE_BYTES + 9652))
#define reaction_charge ((char far *)(QMAJIK_TYPE_BYTES + 9668))
#define reaction_messages ((char far * near *)(QMAJIK_TYPE_BYTES + 6553))
#define reaction_blocked_message ((char near *)9677)
#define reaction_distant_message ((char near *)9687)
#define reaction_near_message ((char near *)9690)
#ifdef QMAJIK_TYPEDATA_INTERNAL
#define reaction_message_buffer shared_message_buffer
#endif
#else
char reaction_scream[] = " screams in pain";
char reaction_twitch[] = " jerks and twitches";
char reaction_spin[] = " spins and shrieks";
char reaction_jump[] = " jumps in anger";
char reaction_hiss[] = " hisses";
char reaction_growl[] = " growls";
char reaction_run[] = " considers running away";
char reaction_sway[] = " sways back and forth";
char reaction_aggressive[] = " looks aggressive";
char reaction_flinch[] = " flinches";
char reaction_tantrum[] = " throws a tantrum";
char reaction_moan[] = " moans in agony";
char reaction_charge[] = " charges";
char far *reaction_messages[] = {
    reaction_scream, reaction_twitch, reaction_spin, reaction_jump,
    reaction_hiss, reaction_growl, reaction_run, reaction_sway,
    reaction_aggressive, reaction_flinch, reaction_tantrum,
    reaction_moan, reaction_charge
};
char reaction_blocked_message[] = "The Human";
char reaction_distant_message[] = "It";
char reaction_near_message[] = "The ";
#endif

#if !defined(QMAJIK_TYPEDATA_EXTERNAL) || !defined(QMAJIK_TYPEDATA_INTERNAL)
char reaction_message_buffer[157];
#endif

#ifndef __clang__
extern int can_see_coordinate();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int find_visible_actor(int first_row, int first_column,
                              int second_row, int second_column);
#endif
#ifndef __clang__
extern int strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int strcat(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int create_actor_position_record();
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif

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
