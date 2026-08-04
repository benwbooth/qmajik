#ifndef QMAJIK_TYPEVIEW_H
#define QMAJIK_TYPEVIEW_H

/* Near-data view of the original shared 0x4ca5 definition segment. */
#ifdef QMAJIK_TYPEDATA_INTERNAL
#define QMAJIK_TYPE_BYTES ((unsigned char near *)type_table)
#else
struct qmajik_type_data_layout {
    char bytes[6625];
    int shared_row;
    int shared_column;
};

extern struct qmajik_type_data_layout near type_table;
#define QMAJIK_TYPE_BYTES (type_table.bytes)
#endif

#endif
