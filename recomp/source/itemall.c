#define QMAJIK_TURBO_CALL_HEADER "itmcall.h"
#include "qapi.h"
#include "qconst.h"
#include "gstate.h"
#include "legacyio.h"
/* Original item, effect, projectile, and line-movement translation unit. */

#define QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
extern unsigned char master_variant_table_end;
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
#define QMAJIK_MESSAGE_BUFFER_DECLARED
#define QMAJIK_MESSAGE_BUFFER_DGROUP_OFFSET 20239U


#include "crftkind.h"

extern char message_move_where[];
#define craft_location_prompt (message_move_where + 5)
int craft_kind_types[QMAJIK_CRAFT_KIND_COUNT] =
    QMAJIK_CRAFT_KIND_INITIALIZER;
#define QMAJIK_CRAFT_KIND_TYPES_DEFINED

#define strike_message_buffer message_buffer
#define strike_message_suffix (strike_player_suffix + 9)
#define strike_observer_prefix (strike_observer_separator + 6)
#include "strkitem.c"
#undef strike_observer_prefix
#undef strike_message_suffix
#undef strike_message_buffer

#define apply_message_buffer message_buffer
#define apply_observer_prefix (strike_observer_separator + 6)
#include "applydef.c"
#undef apply_observer_prefix
#undef apply_message_buffer
#undef hero

#include "effecttm.c"

#define effect_message_buffer \
    ((char near *)QMAJIK_MESSAGE_BUFFER_DGROUP_OFFSET)
#define effect_no_longer no_longer_message
#include "effapply.c"
#undef effect_no_longer
#undef effect_message_buffer

#define attach_record_to_actor apply_definition_effect
#include "actatt.c"
#undef attach_record_to_actor

#include "hazrevl.c"
#include "hazclear.c"
#include "splitrec.c"

#define level_text strike_message_prefix
#include "leveluse.c"
#undef level_text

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

#define web_message_buffer message_buffer
#include "webtrap.c"
#undef web_message_buffer
#include "cellmake.c"

#define craft_message_buffer \
    ((char near *)QMAJIK_MESSAGE_BUFFER_DGROUP_OFFSET)
#include "itemcrft.c"
#undef craft_message_buffer
#include "effwalk.c"

#define cast_actor_prefix (strike_observer_separator + 6)
#define cast_actor_suffix (strike_observer_separator + 9)
#define cast_message_buffer message_buffer
#define cast_verb_suffix (inventory_status_format + 22)
#define cast_player_target (strike_player_suffix + 5)
#define cast_other_target (strike_observer_separator + 5)
#include "actcast.c"
#undef cast_other_target
#undef cast_player_target
#undef cast_verb_suffix
#undef cast_message_buffer
#undef cast_actor_suffix
#undef cast_actor_prefix

#define boost_suffix apply_observer_suffix
#include "actboost.c"
#undef boost_suffix

#include "celltrig.c"

#include "cellmark.c"

#include "manachrg.c"
#include "wandfx.c"
#include "projfly.c"

#define finish_special_line_actor scan_actor_cell_objects
#include "linemove.c"
#undef finish_special_line_actor

#include "aurafade.c"

#define transfer_owner_missing craft_no_owner_message
#define transfer_item_prompt craft_item_prompt
#define transfer_target_source_missing craft_no_source_message
#define transfer_no_owner craft_null_message
#include "itemxfer.c"
#undef transfer_no_owner
#undef transfer_target_source_missing
#undef transfer_item_prompt
#undef transfer_owner_missing
#include "dropitem.c"

#define potion_message_buffer message_buffer
#define potion_is_text apply_observer_suffix
#define potion_the_text boost_prefix
#include "potion.c"
#undef potion_the_text
#undef potion_is_text
#undef potion_message_buffer

#include "spawnone.c"

#include "mismode.c"

#include "modeclr.c"

#include "fogwarn.c"
