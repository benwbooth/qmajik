/* Full-screen monster status display and condition listing. */

struct status_record {
    struct status_record far *next;
    char unused_04[4];
    int kind;
    char unused_0a[8];
    int amount;
};

struct status_statistics {
    unsigned char maximum_attributes[6];
    unsigned char current_attributes[6];
    unsigned char hit_seed;
    unsigned char damage_seed;
    int maximum_health;
    int health;
    unsigned char maximum_mana;
    unsigned char mana;
    char unused_14[4];
    unsigned char speed;
    char unused_19;
    unsigned char seeing;
};

struct status_actor {
    char unused_00[8];
    struct status_record far *records;
    char unused_0c[8];
    struct status_statistics far *statistics;
    char unused_18[0x0e];
    unsigned char subtype;
    unsigned char class_number;
    unsigned char level;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    unsigned char glyph;
    char unused_2f;
    unsigned char state_flags;
};

struct status_layout {
    char unused_000[0x971];
    int row_mode;
    char unused_973[0x20];
    int column_scale;
    char unused_995[8];
    int view_plane;
    char unused_99f[4];
    int title_scale;
    char unused_9a5[4];
    int row_scale;
};

struct status_shared_state {
    char unused_000[0x143];
    struct status_actor far *focus;
};

struct status_class {
    char far *name;
    char unused_04[0x2e];
};

struct status_species_group {
    char far *species_name;
    char unused_04[2];
    struct status_class far *classes;
    char unused_0a[2];
};

struct status_descriptor {
    char unused_00[0x1b];
    char far *name;
    char unused_1f[2];
};

struct status_flag_condition {
    unsigned int mask;
    unsigned int descriptor;
};

extern struct status_layout status_layout;
extern struct status_shared_state status_shared;
extern struct status_species_group far status_species_groups[];
extern struct status_descriptor far status_descriptors[];
extern char far status_message_buffer[];

char status_title[] = "MONSTER STATUS";
char status_current_maximum[] = "CUR/MAX";
char status_continue[] = "  any key to continue";
char status_row_format[] = "%s:%s %d/%d";
char status_species_format[] = "SPECIE:    %s";
char status_disguise_species[] = "Human";
char status_type_format[] = "TYPE:      %s";
char status_disguise_type[] = "townsperson";
char status_level_format[] = "LEVEL:     %d";
char status_alignment_format[] = "ALIGNMENT: %s";
char status_condition_label[] = "CONDITION: ";
char status_wrapped_format[] = "%s,";
char status_comma[] = ",";
char status_hungry[] = "hungry";

char status_name_strength[] = "strength";
char status_name_dexterity[] = "dexterity";
char status_name_constitution[] = "constitution";
char status_name_intelligence[] = "intelligence";
char status_name_wisdom[] = "wisdom";
char status_name_charisma[] = "charisma";
char status_name_to_hit[] = "to hit";
char status_name_to_damage[] = "to damage";
char status_name_hit_points[] = "hit points";
char status_name_mana[] = "mana";
char status_name_speed[] = "speed";
char status_name_seeing[] = "seeing";

char far *status_stat_names[12] = {
    status_name_strength,
    status_name_dexterity,
    status_name_constitution,
    status_name_intelligence,
    status_name_wisdom,
    status_name_charisma,
    status_name_to_hit,
    status_name_to_damage,
    status_name_hit_points,
    status_name_mana,
    status_name_speed,
    status_name_seeing
};

unsigned int status_attribute_keys[8] = {
    0x406, 0x41e, 0x461, 0x41b, 0x460, 0x462, 0x408, 0x409
};

unsigned int status_effect_keys[30] = {
    0x000, 0x030, 0x038, 0x04a, 0x04b, 0x04c, 0x000, 0x000,
    0x089, 0x07f, 0x080, 0x000, 0x086, 0x000, 0x087, 0x08f,
    0x000, 0x000, 0x097, 0x8014, 0x009, 0x01d, 0x02a, 0x032,
    0x041, 0x050, 0x05e, 0x07e, 0x05d, 0x0a8
};

struct status_flag_condition status_flag_conditions[7] = {
    {0x0008, 0x8082},
    {0x0010, 0x809c},
    {0x0020, 0x8041},
    {0x0040, 0x8042},
    {0x0010, 0x8055},
    {0x0020, 0x8057},
    {0x0080, 0x808a}
};

unsigned int status_effect_descriptors[30] = {
    138, 11, 71, 31, 70, 29, 65, 66, 139, 6,
    7, 130, 131, 85, 132, 24, 87, 156, 113, 20,
    99, 23, 102, 30, 100, 101, 127, 128, 162, 170
};

extern void clear_status_screen(void);
extern void draw_status_border(void);
extern void set_status_text_parameter(int parameter);
extern void set_status_color(int color, int parameter);
extern void draw_status_rectangle(int first_x, int first_y,
                                  int second_x, int second_y);
extern void move_status_cursor(int column, int row);
extern void render_status_text(int parameter, char far *text);
extern int status_attribute_sum(struct status_actor far *actor,
                                int key, int seed);
extern int status_effective_speed(struct status_actor far *actor);
extern unsigned int status_string_length(char far *text);
extern void format_status_message(char far *destination,
                                  char far *format, ...);
extern void copy_status_message(char far *destination, char far *source);
extern void append_status_message(char far *destination, char far *source);
extern struct status_record far *find_status_record(
    struct status_record far *records, int key);
extern void expire_status_record(struct status_actor far *actor,
                                 struct status_record far *record);
extern char far *status_alignment_name(struct status_actor far *actor);
extern void echo_status_key(void);

int draw_monster_status_screen(struct status_actor far *subject)
{
    unsigned char far *statp;
    int first_value;
    int second_value;
    unsigned int padding;
    int species_known;
    int flag_value;
    struct status_class far *classp;
    struct status_record far *found;
    char scratch[36];
    register unsigned int stat_index;
    register int row_indent;

    clear_status_screen();
    draw_status_border();
    set_status_text_parameter(status_layout.view_plane);
    set_status_color(1, status_layout.view_plane);

    if (status_layout.row_mode == 1)
        row_indent = 3;
    else
        row_indent = 5;

    draw_status_rectangle(
        status_layout.column_scale * 0x17,
        status_layout.title_scale / 2,
        status_layout.column_scale * 0x24,
        (status_layout.row_scale / 2 + row_indent) * 2);
    draw_status_rectangle(
        status_layout.column_scale * 4,
        (status_layout.row_scale / 2 + row_indent) * 2,
        status_layout.column_scale * 0x18,
        (status_layout.row_scale / 2 + row_indent) * 0x13);
    draw_status_rectangle(
        status_layout.column_scale * 0x1d,
        (status_layout.row_scale / 2 + row_indent) * 4,
        status_layout.column_scale * 0x3e,
        (status_layout.row_scale / 2 + row_indent) * 0x14);
    draw_status_rectangle(
        status_layout.column_scale * 0x13,
        (status_layout.row_scale / 2 + row_indent) * 0x14,
        status_layout.column_scale * 0x27,
        (status_layout.row_scale / 2 + row_indent) * 0x16);

    move_status_cursor(status_layout.column_scale * 0x18,
                       status_layout.title_scale / 2 + row_indent);
    render_status_text(status_layout.view_plane, status_title);
    move_status_cursor(status_layout.column_scale * 0x10,
                       (status_layout.row_scale / 2 + row_indent) * 3);
    render_status_text(status_layout.view_plane, status_current_maximum);
    move_status_cursor(status_layout.column_scale * 0x14,
                       (status_layout.row_scale / 2 + row_indent) * 0x15);
    render_status_text(status_layout.view_plane, status_continue);

    statp = (unsigned char far *)subject->statistics;
    for (stat_index = 0; stat_index < 6; ++stat_index) {
        first_value = status_attribute_sum(
            subject, status_attribute_keys[stat_index], statp[6]);
        for (padding = 0;
             padding < 12 - status_string_length(
                                status_stat_names[stat_index]);
             ++padding)
            scratch[padding] = ' ';
        scratch[padding] = 0;
        format_status_message(
            status_message_buffer, status_row_format,
            status_stat_names[stat_index], scratch,
            first_value, *statp);
        move_status_cursor(
            status_layout.column_scale * 5,
            (status_layout.row_scale / 2 + row_indent) * stat_index +
                (status_layout.row_scale / 2 + row_indent) * 5);
        render_status_text(status_layout.view_plane, status_message_buffer);
        ++statp;
    }

    while (stat_index < 12) {
        switch (stat_index) {
        case 6:
            first_value = subject->statistics->hit_seed;
            goto summed_secondary_stat;
        case 7:
            first_value = subject->statistics->damage_seed;
summed_secondary_stat:
            second_value = status_attribute_sum(
                subject, status_attribute_keys[stat_index], first_value);
            break;
        case 8:
            first_value = subject->statistics->maximum_health;
            second_value = subject->statistics->health;
            break;
        case 9:
            first_value = subject->statistics->maximum_mana;
            second_value = subject->statistics->mana;
            break;
        case 10:
            first_value = subject->statistics->speed;
            second_value = status_effective_speed(subject);
            break;
        case 11:
            first_value = subject->statistics->seeing;
            second_value = status_attribute_sum(subject, 0x410, first_value);
            break;
        }

        for (padding = 0;
             padding < 12 - status_string_length(
                                status_stat_names[stat_index]);
             ++padding)
            scratch[padding] = ' ';
        scratch[padding] = 0;
        format_status_message(
            status_message_buffer, status_row_format,
            status_stat_names[stat_index], scratch,
            second_value, first_value);
        move_status_cursor(
            status_layout.column_scale * 5,
            (status_layout.row_scale / 2 + row_indent) * stat_index +
                (status_layout.row_scale / 2 + row_indent) * 5);
        render_status_text(status_layout.view_plane, status_message_buffer);
        ++stat_index;
    }

    move_status_cursor(status_layout.column_scale * 0x1e,
                       (status_layout.row_scale / 2 + row_indent) * 5);
    classp = status_species_groups[subject->class_number].classes;
    classp += subject->subtype;

species_retry:
    species_known = 1;
    if ((found = find_status_record(subject->records, 0x43d)) != 0) {
        if (find_status_record(status_shared.focus->records, 0x39) != 0) {
            expire_status_record(subject, found);
            if (subject->class_number == 7)
                subject->glyph = 0xa8;
            else if (subject->class_number == 8)
                subject->glyph = 0xeb;
            goto species_retry;
        }
        species_known = 0;
        format_status_message(status_message_buffer,
                              status_species_format,
                              status_disguise_species);
        render_status_text(status_layout.view_plane, status_message_buffer);
        move_status_cursor(
            status_layout.column_scale * 0x1e,
            (status_layout.row_scale / 2 + row_indent) * 6);
        format_status_message(status_message_buffer,
                              status_type_format,
                              status_disguise_type);
    } else {
        format_status_message(
            status_message_buffer, status_species_format,
            status_species_groups[subject->class_number].species_name);
        render_status_text(status_layout.view_plane, status_message_buffer);
        move_status_cursor(
            status_layout.column_scale * 0x1e,
            (status_layout.row_scale / 2 + row_indent) * 6);
        format_status_message(status_message_buffer,
                              status_type_format, classp->name);
    }
    render_status_text(status_layout.view_plane, status_message_buffer);

    move_status_cursor(status_layout.column_scale * 0x1e,
                       (status_layout.row_scale / 2 + row_indent) * 7);
    format_status_message(status_message_buffer,
                          status_level_format, subject->level);
    render_status_text(status_layout.view_plane, status_message_buffer);

    move_status_cursor(status_layout.column_scale * 0x1e,
                       (status_layout.row_scale / 2 + row_indent) * 8);
    format_status_message(status_message_buffer, status_alignment_format,
                          status_alignment_name(subject));
    render_status_text(status_layout.view_plane, status_message_buffer);

    move_status_cursor(status_layout.column_scale * 0x1e,
                       (status_layout.row_scale / 2 + row_indent) * 9);
    format_status_message(status_message_buffer, status_condition_label);
    if (species_known == 0)
        goto render_conditions;

    first_value = 0;
    second_value = 10;
    for (stat_index = 0; stat_index < 7; ++stat_index) {
        if (stat_index < 4)
            flag_value = subject->flags &
                         status_flag_conditions[stat_index].mask;
        else
            flag_value = subject->state_flags &
                         status_flag_conditions[stat_index].mask;
        if (flag_value == 0)
            continue;
        copy_status_message(
            scratch,
            status_descriptors[
                status_flag_conditions[stat_index].descriptor & 0x7fff].name);
        if (status_string_length(status_message_buffer) +
                status_string_length(scratch) > 0x23) {
            render_status_text(status_layout.view_plane,
                               status_message_buffer);
            move_status_cursor(
                status_layout.column_scale * 0x20,
                (status_layout.row_scale / 2 + row_indent) * second_value);
            ++second_value;
            format_status_message(status_message_buffer,
                                  status_wrapped_format, scratch);
        } else {
            append_status_message(status_message_buffer, scratch);
            append_status_message(status_message_buffer, status_comma);
        }
        first_value = 1;
    }

    for (stat_index = 0; stat_index < 30; ++stat_index) {
        if (status_effect_keys[stat_index] == 0)
            continue;
        if ((found = find_status_record(
                 subject->records, status_effect_keys[stat_index])) == 0)
            continue;
        if (found->amount == 0)
            continue;
        copy_status_message(
            scratch,
            status_descriptors[
                status_effect_descriptors[stat_index]].name);
        if (status_string_length(status_message_buffer) +
                status_string_length(scratch) > 0x23) {
            render_status_text(status_layout.view_plane,
                               status_message_buffer);
            move_status_cursor(
                status_layout.column_scale * 0x20,
                (status_layout.row_scale / 2 + row_indent) * second_value);
            ++second_value;
            format_status_message(status_message_buffer,
                                  status_wrapped_format, scratch);
        } else {
            append_status_message(status_message_buffer, scratch);
            append_status_message(status_message_buffer, status_comma);
        }
        first_value = 1;
    }

    if ((found = find_status_record(subject->records, 0x59)) != 0 &&
        found->amount < 100) {
        if (status_string_length(status_message_buffer) +
                status_string_length(status_hungry) > 0x23) {
            render_status_text(status_layout.view_plane,
                               status_message_buffer);
            move_status_cursor(
                status_layout.column_scale * 0x20,
                (status_layout.row_scale / 2 + row_indent) * second_value);
            ++second_value;
            render_status_text(status_layout.view_plane, status_hungry);
        } else {
            append_status_message(status_message_buffer, status_hungry);
            render_status_text(status_layout.view_plane,
                               status_message_buffer);
        }
        first_value = 0;
        goto wait_for_key;
    }

    if (first_value == 0)
        goto wait_for_key;
    status_message_buffer[
        status_string_length(status_message_buffer) - 1] = 0;

render_conditions:
    render_status_text(status_layout.view_plane, status_message_buffer);

wait_for_key:
    echo_status_key();
    clear_status_screen();
    draw_status_border();
    return 0;
}
