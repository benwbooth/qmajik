#ifndef QMAJIK_ITEM_COMMAND_DATA_H
#define QMAJIK_ITEM_COMMAND_DATA_H

/* Canonical layout and declaration for the item-command arena, menu-pointer
   slots, and message text.  Individual command fragments take typed views of
   this one object; they do not own substitute arrays or strings. */
typedef struct item_command_data_layout {
    unsigned char serialized_bytes_0000[6];
    void far *relocated_pointer_0001;
    unsigned char serialized_bytes_0002[2];
    void far *relocated_pointer_0003;
    unsigned char serialized_bytes_0004[2];
    void far *relocated_pointer_0005;
    unsigned char serialized_bytes_0006[2];
    void far *relocated_pointer_0007;
    unsigned char serialized_bytes_0008[2];
    void far *relocated_pointer_0009;
    unsigned char serialized_bytes_0010[2];
    void far *relocated_pointer_0011;
    unsigned char serialized_bytes_0012[1176];
} item_command_data_layout;

extern item_command_data_layout item_command_data;

#define QMAJIK_ITEM_COMMAND_TEXT(offset) \
    ((char near *)&item_command_data + (offset))
#define QMAJIK_ITEM_COMMAND_POINTER(type, offset) \
    (*(type far * near *)((unsigned char near *)&item_command_data + (offset)))
#define QMAJIK_ITEM_COMMAND_WORD(offset) \
    (*(unsigned near *)((unsigned char near *)&item_command_data + (offset)))

#endif
