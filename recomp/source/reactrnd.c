#include "gstate.h"
/* Random visible-actor reaction recovered from MAJIK.EXE. */

/* Creature-record view (catalog 3); the reacting creature. */
struct reaction_actor {
    struct reaction_actor far *next;      /* +0x00 chain link */
    struct reaction_actor far *previous;  /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 28-byte stats/kind block */
    void far *spare_pointer_a;            /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                      /* +0x1c sixteen equipment-slot pointers */
    void far *spare_pointer_b;            /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                     /* +0x24 action cost banked instead of acting */
    unsigned char variant;                /* +0x26 variant template it was made from */
    unsigned char kind_index;             /* +0x27 creature-kind index into the bestiary */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
};

/*
 * Twelve-byte bestiary kind entry (nd004+0x313e); the far pointer at the
 * head of each stride is the kind's display name.
 */
struct reaction_actor_definition {
    char far *description;                /* the kind's display name */
    char stride_tail[8];                  /* remainder of the twelve-byte stride */
};

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct reaction_shared_state {
    char game_state_head[0x135];          /* view metrics, tables, queues — unread here */
    void far *acting_creature;            /* +0x135 creature whose turn is being taken */
    int message_line;                     /* +0x139 which message line is next */
    void far *screen_cells;               /* +0x13b screen/terrain grid pointer */
    void far *creature_list;              /* +0x13f head of the creature chain */
    struct reaction_actor far *hero;      /* +0x143 the hero pointer */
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

/* Report a random reaction of a creature the hero's sight path reaches
   (never the hero itself).  The subject reads "The Human" when the
   creature carries a kind-0x43d effect and the hero has no kind-0x39
   effect, "It" when no unblocked line of sight exists, otherwise
   "The <kind name>".  One of thirteen reaction lines is appended; the
   scream / spin / growl / moan reactions (indexes 0, 2, 5, 11) also
   broadcast a position record around the creature. */
int visible_actor_reaction(struct reaction_actor far *actor)
{
    register int choice;

    if (shared_reaction_state.hero != actor &&
        path_reaches_coordinate(shared_reaction_state.hero,
                                actor->row, actor->column) != 0) {
        if (find_record_by_key_8(actor->effects, 0x43d) != 0 &&
            find_record_by_key_8(shared_reaction_state.hero->effects,
                                 0x39) == 0) {
            strcpy(shared_message_buffer, reaction_blocked_message);
        } else {
            if (find_visible_actor(
                    shared_reaction_state.hero->row,
                    shared_reaction_state.hero->column,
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
