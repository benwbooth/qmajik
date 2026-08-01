struct view_record {
    char unused[0x2b];
    unsigned char row;
    unsigned char column;
};

int view_row;
int view_height;
int view_column;
int view_width;

int record_is_in_view(struct view_record far *record)
{
    return record->row >= view_row &&
           record->row < view_row + view_height &&
           record->column >= view_column &&
           record->column < view_column + view_width;
}

int position_is_in_view(int row, int column)
{
    return row >= view_row &&
           row < view_row + view_height &&
           column >= view_column &&
           column < view_column + view_width;
}

struct threshold_record {
    char unused[0x12];
    unsigned char threshold;
    char rest[0x0e];
};

int count_threshold_records(struct threshold_record far *record,
                            int threshold, int maximum)
{
    int count;

    for (count = 0; record->threshold <= threshold && count < maximum; ++count)
        ++record;
    return count;
}

struct mode_record {
    char unused[0x2d];
    unsigned char modes;
};

int select_record_mode(struct mode_record far *record, int mode)
{
    switch (mode) {
    case 1:
        record->modes |= 1;
        record->modes &= 0xfb;
        record->modes &= 0xfd;
        break;
    case 2:
        record->modes |= 2;
        record->modes &= 0xfb;
        record->modes &= 0xfe;
        break;
    case 4:
        record->modes |= 4;
        record->modes &= 0xfd;
        record->modes &= 0xfe;
        break;
    default:
        return 0;
    }
    return 0;
}

extern int direction_columns[];
extern int direction_rows[];

int offset_position(int row, int column, int far *answer_row,
                    int far *answer_column, int distance, int direction)
{
    *answer_row = direction_rows[direction] * distance + row;
    *answer_column = direction_columns[direction] * distance + column;
    if (*answer_row >= 99)
        *answer_row = 98;
    if (*answer_row <= 0)
        *answer_row = 1;
    if (*answer_column >= 49)
        *answer_row = 48;
    if (*answer_row <= 0)
        *answer_row = 1;
    return 0;
}
