#ifndef QMAJIK_TYPEVIEW_H
#define QMAJIK_TYPEVIEW_H

/* Near-data view of the original shared 0x4ca5 definition segment
   (flat 0x4CA50): the master variant table (33-byte entries) with the
   handler table at +0x16d1 (0x4E121), recovered from MAJIK.EXE. */
#ifdef QMAJIK_TYPEDATA_INTERNAL
#define QMAJIK_TYPE_BYTES ((unsigned char near *)master_variant_table)
#else
struct qmajik_type_data_layout {
    char bytes[6625];      /* the definition tables themselves */
    int shared_row;        /* +0x19e1 square pair kept behind the tables */
    int shared_column;     /* +0x19e3 */
};

extern struct qmajik_type_data_layout near master_variant_table;
#define QMAJIK_TYPE_BYTES (master_variant_table.bytes)
#endif

#endif
