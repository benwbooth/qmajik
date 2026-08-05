#include "qapi.h"
#include "gstate.h"
/* Summon-monster name selection recovered from MAJIK.EXE. */

#define named_selection_actor shared_game_state.focus_actor
extern unsigned char bestiary_data;
#define name_groups \
    ((qmajik_actor_kind far *) \
         ((unsigned char far *)&bestiary_data + \
          QMAJIK_BESTIARY_KIND_TABLE_OFFSET))
extern char far shared_message_buffer[];
#define shared_input_buffer shared_message_buffer
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern void read_text_input(char far *buffer);
#endif
#ifndef __clang__
extern int text_different(char far *left, char far *right);
#endif
#ifndef __clang__
extern void populate_actors(int group, int entry, int amount,
                            int enabled, int row, int column);
#endif

char named_selection_prompt[] = "summon monster: which one? ";
char named_selection_missing[] = "no such monster";

/* The summon-monster prompt: read a name, scan the twenty-three
   creature kinds' templates for it, and spawn magnitude-strength
   copies beside the acting creature. */
int summon_monster_by_name(qmajik_actor far *summoning_actor,
                       qmajik_pool_record far *effect)
{
    qmajik_actor_template far *templates;
    register int kind;
    register int variant;

    (void)summoning_actor;
    write_message_line(named_selection_prompt);
    read_text_input(shared_input_buffer);
    for (kind = 0; kind < QMAJIK_CREATURE_KIND_TABLE_ENTRIES; ++kind) {
        templates = name_groups[kind].variants;
        for (variant = 0;
             variant < name_groups[kind].variant_count; ++variant) {
            if (text_different(templates[variant].name,
                               shared_input_buffer) == 0) {
                populate_actors(kind, variant, effect->magnitude, 1,
                                named_selection_actor->row,
                                named_selection_actor->column);
                return 1;
            }
        }
    }
    write_message_line(named_selection_missing);
    return 1;
}

#undef name_groups
#undef named_selection_actor
