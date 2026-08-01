/* General map-cell record amount update recovered from MAJIK.EXE. */

struct amount_record {
    char unused_00[0x12];
    unsigned int amount;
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
extern int position_is_valid(int row, int column);
extern struct amount_record far *find_record(void far *records, int kind);
extern struct amount_record far *create_word_record(
    int value_4, int value_8, int value_9, int value_7, int value_5);
extern void add_record_to_cell(int row, int column,
                               struct amount_record far *record);
extern void remove_record_from_cell(int row, int column,
                                    struct amount_record far *record);

int update_cell_record_amount(int row, int column, int kind,
                              unsigned int scale, unsigned int amount)
{
    struct amount_record far *record;

    if (position_is_valid(row, column) != 0) {
        record = find_record(
            object_table[
                shared_map_state.map_cells[row][column].object_index],
            kind);
        if (record == 0) {
            record = create_word_record(kind, 0, 0, 0, 0);
            add_record_to_cell(row, column, record);
        }
        if (record != 0) {
            record->amount += scale * amount;
            if (record->amount == 0)
                remove_record_from_cell(row, column, record);
        }
        shared_map_state.display_cells[row][column].flags |= 1;
    }
    return 0;
}
