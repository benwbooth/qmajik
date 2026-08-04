/* Actor-state preparation recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x10];
    void far *state_link;
    char unused_14[0x10];
    int accumulated_value;
    char unused_26[7];
    unsigned char flags;
};

#ifdef QMAJIK_ACTOR_PREP_TRANSLATION_UNIT
#define initialize_actor_state(actor) \
    update_actor_awareness((struct notice_actor far *)(actor))
#else
extern void initialize_actor_state(struct actor_record far *actor);
#endif
extern int actor_minimum_value();
extern int object_ai_turn(struct actor_record far *actor);

int prepare_actor_state(struct actor_record far *actor)
{
    register int result;

    if (actor->flags & 2) {
        initialize_actor_state(actor);
        actor->accumulated_value += actor_minimum_value(actor);
        return 0;
    }

    if (actor->state_link == 0)
        initialize_actor_state(actor);
    result = object_ai_turn(actor);
    return result;
}
