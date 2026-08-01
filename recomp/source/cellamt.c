/* Map-cell amount record updates recovered from MAJIK.EXE. */

struct source_record {
    char unused_00[0x12];
    unsigned int amount;
};

struct amount_record {
    char unused_00[0x12];
    int amount;
};

struct map_cell {
    char unused_00[4];
    int object_index;
    char unused_06[2];
};

typedef struct map_cell map_row[50];

struct display_cell {
    unsigned char symbol;
    unsigned char flags;
};

typedef struct display_cell display_row[50];

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
    char unused_010c[0x2f];
    display_row far *display_cells;
};

extern struct shared_map_state_record shared_map_state;
extern void far * far *object_table;
extern struct amount_record far *find_record(void far *records, int kind);
extern struct amount_record far *create_word_record(
    int value_4, int value_8, int value_9, int value_7, int value_5);
extern void add_record_to_cell(int row, int column,
                               struct amount_record far *record);

int add_cell_amount(struct source_record far *source, int row, int column)
{
    struct amount_record far *record;

    shared_map_state.display_cells[row][column].flags |= 1;
    if ((record = find_record(
             object_table[
                 shared_map_state.map_cells[row][column].object_index],
             0x25)) != 0) {
        record->amount += source->amount;
    } else {
        record = create_word_record(0x25, 0, source->amount, 0, 0);
        add_record_to_cell(row, column, record);
    }
    return 1;
}

int subtract_cell_amount(struct source_record far *source,
                         int row, int column)
{
    struct amount_record far *record;

    shared_map_state.display_cells[row][column].flags |= 1;
    if ((record = find_record(
             object_table[
                 shared_map_state.map_cells[row][column].object_index],
             0x25)) != 0) {
        record->amount += source->amount * -1;
    } else {
        record = create_word_record(0x25, 0,
                                    source->amount * -1, 0, 0);
        add_record_to_cell(row, column, record);
    }
    return 1;
}
