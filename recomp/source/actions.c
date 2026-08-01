/* Search keyboard action recovered from MAJIK.EXE. */

struct search_stats {
    char unused_0000[7];
    unsigned char perception;
    char unused_0008[1];
    unsigned char luck;
};

struct search_actor {
    char unused_0000[0x14];
    struct search_stats far *stats;
    char unused_0018[0x13];
    unsigned char row;
    unsigned char column;
};

struct search_effect {
    char unused_0000[8];
    int revealed;
    char unused_000a[4];
    int state;
};

struct search_object {
    struct search_object far *next;
    char unused_0004[0x10];
    struct search_effect far *effects;
};

struct search_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct search_cell search_map_row[50];

struct search_visibility_cell {
    unsigned char value;
    unsigned char flags;
};

typedef struct search_visibility_cell search_visibility_row[50];

struct search_shared_state {
    char unused_0000[0x10];
    int column_delta[10];
    int row_delta[10];
    char unused_0038[0xd0];
    search_map_row far *map;
    char unused_010c[0x2f];
    search_visibility_row far *visibility;
};

extern struct search_shared_state glyph_shared;
extern struct search_object far * far *glyph_object_lists;

extern int position_in_bounds(int row, int column);
extern int total_actor_effect(struct search_actor far *actor,
                              int kind, int value);
extern int random_below(int upper);
extern struct search_effect far *find_record_by_key_8(void far *records,
                                                      int kind);
extern int write_message_line(char far *message);
extern int update_actor_rest(struct search_actor far *actor);

static char search_found_message[] = "you discover something hidden";

int action_s(struct search_actor far *actor)
{
    struct search_object far *object;
    struct search_effect far *effect;
    int column;
    register int direction;
    register int row;

    for (direction = 1; direction < 10; ++direction) {
        if (direction == 5)
            continue;
        row = actor->row + glyph_shared.row_delta[direction];
        column = actor->column + glyph_shared.column_delta[direction];
        if (position_in_bounds(row, column) != 0 &&
            (object = glyph_object_lists[
                glyph_shared.map[row][column].objects]) != 0) {
            if (random_below(100) <
                total_actor_effect(actor, 0x41e,
                                   actor->stats->perception) +
                total_actor_effect(actor, 0x41b, actor->stats->luck)) {
                while (object != 0) {
                    effect = find_record_by_key_8(object->effects, 0x55);
                    if (effect != 0) {
                        effect->revealed = 0;
                        effect->state = 0;
                        write_message_line(search_found_message);
                        glyph_shared.visibility[row][column].flags |= 1;
                    }
                    object = object->next;
                }
            }
        }
    }
    update_actor_rest(actor);
    return 1;
}
