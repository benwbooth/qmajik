#ifndef QMAJIK_ITEM_NAME_DATA_H
#define QMAJIK_ITEM_NAME_DATA_H

/* This catalog intentionally remains one byte-addressable object.  Giving its
   hundreds of embedded names separate C symbols exhausts Turbo C 2.01's
   conventional memory; moving the names to another object changes the
   original far-pointer fixups and therefore the executable bytes. */
typedef struct item_name_data_layout {
    unsigned char item_name_bytes[3986];
} item_name_data_layout;

extern item_name_data_layout item_name_data;

#endif
