#include "gstate.h"
/* Summon-monster name selection recovered from MAJIK.EXE. */

/* Creature record view (catalog 3); only the square is read. */
struct named_selection_actor {
    struct named_selection_actor far *next;
    struct named_selection_actor far *previous;
    void far *effects;              /* +0x08 */
    void far *owner;                /* +0x0c */
    void far *quarry;               /* +0x10 */
    void far *stats;                /* +0x14 */
    void far *spare_pointer_a;      /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                /* +0x1c */
    void far *spare_pointer_b;      /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 */
    char variant;                   /* +0x26 */
    char kind_index;                /* +0x27 */
    char level;                     /* +0x28 */
    char armour;                    /* +0x29 */
    char shield;                    /* +0x2a */
    unsigned char row;              /* +0x2b */
    unsigned char column;           /* +0x2c */
};

/* The summoning effect; its magnitude rides into populate_actors as
   the spawn strength. */
struct effect_record {
    struct effect_record far *next;
    struct effect_record far *previous;
    int kind;
    int handler;
    int flags;
    int tag;
    int strength;
    int magnitude;                  /* +0x12 spawn strength */
};

/* A fifty-byte creature variant template (catalog 5); its first field
   is the far pointer to the creature's name. */
struct name_entry {
    char far *name;
    char template_body[46];         /* the rest of the template */
};

/* A twelve-byte creature kind entry (catalog 5: the kind pointers at
   nd004+0x3144): the kind's templates and how many it has. */
struct name_group {
    struct name_entry far *templates;
    int template_count;
    char kind_fields[6];            /* the rest of the kind entry */
};

/* Game-state view (catalog 11). */
struct named_selection_shared_state {
    char game_state_head[0x135];
    struct named_selection_actor far *acting_creature;  /* +0x135 the summoner */
};

#define named_selection_shared \
    (*(struct named_selection_shared_state *)QMAJIK_GAME_DATA_BASE)
extern unsigned char nd004;
#define name_group_table_base ((unsigned char far *)&nd004 + 0x3144)
#define name_groups ((struct name_group far *)name_group_table_base)
extern char far shared_message_buffer[];
#define shared_input_buffer shared_message_buffer
extern int write_message_line();
extern void read_text_input(char far *buffer);
extern int text_different(char far *first, char far *second);
extern void populate_actors(int group, int entry, int amount,
                            int enabled, int row, int column);

char named_selection_prompt[] = "summon monster: which one? ";
char named_selection_missing[] = "no such monster";

/* The summon-monster prompt: read a name, scan the twenty-three
   creature kinds' templates for it, and spawn magnitude-strength
   copies beside the acting creature. */
int summon_monster_by_name(void far *unused_actor,
                       struct effect_record far *effect)
{
    struct name_entry far *templates;
    register int kind;
    register int variant;

    (void)unused_actor;
    write_message_line(named_selection_prompt);
    read_text_input(shared_input_buffer);
    for (kind = 0; kind < 23; ++kind) {
        templates = name_groups[kind].templates;
        for (variant = 0; variant < name_groups[kind].template_count; ++variant) {
            if (text_different(templates[variant].name,
                               shared_input_buffer) == 0) {
                populate_actors(kind, variant, effect->magnitude, 1,
                                named_selection_shared.acting_creature->row,
                                named_selection_shared.acting_creature->column);
                return 1;
            }
        }
    }
    write_message_line(named_selection_missing);
    return 1;
}
