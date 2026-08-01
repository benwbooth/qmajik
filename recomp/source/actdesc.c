/* Actor/object description construction recovered from MAJIK.EXE. */

struct related_record {
    struct related_record far *next;
    struct related_record far *previous;
    void far *records;
    char unused_0c[6];
    unsigned int kind;
};

struct related_owner {
    char unused_00[8];
    void far *records;
    char unused_0c[0x1a];
    unsigned char category;
    unsigned char kind;
    char unused_28[3];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    unsigned char glyph;
    unsigned char choice;
};

struct map_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct map_row {
    struct map_cell cells[50];
};

struct subtype_definition {
    char far *name;
    unsigned int far *record_name_indices;
    char unused_08[42];
};

struct category_index {
    struct subtype_definition far *definitions;
    char unused_04[8];
};

struct name_entry {
    char far *name;
    unsigned char flags;
};

extern struct related_record far *find_related_record(void far *records,
                                                       int kind);
extern int random_below(int upper);
extern int update_related_state(struct related_owner far *owner,
                                struct related_record far *record);
extern int copy_text(char far *destination, char far *source);
extern int append_text(char far *destination, char far *source);
extern int display_message(char far *message);
extern int randomize_text(char far *message);
extern struct related_owner far * far secondary_actor;
extern struct map_row far * far map_grid;
extern struct related_owner far * far current_actor;
extern char far * far special_record_names[];
extern char far description_buffer[];

struct name_entry name_entries[1] = {{0, 0}};
struct category_index category_indices[1];
void far *related_choices[9];

char related_alert_text[1] = {0};
char related_fallback_text[1] = {0};
char related_prefix_text[1] = {0};
char related_separator_text[1] = {0};
char secondary_actor_text[1] = {0};

void far *choose_related_record(struct related_owner far *owner)
{
    if (find_related_record(owner->records, 0x43d) != 0)
        return related_choices[random_below(9) - 1];
    return related_choices[owner->choice];
}

char far *describe_related_owner(struct related_owner far *owner)
{
    struct subtype_definition far *definitions;
    struct related_record far *record;

    if ((record = find_related_record(owner->records, 0x95)) != 0) {
        copy_text(description_buffer, special_record_names[record->kind]);
        goto finished;
    }

    if ((record = find_related_record(owner->records, 0x43d)) != 0) {
        if (find_related_record(current_actor->records, 0x39) != 0) {
            display_message(related_alert_text);
            update_related_state(owner, record);
            map_grid[owner->row].cells[owner->column].flags |= 1;

            switch (owner->kind) {
            case 7:
                owner->glyph = 0xa8;
                break;
            case 8:
                owner->glyph = 0xeb;
                break;
            case 16:
                owner->glyph = 0x0f;
                break;
            case 0:
                if (owner->category == 7)
                    owner->glyph = 0x49;
                else
                    owner->glyph = 0x46;
                break;
            }
        } else {
            copy_text(description_buffer, related_fallback_text);
            goto finished;
        }
    }

    copy_text(description_buffer, related_prefix_text);
    record = find_related_record(owner->records, 0x1c);
    while (record != 0) {
        definitions = category_indices[owner->kind].definitions;
        if (record->kind != 0x1b)
            append_text(description_buffer,
                        name_entries[
                            definitions[owner->category]
                                .record_name_indices[record->kind]
                        ].name);
        else
            append_text(description_buffer, name_entries[record->kind].name);
        append_text(description_buffer, related_separator_text);
        record = record->next;
        record = find_related_record(record, 0x1c);
    }

    definitions = category_indices[owner->kind].definitions;
    append_text(description_buffer, definitions[owner->category].name);

    if (secondary_actor != 0 &&
        find_related_record(secondary_actor->records, 0x39) != 0) {
        append_text(description_buffer, secondary_actor_text);
        append_text(description_buffer,
                    (char far *)choose_related_record(owner));
    }

    if (current_actor != 0 && (current_actor->flags & 0x10) != 0)
        randomize_text(description_buffer);

finished:
    return description_buffer;
}
