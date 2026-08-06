#define QMAJIK_TURBO_CALL_HEADER "itmcall.h"
#include "qapi.h"
#include "qconst.h"
#include "gstate.h"
#include "legacyio.h"
/* Original item, effect, projectile, and line-movement translation unit. */


extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
extern unsigned char master_variant_table_end;
extern char far shared_message_buffer[];
enum item_shared_data_address {
    QMAJIK_ITEM_MESSAGE_BUFFER_DGROUP_ADDRESS = 20239
};


#include "crftkind.h"

extern char message_move_where[];
#define craft_location_prompt (message_move_where + 5)
int craft_kind_types[QMAJIK_CRAFT_KIND_COUNT] =
    QMAJIK_CRAFT_KIND_INITIALIZER;

#include "strkitem.c"

#include "applydef.c"
#undef hero

#include "effecttm.c"

#define effect_message_buffer \
    ((char near *)QMAJIK_ITEM_MESSAGE_BUFFER_DGROUP_ADDRESS)
#include "effapply.c"
#undef effect_message_buffer

#define attach_record_to_actor apply_definition_effect
#include "actatt.c"
#undef attach_record_to_actor

#include "hazrevl.c"
#include "hazclear.c"
#include "splitrec.c"

#include "leveluse.c"

#define positioned_record item_positioned_record
#define allocated_words item_allocated_words
#define target_detail item_target_detail
#define targeted_record item_targeted_record
#define value_record item_value_record
#define guarded_record item_guarded_record
#include "itemfail.c"
#undef guarded_record
#undef value_record
#undef targeted_record
#undef target_detail
#undef allocated_words
#undef positioned_record

#include "cellscan.c"

#include "pitturn.c"

#define apply_combat_record apply_definition_effect
#include "combatfx.c"
#undef apply_combat_record
#undef hero

#include "webturn.c"

#include "webtrap.c"
#include "cellmake.c"

#define craft_message_buffer \
    ((char near *)QMAJIK_ITEM_MESSAGE_BUFFER_DGROUP_ADDRESS)
#include "itemcrft.c"
#undef craft_message_buffer
#include "effwalk.c"

#include "actcast.c"

#include "actboost.c"

#include "celltrig.c"

#include "cellmark.c"

#include "manachrg.c"
#include "wandfx.c"
#include "projfly.c"

#define finish_special_line_actor scan_actor_cell_objects
#include "linemove.c"
#undef finish_special_line_actor

#include "aurafade.c"

#include "itemxfer.c"
#include "dropitem.c"

#include "potion.c"

#include "spawnone.c"

#include "mismode.c"

#include "modeclr.c"

#include "fogwarn.c"
