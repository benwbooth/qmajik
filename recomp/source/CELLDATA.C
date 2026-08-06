#include "qconst.h"
#include "celldata.h"
/* Per-square record-list anchors recovered from MAJIK.EXE. */
/* The four serialized bytes preserve the historical data prefix. */
typedef struct cell_list_data_layout cell_list_data_layout;
extern cell_list_data_layout cell_list_data;
struct cell_list_data_layout {
    unsigned char serialized_bytes_0000[4];
};
cell_list_data_layout cell_list_data = {
    {
        0x73, 0x31, 0x00, 0x00,
    },
};
unsigned char floor_list_table = 0;
static unsigned char floor_list_table_pointer_tail[
    QMAJIK_FAR_POINTER_BYTES - 1] = {0, 0, 0};
unsigned char creature_list_table = 0;
static unsigned char creature_list_table_pointer_tail[
    QMAJIK_FAR_POINTER_BYTES - 1] = {0, 0, 0};
unsigned char field_groups_anchor = 0;
static unsigned char field_group_pointer_tail[
    QMAJIK_FAR_POINTER_BYTES - 1] = {0, 0, 0};
