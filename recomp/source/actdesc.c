#include "gstate.h"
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

extern void far *find_record_by_key_8();
extern int random_below(int upper);
extern int remove_actor_effect_chain();
extern char far *strcpy(char far *destination, char far *source);
extern char far *strcat(char far *destination, char far *source);
extern int write_message_line(char far *message);
extern int randomize_text(char far *message);
extern unsigned char nd003a;
#define secondary_actor \
    (*(struct related_owner far * far *) \
         (QMAJIK_GAME_DATA_BASE + 309U))
#define map_grid \
    (*(struct map_row far * far *)(QMAJIK_GAME_DATA_BASE + 315U))
#define current_actor \
    (*(struct related_owner far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define special_record_names \
    ((char far * far *)(&nd003a + 16944U))
#define description_buffer ((char far *)(&nd003a + 17120U))

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define name_entries (*(struct name_entry near (*)[1])((unsigned char near *)&nd004))
#define category_indices (*(struct category_index near (*)[1])((unsigned char near *)&nd004 + 12612))
#define related_choices (*(void far * near (*)[9])((unsigned char near *)&nd004 + 13590))
#define related_alert_text ((char near *)&nd004 + 16825)
#define related_fallback_text ((char near *)&nd004 + 16105)
#define related_prefix_text ((char near *)&nd004 + 13889)
#define related_separator_text ((char near *)&nd004 + 15186)
#define secondary_actor_text ((char near *)&nd004 + 16855)
#else
struct name_entry name_entries[1] = {{0, 0}};
struct category_index category_indices[1];
void far *related_choices[9];

char related_alert_text[] = "you see through the illusion!";
char related_fallback_text[] = "townsperson";
char related_prefix_text[] = "";
char related_separator_text[] = " ";
char secondary_actor_text[] = ", ";
#endif

void far *choose_related_record(struct related_owner far *owner)
{
    if (find_record_by_key_8(owner->records, 0x43d) != 0)
        return related_choices[random_below(9) - 1];
    return related_choices[owner->choice];
}

char far *describe_related_owner(struct related_owner far *owner)
{
    struct subtype_definition far *definitions;
    struct related_record far *record;

    if ((record = find_record_by_key_8(owner->records, 0x95)) != 0) {
        strcpy(description_buffer, special_record_names[record->kind]);
        goto finished;
    }

    if ((record = find_record_by_key_8(owner->records, 0x43d)) != 0) {
        if (find_record_by_key_8(current_actor->records, 0x39) != 0) {
            write_message_line(related_alert_text);
            remove_actor_effect_chain(owner, record);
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
            strcpy(description_buffer, related_fallback_text);
            goto finished;
        }
    }

    strcpy(description_buffer, related_prefix_text);
    record = find_record_by_key_8(owner->records, 0x1c);
    while (record != 0) {
        definitions = category_indices[owner->kind].definitions;
        if (record->kind != 0x1b)
            strcat(description_buffer,
                        name_entries[
                            definitions[owner->category]
                                .record_name_indices[record->kind]
                        ].name);
        else
            strcat(description_buffer, name_entries[record->kind].name);
        strcat(description_buffer, related_separator_text);
        record = record->next;
        record = find_record_by_key_8(record, 0x1c);
    }

    definitions = category_indices[owner->kind].definitions;
    strcat(description_buffer, definitions[owner->category].name);

    if (secondary_actor != 0 &&
        find_record_by_key_8(secondary_actor->records, 0x39) != 0) {
        strcat(description_buffer, secondary_actor_text);
        strcat(description_buffer,
                    (char far *)choose_related_record(owner));
    }

    if (current_actor != 0 && (current_actor->flags & 0x10) != 0)
        randomize_text(description_buffer);

finished:
    return description_buffer;
}
