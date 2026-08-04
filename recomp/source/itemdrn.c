#include "gstate.h"
/* Item-gated actor vitality drain recovered from MAJIK.EXE. */

struct actor_status {
    char unused_00[0x10];
    int vitality;
};

struct item_drain_actor {
    char unused_00[8];
    void far *items;
    char unused_0c[8];
    struct actor_status far *status;
};

struct item_drain_effect {
    char unused_00[8];
    int kind;
};

struct item_drain_shared_state {
    char unused_0000[0x135];
    struct item_drain_actor far *focus;
    char unused_0139[10];
    struct item_drain_actor far *current_actor;
};

#define item_drain_shared \
    (*(struct item_drain_shared_state *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define shared_message_buffer shared_message_buffer
extern void far *find_record_by_key_8(void far *records, int kind);
extern int strcat();

char item_drain_prefix[] = "the monster screams in rage at the ";
char item_drain_first[] = "holyness";
char item_drain_second[] = "unholyness";
char item_drain_death[] = "it is banished!";

int apply_item_vitality_drain(struct item_drain_actor far *actor,
                              struct item_drain_effect far *effect)
{
    register int item_kind;

    if (effect->kind == 0x3e)
        item_kind = 0x7d;
    else
        item_kind = 0xa4;

    if (find_record_by_key_8(actor->items, item_kind) != 0) {
        if (item_drain_shared.focus == item_drain_shared.current_actor) {
            sprintf(shared_message_buffer, item_drain_prefix);
            if (item_kind == 0x7d)
                strcat(shared_message_buffer, item_drain_first);
            else
                strcat(shared_message_buffer, item_drain_second);
            write_message_line(shared_message_buffer);
        }
        actor->status->vitality -= actor->status->vitality / 6 + 1;
        if (actor->status->vitality < 0) {
            write_message_line(item_drain_death);
            destroy_actor(actor);
            return 1;
        }
    }
    return 0;
}
