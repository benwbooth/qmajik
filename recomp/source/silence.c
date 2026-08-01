/* Cell-applied silence effect recovered from MAJIK.EXE. */

struct map_cell {
    int object_index;
    int actor_index;
    int effect_index;
    int state;
};

typedef struct map_cell map_row[50];

struct actor_record {
    char unused_00[0x2d];
    unsigned char modes;
};

struct source_record {
    char unused_00[0x12];
    int value;
};

struct effect_record {
    struct effect_record far *next;
    char unused_04[4];
    int kind;
};

struct record_slot {
    void far *record;
};

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
    char unused_010c[0x37];
    struct actor_record far *current_actor;
};

struct shared_record_tables {
    char unused_0000[0x0e];
    struct record_slot far *actor_slots;
    struct record_slot far *effect_slots;
};

extern struct shared_map_state_record shared_map_state;
extern struct shared_record_tables shared_record_tables;
extern struct effect_record far *find_record_by_key_8(
    struct effect_record far *record, int kind);
extern struct effect_record far *create_word_record(
    int kind, int zero, int value, int mask, int flags);
extern void insert_record_at_cell(int row, int column,
                                  struct effect_record far *record);
extern void display_message(char far *message);
extern int select_record_mode(struct actor_record far *actor, int mode);

char silenced_message[] = "you are silenced!";
char muffled_spell_message[] = "the spellcast is muffled!";

int apply_cell_silence(struct source_record far *source,
                       int row, int column)
{
    struct effect_record far *effect;
    struct actor_record far *actor;

    if (shared_record_tables.effect_slots[
            shared_map_state.map_cells[row][column].effect_index].record != 0 &&
        find_record_by_key_8(
            (struct effect_record far *)shared_record_tables.effect_slots[
                shared_map_state.map_cells[row][column].effect_index].record,
            0x98) != 0)
        return 1;

    effect = create_word_record(0x98, 0, source->value, 0, 0);
    insert_record_at_cell(row, column, effect);

    actor = (struct actor_record far *)
        shared_record_tables.actor_slots[
            shared_map_state.map_cells[row][column].actor_index].record;
    if (actor != 0 && actor == shared_map_state.current_actor) {
        display_message(silenced_message);
        if ((actor->modes & 4) != 0) {
            select_record_mode(actor, 1);
            display_message(muffled_spell_message);
        }
    }
    return 1;
}
