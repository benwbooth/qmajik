#include "gstate.h"
/* Random visible-actor reaction recovered from MAJIK.EXE. */

struct reaction_actor {
    char unused_00[8];
    void far *items;
    char unused_0c[0x1b];
    unsigned char kind;
    char unused_28[3];
    unsigned char row;
    unsigned char column;
};

struct reaction_actor_definition {
    char far *description;
    char unused_04[8];
};

struct reaction_shared_state {
    char unused_0000[0x143];
    struct reaction_actor far *current_actor;
};

extern struct reaction_shared_state shared_reaction_state;
extern struct reaction_actor_definition far reaction_actor_definitions[];

extern unsigned char nd004;
#define reaction_definition_base ((unsigned char far *)&nd004 + 0x313e)
extern char far shared_message_buffer[];
#define shared_reaction_state \
    (*(struct reaction_shared_state far *)QMAJIK_GAME_DATA_BASE)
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
#else
char reaction_message_buffer[157];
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
char reaction_message_buffer[157];
#endif

extern int path_reaches_coordinate();
extern void far *find_record_by_key_8();
extern int find_visible_actor(int first_row, int first_column,
                              int second_row, int second_column);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern int random_below(int limit);
extern int create_actor_position_record();
extern int write_message_line(char far *message);

int visible_actor_reaction(struct reaction_actor far *actor)
{
    register int choice;

    if (shared_reaction_state.current_actor != actor &&
        path_reaches_coordinate(shared_reaction_state.current_actor,
                                actor->row, actor->column) != 0) {
        if (find_record_by_key_8(actor->items, 0x43d) != 0 &&
            find_record_by_key_8(shared_reaction_state.current_actor->items,
                                 0x39) == 0) {
            strcpy(shared_message_buffer, reaction_blocked_message);
        } else {
            if (find_visible_actor(
                    shared_reaction_state.current_actor->row,
                    shared_reaction_state.current_actor->column,
                    actor->row, actor->column) == 0) {
                strcpy(shared_message_buffer,
                       reaction_distant_message);
            } else {
                strcpy(shared_message_buffer, reaction_near_message);
                strcat(
                    shared_message_buffer,
                    reaction_actor_definitions[actor->kind].description);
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
