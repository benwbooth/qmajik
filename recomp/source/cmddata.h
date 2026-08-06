#ifndef QMAJIK_COMMAND_DATA_H
#define QMAJIK_COMMAND_DATA_H

/* The command translation unit owns one serialized message block.  These
   accessors give every fragment the same declaration and eliminate the old
   standalone-only duplicate strings. */
typedef struct command_message_data_layout {
    unsigned char serialized_bytes_0000[2944];
} command_message_data_layout;

extern command_message_data_layout command_message_data;

#define QMAJIK_COMMAND_TEXT(offset) \
    ((char near *)&command_message_data + (offset))
#define QMAJIK_COMMAND_WORD(offset) \
    (*(int near *)((unsigned char near *)&command_message_data + (offset)))

#endif
