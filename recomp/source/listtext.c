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

#ifdef QMAJIK_NATIVE_DATA_MENU
#define text_list_state \
    (*(struct text_list_state near *)((unsigned char near *)&nd005))
#else
struct text_list_state text_list_state;
#endif

extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);

#ifdef QMAJIK_NATIVE_DATA_MENU
#define colon_text ((char near *)&nd005 + 5083)
#else
static char colon_text[] = ":";
#endif

int add_text_list_entry(void far *object, char far *suffix)
{
    if (text_list_state.entry_count <= 51) {
        text_list_state.entries[text_list_state.entry_count].object = object;
        strcpy(
            text_list_state.entries[text_list_state.entry_count].text,
            text_list_state.source_text[text_list_state.source_index++]);
        strcat(
            text_list_state.entries[text_list_state.entry_count].text,
            colon_text);
        if (suffix != 0) {
            strcat(
                text_list_state.entries[text_list_state.entry_count].text,
                suffix);
            strcat(
                text_list_state.entries[text_list_state.entry_count].text,
                colon_text);
        }
        ++text_list_state.entry_count;
    }
    return 0;
}
