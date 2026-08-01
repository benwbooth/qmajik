/* Text-list entry construction recovered from MAJIK.EXE. */

struct text_entry {
    char text[60];
    void far *object;
};

struct text_list_state {
    char unused_0000[0xb2];
    struct text_entry entries[52];
    char unused_0db2[0x40];
    char far *source_text[52];
    int source_index;
    int entry_count;
};

struct text_list_state text_list_state;

extern char far *far_string_copy(char far *destination, char far *source);
extern char far *far_string_append(char far *destination, char far *source);

static char colon_text[] = ":";

int add_text_list_entry(void far *object, char far *suffix)
{
    if (text_list_state.entry_count <= 51) {
        text_list_state.entries[text_list_state.entry_count].object = object;
        far_string_copy(
            text_list_state.entries[text_list_state.entry_count].text,
            text_list_state.source_text[text_list_state.source_index++]);
        far_string_append(
            text_list_state.entries[text_list_state.entry_count].text,
            colon_text);
        if (suffix != 0) {
            far_string_append(
                text_list_state.entries[text_list_state.entry_count].text,
                suffix);
            far_string_append(
                text_list_state.entries[text_list_state.entry_count].text,
                colon_text);
        }
        ++text_list_state.entry_count;
    }
    return 0;
}
