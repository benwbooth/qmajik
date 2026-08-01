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

extern char far message_buffer[];
extern char far *far_string_copy(char far *destination, char far *source);
extern char far *far_string_append(char far *destination, char far *source);
extern char far *describe_item(struct item_record far *item);
extern void display_message(char far *message);

static char level_text[] =
    "a\0"
    " hits you!\0"
    " hits the \0"
    "you resist the effect!\0"
    " resists the effect!\0"
    "burned\0"
    "burst\0"
    "it wakes up....\0"
    "you are \0"
    " is \0"
    "you are no longer as \0"
    "item is too high level";

int activate_level_item(struct item_record far *item,
                        struct level_record far *level)
{
    if (level->value >= item->level - 1) {
        item->flags |= 2;
        far_string_copy(message_buffer, level_text);
        far_string_append(message_buffer, describe_item(item));
        display_message(message_buffer);
    } else {
        display_message(level_text + 0x85);
    }
    return 1;
}
