/* Small game-owned leaf routines recovered directly from MAJIK.EXE. */

int clamp_panel_row(int value)
{
    value = value < 0 ? 0 : value;
    value = value > 34 ? 34 : value;
    return value;
}

int clamp_panel_column(int value)
{
    value = value < 0 ? 0 : value;
    value = value > 76 ? 76 : value;
    return value;
}

int clear_bytes(char far *where, int count)
{
    int index;

    for (index = 0; index < count; ++index) {
        *where = 0;
        ++where;
    }
    return 0;
}

int clamp_map_row(int value)
{
    value = value < 0 ? 0 : value;
    value = value > 99 ? 99 : value;
    return value;
}

int clamp_map_column(int value)
{
    value = value < 0 ? 0 : value;
    value = value > 49 ? 49 : value;
    return value;
}

int copy_text(char far *destination, char far *source)
{
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}

int append_text(char far *destination, char far *source)
{
    while (*destination != 0)
        ++destination;
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}

struct value_record {
    char unused[0x12];
    int value;
};

int record_value_plus(int unused_1, int unused_2,
                      struct value_record far *record, int amount)
{
    return record->value + amount;
}

int text_length(char far *text)
{
    int length;

    length = 0;
    while (*text != 0) {
        ++length;
        ++text;
    }
    return length;
}

int text_different(char far *left, char far *right)
{
    while (*left != 0) {
        if (*left != *right)
            goto different;
        ++left;
        ++right;
    }
    if (*right == 0)
        return 0;
different:
    return 1;
}

int position_in_bounds(int row, int column)
{
    return column <= 48 && column >= 1 && row <= 98 && row >= 1;
}

struct map_cell {
    char unused[6];
    int state;
};

struct map_row {
    struct map_cell cells[50];
};

extern struct map_row far *map_grid;

int set_cell_state(int row, int column)
{
    map_grid[row].cells[column].state = 2;
    return 0;
}

struct flag_record {
    char before_flags[0x2d];
    unsigned char flags;
    char before_other_flags[2];
    unsigned char other_flags;
};

int clear_other_flags(struct flag_record far *record, unsigned char mask)
{
    if ((record->flags & 0x80) == 0)
        record->other_flags &= ~mask;
    return 1;
}

extern int random_below(int upper);

int add_random_rolls(int base, int rolls, int sides)
{
    int index;
    int total;

    total = 0;
    if (sides == 0)
        return base;
    for (index = 0; index < rolls; ++index)
        total += random_below(sides);
    return base + total;
}

extern void start_tone(int frequency);
extern void delay_ms(int milliseconds);
extern void stop_tone(void);

int play_tone_sweep(int frequency, int end, int duration, int step)
{
    for (; frequency < end; frequency = frequency + step) {
        start_tone(frequency);
        delay_ms(duration);
    }
    stop_tone();
    return 0;
}

int play_alternating_tones(int first, int second, int duration, int repeats)
{
    int index;

    for (index = 0; index < repeats; ++index) {
        start_tone(first);
        delay_ms(duration);
        start_tone(second);
        delay_ms(duration);
    }
    stop_tone();
    return 0;
}

int randomize_text(char far *text)
{
    int index;

    for (index = 0; text[index] != 0; ++index) {
        text[index] = (char)random_below(58) + '@';
    }
    return 0;
}

extern void remove_at(int row, int column);

int decay_record(int row, int column, struct value_record far *record)
{
    record->value -= record->value / 10;
    if (record->value <= 0)
        remove_at(row, column);
    return 1;
}

struct pointer_flags {
    char unused[0x0e];
    void far *large;
    void far *medium;
    void far *small;
    int extra;
};

unsigned pointer_flag_mask(struct pointer_flags far *record)
{
    unsigned answer;

    answer = 0;
    if (record->small != 0)
        answer |= 0x001;
    if (record->medium != 0)
        answer |= 0x010;
    if (record->large != 0)
        answer |= 0x100;
    if (record->extra != 0)
        answer |= 0x200;
    return answer;
}
