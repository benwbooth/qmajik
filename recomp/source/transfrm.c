/* Probabilistic actor transformation recovered from MAJIK.EXE. */

struct transformation_stats {
    char unused_00[6];
    unsigned char strength;
    char unused_07[5];
    unsigned char endurance;
    unsigned char agility;
    char unused_0e[0x0b];
    unsigned char speed;
};

struct transformation_actor {
    struct transformation_actor far *next;
    char unused_04[4];
    void far *records;
    char unused_0c[4];
    struct transformation_actor far *controller;
    struct transformation_stats far *stats;
    char unused_18[0x0f];
    unsigned char state;
    char unused_28[3];
    unsigned char row;
    unsigned char column;
    char unused_2d;
    unsigned char appearance;
};

struct transformation_record {
    char unused_00[0x12];
    int amount;
};

struct transformation_shared_state {
    char unused_0000[0x120];
    int transformation_chance;
    char unused_0122[0x1d];
    struct transformation_actor far *actor_head;
    struct transformation_actor far *current_actor;
};

extern struct transformation_shared_state shared_transformation_state;
extern char far transformation_message_buffer[];
extern struct transformation_record far *find_transformation_record(
    void far *records, int kind);
extern int random_transformation_below(int limit);
extern long transformation_position_difference(int first_row,
                                               int first_column,
                                               int second_row,
                                               int second_column);
extern char far *transformation_actor_name(
    struct transformation_actor far *actor);
extern void format_transformation_message(char far *buffer,
                                          char far *format,
                                          char far *name);
extern void display_transformation_message(char far *message);
extern void add_transformation_effect(struct transformation_actor far *actor,
                                      int kind, int first, int amount,
                                      int second, int third);
extern void refresh_transformed_actor(struct transformation_actor far *actor,
                                      int mode);

char transformation_format[] =
    "the %s gets hairier, faster and stronger!";

int transform_random_actors(void)
{
    struct transformation_actor far *actor;
    struct transformation_record far *record;

    if (shared_transformation_state.transformation_chance >= 10) {
        actor = shared_transformation_state.actor_head;
        while (actor != 0) {
            if (((record = find_transformation_record(actor->records, 0x1c))
                     == 0 || record->amount != 0x1b) &&
                (actor->state == 0 || actor->state == 2 ||
                 actor->state == 13 || actor->state == 14) &&
                shared_transformation_state.current_actor != actor &&
                random_transformation_below(100) <=
                    shared_transformation_state.transformation_chance) {
                if (transformation_position_difference(
                        shared_transformation_state.current_actor->row,
                        shared_transformation_state.current_actor->column,
                        actor->row, actor->column) != 0L) {
                    format_transformation_message(
                        transformation_message_buffer,
                        transformation_format,
                        transformation_actor_name(actor));
                    display_transformation_message(
                        transformation_message_buffer);
                }

                actor->appearance = 0x61;
                add_transformation_effect(actor, 0x1c, 0, 0x1b, 0, 0);
                add_transformation_effect(actor, 0x9c, 0, 1, 0, 0);
                actor->stats->speed = actor->stats->speed / 3 + 1;
                actor->stats->agility = actor->stats->agility << 1;
                actor->stats->strength = actor->stats->strength << 1;
                actor->stats->endurance = actor->stats->endurance << 1;
                actor->controller =
                    shared_transformation_state.current_actor;
                refresh_transformed_actor(actor, 1);
            }
            actor = actor->next;
        }
    }
    return 0;
}
