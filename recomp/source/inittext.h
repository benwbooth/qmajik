#ifndef QMAJIK_STARTUP_MESSAGE_DATA_H
#define QMAJIK_STARTUP_MESSAGE_DATA_H

typedef struct startup_message_data_layout {
    unsigned char serialized_bytes_0000[790];
} startup_message_data_layout;

extern startup_message_data_layout startup_message_data;

#endif
