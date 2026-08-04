/* Level-gated item activation recovered from MAJIK.EXE. */

struct item_record {
    char unused_00[8];
    int level;
    char unused_0a[6];
    unsigned int flags;
};

struct level_record {
    char unused_00[0x12];
    int value;
};

#ifndef QMAJIK_MESSAGE_BUFFER_DECLARED
extern char far message_buffer[];
#endif
#ifndef level_text
static char level_text[] = "a";
#endif
static char level_rejected_text[] = "item is too high level";

int activate_level_item(struct item_record far *item,
                        struct level_record far *level)
{
    if (level->value >= item->level - 1) {
        item->flags |= 2;
        strcpy(message_buffer, level_text);
        strcat(message_buffer, format_item_display_name(item));
        write_message_line(message_buffer);
    } else {
        write_message_line(level_rejected_text);
    }
    return 1;
}
