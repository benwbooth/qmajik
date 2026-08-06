/* Complete item-factory and starting-library implementation. */
#include "factdata.h"

#include "itemeff.c"
#include "stockgen.c"

#define record_count_for_kind count_table_entries
#define create_random_record manufacture_item
#define place_random_record place_on_map
#include "randrec.c"
#undef place_random_record
#undef create_random_record
#undef record_count_for_kind

#define create_generation_record make_record
#include "itemmake.c"
#undef create_generation_record

#include "genlink.c"

#define display_message write_message_line
#include "gemwin.c"
#undef display_message

#include "spelllib.c"
