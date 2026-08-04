/* Phase-based actor turn and effect dispatch recovered from MAJIK.EXE. */

struct phase_stats {
    char unused_00[8];
    unsigned char hit_regeneration;
    unsigned char mana_regeneration;
    char unused_0a[4];
    int maximum_hit_points;
    int hit_points;
    unsigned char maximum_mana;
    unsigned char mana;
};

struct phase_record {
    struct phase_record far *next;
    char unused_04[4];
    int key_08;
    int handler;
    unsigned int flags;
    int key_0e;
};

struct phase_action {
    char unused_00[0x0c];
    int handler;
};

struct phase_actor {
    struct phase_actor far *next;
    char unused_04[4];
    struct phase_record far *records;
    char unused_0c[8];
    struct phase_stats far *stats;
    char unused_18[8];
    struct phase_action far *action;
    int phase;
    char unused_26[7];
    unsigned char flags;
};

typedef int (far *phase_handler)();

#ifdef QMAJIK_NATIVE_DATA_C041
#define phase_active_actor (*(struct phase_actor far * near *)QMAJIK_ND000_ADDRESS(309))
#define phase_actor_list (*(struct phase_actor far * near *)QMAJIK_ND000_ADDRESS(319))
#define phase_focus_actor (*(struct phase_actor far * near *)QMAJIK_ND000_ADDRESS(323))
#else
struct phase_actor far *phase_active_actor;
struct phase_actor far *phase_actor_list;
struct phase_actor far *phase_focus_actor;
#endif
extern unsigned char type_data_tail;
#define phase_handlers \
    ((phase_handler far *)(&type_data_tail + 1584U))

extern int random_below(int upper);
extern void draw_hit_points(struct phase_actor far *actor);
extern void draw_mana(struct phase_actor far *actor);
extern void far *find_record_by_key_14();
extern int remove_actor_effect_chain();
extern int player_input_loop();
extern int prepare_actor_state();
extern int write_message_line(char far *message);
extern int actor_minimum_value();

#ifdef QMAJIK_NATIVE_DATA_C041
#define phase_progress_message ((char near *)QMAJIK_ND000_ADDRESS(365))
#else
char phase_progress_message[] = "monclock not incd";
#endif

int run_phase_turns(int phase)
{
    struct phase_actor far *actor;
    struct phase_record far *record;
    struct phase_record far *next;
    int player_result;
    register int handler_result;
    register int focus_hit_points;

    player_result = 0;
    actor = phase_actor_list;
    while (actor != 0) {
        if (actor->phase == phase) {
            handler_result = 0;
            phase_active_actor = actor;

        if (random_below(10) < 2) {
            actor->stats->hit_points +=
                actor->stats->hit_regeneration / 6 + 1;
            actor->stats->hit_points =
                actor->stats->hit_points > actor->stats->maximum_hit_points
                    ? actor->stats->maximum_hit_points
                    : actor->stats->hit_points;
            if (actor == phase_focus_actor)
                draw_hit_points(actor);
        }

        if (random_below(10) < 2) {
            actor->stats->mana +=
                actor->stats->mana_regeneration / 6 + 1;
            actor->stats->mana =
                actor->stats->mana > actor->stats->maximum_mana
                    ? actor->stats->maximum_mana
                    : actor->stats->mana;
            if (actor == phase_focus_actor)
                draw_mana(actor);
        }

        focus_hit_points = phase_focus_actor->stats->hit_points;
        if ((record = (struct phase_record far *)find_record_by_key_14(
                 actor->records, 0x3fe)) != 0) {
            do {
                next = record;
                while ((next->flags & 1) != 0)
                    next = next->next;
                next = next->next;

                if (record->handler != 0 &&
                    (handler_result = phase_handlers[record->handler](
                         actor, record)) != 0)
                    break;
                if (handler_result != 0 && record->flags != 0x80)
                    remove_actor_effect_chain(actor, record);
                record = (struct phase_record far *)find_record_by_key_14(next, 0x3fe);
            } while (record != 0);
        }

        if (handler_result == 0) {
            if ((record = (struct phase_record far *)find_record_by_key_14(
                     actor->records, 0x414)) == 0) {
                if ((actor->flags & 4) != 0) {
                    if (actor->action != 0)
                        handler_result =
                            phase_handlers[actor->action->handler](actor);
                    goto action_complete;
                } else {
                    if (actor != phase_focus_actor)
                        goto creature_turn;
                    player_result = player_input_loop(actor);
actor_turn_complete:
                    if (phase_focus_actor->stats->hit_points !=
                        focus_hit_points) {
                        draw_hit_points(phase_focus_actor);
                        focus_hit_points =
                            phase_focus_actor->stats->hit_points;
                    }
                    goto action_complete;
creature_turn:
                    prepare_actor_state(actor);
                    goto actor_turn_complete;
                }
            } else {
                if ((actor->flags & 4) == 0)
                    goto record_condition;
                if (actor->action == 0)
                    goto record_condition;
                handler_result =
                    phase_handlers[actor->action->handler](actor);
                goto record_condition;
record_loop:
                    next = record->next;
                    if (record->handler != 0 &&
                        (handler_result = phase_handlers[record->handler](
                             actor, record)) != 0)
                        goto action_complete;
                    record = (struct phase_record far *)find_record_by_key_14(next, 0x414);
                    if (record == 0)
                        goto action_complete;
record_condition:
                if (handler_result == 0)
                    goto record_loop;
            }

action_complete:
            if (phase_focus_actor->stats->hit_points != focus_hit_points) {
                draw_hit_points(phase_focus_actor);
                focus_hit_points = phase_focus_actor->stats->hit_points;
            }
        }

            if (actor != 0 && player_result == 0 &&
                (actor->flags & 0x80) == 0 && actor->phase == phase) {
                write_message_line(phase_progress_message);
                actor->phase += actor_minimum_value(actor);
            }
            actor = phase_actor_list;
        } else {
            actor = actor->next;
        }
    }
    return 0;
}
