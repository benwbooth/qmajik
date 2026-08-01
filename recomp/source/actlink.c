/* Current-actor linked-target placement recovered from MAJIK.EXE. */

struct linked_target {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
};

struct target_links {
    struct linked_target far *primary;
    struct linked_target far *secondary;
    struct linked_target far *tertiary;
};

struct actor_record {
    char unused_00[0x1c];
    struct target_links far *targets;
    char unused_20[0x0b];
    unsigned char row;
    unsigned char column;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern int target_has_property(struct linked_target far *target, int property);
extern void place_linked_target(int row, int column,
                                struct linked_target far *target);

struct behavior_actor {
    char unused_00[8];
    void far *records;
    char unused_0c[4];
    void far *detect_target;
};

extern void far *find_first_by_primary_word(void far *records, int kind);
extern int object_wander_random_direction(struct behavior_actor far *actor,
                                          void far *record);
extern void far *create_actor_behavior_record(
    struct behavior_actor far *actor, int kind, int first, int second,
    int secondary, int payload);
extern void object_pursue_target_step(struct behavior_actor far *actor,
                                     void far *record);

int confused_wander_or_pursue_tick(struct behavior_actor far *actor,
                                   void far *record)
{
    if (find_first_by_primary_word(actor->records, 0x89) != 0)
        return object_wander_random_direction(actor, record);

    if (actor->detect_target != 0) {
        record = create_actor_behavior_record(actor, 0x1a, 0, 0,
                                              0x414, 0xa6);
        object_pursue_target_step(actor, record);
        return 1;
    }
    return 0;
}

int place_current_linked_target(struct actor_record far *actor)
{
    struct linked_target far *target;

    if (shared_actor_state.current_actor == actor) {
        target = actor->targets->primary;
        if (target != 0) {
            if (target_has_property(target, 0x3eb) == 0) {
                actor->targets->primary = 0;
                if (actor->targets->secondary == target)
                    actor->targets->secondary = 0;
            } else {
                target = 0;
            }
        }
        if (target == 0) {
            target = actor->targets->secondary;
            if (target_has_property(target, 0x3eb) != 0)
                return 0;
            if (actor->targets->secondary == actor->targets->tertiary) {
                if (target_has_property(target, 0x3ea) != 0)
                    return 0;
                actor->targets->tertiary = 0;
            }
            actor->targets->secondary = 0;
        }
        if (target != 0) {
            target->row = actor->row;
            target->column = actor->column;
            target_has_property(target, 0x3ee);
            place_linked_target(actor->row, actor->column, target);
        }
    }
    return 0;
}
