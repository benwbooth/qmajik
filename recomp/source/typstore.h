/* Complete semantic action, handler, reaction, and text catalog. */
#include "typecat.h"

qmajik_type_catalog type_catalog = {
    {
        /* 000:  magic mapping */
        { { 1, 1, 1 }, 1, 0, type_catalog.text.magic_mapping_text,
          0x0010U, 4105, 138, 0, 0, 49, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 001:  detect item */
        { { 1, 1, 1 }, 1, 0, type_catalog.text.detect_item_text,
          0x0010U, 4105, 138, 0, 0, 50, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 002:  detect food */
        { { 1, 1, 1 }, 1, 0, type_catalog.text.detect_food_text.full_text,
          0x0010U, 4105, 138, 0, 0, 54, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 003:  detect monster */
        { { 1, 1, 1 }, 1, 0, type_catalog.text.detect_monster_text,
          0x0010U, 4105, 138, 0, 0, 48, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 004:  detect traps */
        { { 1, 1, 1 }, 1, 0, type_catalog.text.detect_traps_text,
          0x0010U, 4105, 138, 0, 0, 56, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 005:  magic missle */
        { { 1, 2, 1 }, 1, 112, type_catalog.text.magic_missle_text,
          0x0000U, 6157, 135, 0, 35, 0, 13,
          { 0x0000U }, { { 4, 0 } }, 0, { { 0, 0 } } },
        /* 006:  bless */
        { { 1, 1, 1 }, 1, 43, type_catalog.text.bless_text,
          0x0000U, 72, 117, 0, 1, 0, 0,
          { 0x0000U }, { { 0, 0 } }, type_catalog.text.blessed_text, { { 0, 0 } } },
        /* 007:  curse */
        { { 1, 1, 1 }, 1, 112, type_catalog.text.curse_text,
          0x0000U, 4105, 117, 0, 2, 0, 0,
          { 0x0000U }, { { 0, 0 } }, type_catalog.text.cursed_text, { { 0, 0 } } },
        /* 008:  die command */
        { { 1, 1, 1 }, 1, 112, type_catalog.text.die_command_text,
          0x0000U, 6157, 135, 0, 5, 0, 0,
          { 0x0000U }, { { 3, 0 } }, type_catalog.text.dead_text, { { 0, 0 } } },
        /* 009:  halt command */
        { { 1, 1, 1 }, 1, 112, type_catalog.text.halt_command_text,
          0x0000U, 6157, 135, 0, 5, 0, 0,
          { 0x0000U }, { { 10, 0 } }, type_catalog.text.held_text, { { 0, 0 } } },
        /* 010:  quit command */
        { { 1, 1, 1 }, 1, 112, type_catalog.text.quit_command_text,
          0x0000U, 6157, 135, 0, 5, 0, 0,
          { 0x0000U }, { { 5, 0 } }, type_catalog.text.unmotivated_text, { { 0, 0 } } },
        /* 011:  charm monster */
        { { 1, 2, 1 }, 1, 112, type_catalog.text.charm_monster_text,
          0x1100U, 4105, 117, 0, 36, 0, 48,
          { 0x03feU }, { { 244, 1 } }, type_catalog.text.charmed_text, { { 37, 0 } } },
        /* 012:  splash monsters */
        { { 1, 1, 1 }, 5, 167, type_catalog.text.splash_monsters_text,
          0x0000U, 6157, 136, 0, 6, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 013:  drown monster */
        { { 1, 1, 1 }, 5, 167, type_catalog.text.drown_monster_text,
          0x0000U, 6157, 136, 0, 17, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 014:  create water */
        { { 1, 1, 1 }, 1, 167, type_catalog.text.create_water_text,
          0x0000U, 6157, 135, 0, 0, 7, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 015:  catch fire */
        { { 1, 1, 1 }, 6, 126, type_catalog.text.catch_fire_text,
          0x0000U, 4105, 117, 8, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 016:  light this loc */
        { { 1, 1, 1 }, 25, 0, type_catalog.text.light_this_loc_text,
          0x0000U, 4105, 117, 0, 0, 22, 37,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 017:  darken this loc */
        { { 1, 1, 1 }, 25, 0, type_catalog.text.darken_this_loc_text,
          0x0080U, 4105, 117, 0, 0, 23, 37,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 018:  burning */
        { { 1, 1, 1 }, 6, 0, type_catalog.text.burning_text,
          0x0000U, 4105, 117, 103, 104, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 019:  smoke */
        { { 1, 1, 1 }, 16, 35, type_catalog.text.smoke_text,
          0x0000U, 0, 136, 0, 18, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 020:  freeze */
        { { 2, 2, 1 }, 7, 125, type_catalog.text.freeze_text,
          0x0100U, 4105, 117, 46, 36, 0, -32748,
          { 0x03feU }, { { 10, 0 } }, type_catalog.text.frozen_text, { { 45, 0 } } },
        /* 021:  accuracy */
        { { 3, 3, 2 }, 1, 43, type_catalog.text.accuracy_text,
          0x0002U, 72, 117, 0, 36, 0, 153,
          { 0x0408U }, { { 10, 0 } }, type_catalog.text.accurate_text, { { 0, 0 } } },
        /* 022:  amplify damage */
        { { 3, 3, 2 }, 1, 43, type_catalog.text.amplify_damage_text,
          0x0042U, 72, 117, 0, 36, 0, 154,
          { 0x0409U }, { { 10, 0 } }, type_catalog.text.lethal_text, { { 0, 0 } } },
        /* 023:  protection */
        { { 3, 3, 2 }, 1, 43, type_catalog.text.protection_text,
          0x0042U, 72, 117, 0, 36, 0, 155,
          { 0x040aU }, { { 10, 0 } }, type_catalog.text.protected_text, { { 0, 0 } } },
        /* 024:  displacement */
        { { 3, 3, 2 }, 1, 43, type_catalog.text.displacement_text,
          0x0002U, 72, 117, 0, 36, 0, 143,
          { 0x0000U }, { { 10, 0 } }, type_catalog.text.elusive_text, { { 0, 0 } } },
        /* 025:  transcription */
        { { 7, 7, 2 }, 1, 0, type_catalog.text.transcription_text,
          0x1000U, 0, 111, 0, 163, 0, 0,
          { 0x0000U }, { { 10, 0 } }, 0, { { 0, 0 } } },
        /* 026:  weave spell */
        { { 7, 10, 2 }, 5, 0, type_catalog.text.weave_spell_text,
          0x1000U, 0, 111, 0, 83, 0, 0,
          { 0x0000U }, { { 20, 0 } }, 0, { { 0, 0 } } },
        /* 027:  mend item */
        { { 9, 7, 2 }, 1, 43, type_catalog.text.mend_item_text,
          0x0000U, 0, 117, 86, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 028:  lightning bolt */
        { { 3, 3, 2 }, 1, 39, type_catalog.text.lightning_bolt_text,
          0x0000U, 6157, 135, 0, 35, 0, 80,
          { 0x0000U }, { { 6, 0 } }, 0, { { 0, 0 } } },
        /* 029:  poison */
        { { 3, 5, 2 }, 1, 0, type_catalog.text.poison_text,
          0x1000U, 4105, 117, 14, 57, 0, 0,
          { 0x0000U }, { { 0, 0 } }, type_catalog.text.poisoned_text, { { 0, 0 } } },
        /* 030:  resist poison */
        { { 3, 3, 2 }, 1, 0, type_catalog.text.resist_poison_text,
          0x0102U, 0, 117, 0, 36, 0, 50,
          { 0x0000U }, { { 20, 0 } }, type_catalog.text.poison_resistant_text, { { 0, 0 } } },
        /* 031:  stun */
        { { 3, 3, 2 }, 7, 0, type_catalog.text.stun_text,
          0x1100U, 4101, 136, 0, 36, 0, 74,
          { 0x0414U }, { { 5, 0 } }, type_catalog.text.stunned_text, { { 39, 0 } } },
        /* 032:  smoke cloud */
        { { 3, 4, 2 }, 16, 35, type_catalog.text.smoke_cloud_text,
          0x0008U, 6149, 136, 0, 18, 15, -32749,
          { 0x0000U }, { { 10, 0 } }, 0, { { 0, 0 } } },
        /* 033:  phase door */
        { { 3, 4, 2 }, 7, 0, type_catalog.text.phase_door_text,
          0x0000U, 1624, 117, 0, 34, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 034:  spoil food */
        { { 3, 3, 2 }, 7, 0, type_catalog.text.spoil_food_text,
          0x0000U, 0, 117, 32, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 035:  turn undead */
        { { 3, 3, 2 }, 1, 112, type_catalog.text.turn_undead_text,
          0x0000U, 6157, 135, 0, 93, 0, 0,
          { 0x0000U }, { { 8, 0 } }, 0, { { 0, 0 } } },
        /* 036:  cure poison */
        { { 3, 7, 2 }, 1, 43, type_catalog.text.cure_poison_text,
          0x0000U, 72, 117, 0, 94, 0, 0,
          { 0x0000U }, { { 8, 0 } }, 0, { { 0, 0 } } },
        /* 037:  heal */
        { { 5, 5, 2 }, 1, 43, type_catalog.text.heal_text,
          0x0000U, 72, 117, 0, 95, 0, 0,
          { 0x0000U }, { { 8, 0 } }, 0, { { 0, 0 } } },
        /* 038:  fire bolt */
        { { 5, 6, 3 }, 1, 126, type_catalog.text.fire_bolt_text,
          0x0000U, 6157, 135, 0, 35, 0, 9,
          { 0x0000U }, { { 8, 0 } }, 0, { { 0, 0 } } },
        /* 039:  paralyze */
        { { 5, 6, 3 }, 1, 112, type_catalog.text.paralyze_text,
          0x1100U, 4101, 135, 0, 36, 0, 75,
          { 0x03feU }, { { 5, 0 } }, type_catalog.text.paralyzed_text, { { 3, 0 } } },
        /* 040:  make item light source */
        { { 5, 4, 3 }, 25, 0, type_catalog.text.make_item_light_source_text,
          0x0000U, 4232, 117, 25, 0, 21, -32752,
          { 0x0000U }, { { 220, 5 } }, type_catalog.text.increase_text, { { 0, 0 } } },
        /* 041:  make item dark source */
        { { 5, 4, 3 }, 25, 0, type_catalog.text.make_item_dark_source_text,
          0x0080U, 72, 117, 25, 0, 24, -32751,
          { 0x0000U }, { { 232, 3 } }, type_catalog.text.dim_text, { { 0, 0 } } },
        /* 042:  concussion */
        { { 5, 5, 3 }, 5, 0, type_catalog.text.concussion_text,
          0x0000U, 4101, 136, 43, 42, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 043:  purify */
        { { 5, 4, 3 }, 5, 0, type_catalog.text.purify_text,
          0x0000U, 0, 117, 30, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 044:  unpurify */
        { { 5, 4, 3 }, 5, 0, type_catalog.text.unpurify_text,
          0x0000U, 0, 117, 31, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 045:  unmask monster */
        { { 5, 6, 3 }, 1, 0, type_catalog.text.unmask_monster_text,
          0x0100U, 0, 117, 0, 36, 0, 57,
          { 0x0000U }, { { 20, 0 } }, type_catalog.text.incisive_text, { { 0, 0 } } },
        /* 046:  silence */
        { { 5, 4, 3 }, 25, 0, type_catalog.text.silence_text,
          0x0000U, 6157, 136, 0, 0, 156, 0,
          { 0x0000U }, { { 10, 0 } }, type_catalog.text.silenced_text, { { 0, 0 } } },
        /* 047:  acid */
        { { 7, 6, 4 }, 5, 35, type_catalog.text.acid_text,
          0x0000U, 6157, 135, 0, 19, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 048:  stink */
        { { 7, 6, 4 }, 5, 35, type_catalog.text.stink_text,
          0x0000U, 6157, 135, 0, 20, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 049:  holy */
        { { 7, 6, 4 }, 5, 0, type_catalog.text.holy_text,
          0x0000U, 0, 117, 29, 72, 0, 62,
          { 0x0402U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 050:  unholy */
        { { 7, 6, 4 }, 5, 0, type_catalog.text.unholy_text,
          0x0000U, 0, 117, 29, 0, 0, 61,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 051:  prayer */
        { { 7, 7, 4 }, 5, 0, type_catalog.text.prayer_text,
          0x0000U, 0, 117, 0, 33, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 052:  cursed' */
        { { 7, 6, 4 }, 5, 0, type_catalog.text.cursed_text_2,
          0x0000U, 0, 117, 41, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 053:  remove curse */
        { { 7, 7, 4 }, 5, 0, type_catalog.text.remove_curse_text,
          0x0000U, 0, 117, 40, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 054:  identify item */
        { { 7, 7, 4 }, 5, 0, type_catalog.text.identify_item_text,
          0x0000U, 0, 117, 73, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 055:  line of cold */
        { { 9, 9, 4 }, 6, 125, type_catalog.text.line_of_cold_text,
          0x0000U, 6157, 137, 0, 35, 0, 65,
          { 0x0000U }, { { 8, 0 } }, 0, { { 0, 0 } } },
        /* 056:  line of fire */
        { { 9, 9, 4 }, 6, 126, type_catalog.text.line_of_fire_text,
          0x0000U, 6157, 137, 8, 35, 0, 9,
          { 0x0000U }, { { 8, 0 } }, 0, { { 0, 0 } } },
        /* 057:  line of lightning */
        { { 9, 9, 4 }, 6, 39, type_catalog.text.line_of_lightning_text,
          0x0000U, 6157, 137, 0, 35, 0, 80,
          { 0x0000U }, { { 8, 0 } }, 0, { { 0, 0 } } },
        /* 058:  detect evil */
        { { 9, 7, 4 }, 7, 0, type_catalog.text.detect_evil_text.full_text,
          0x0000U, 0, 89, 0, 90, 0, -32710,
          { 0x0000U }, { { 10, 0 } }, type_catalog.text.detect_evil_text.parts.evil, { { 0, 0 } } },
        /* 059:  detect good */
        { { 9, 7, 4 }, 7, 0, type_catalog.text.detect_good_text.full_text,
          0x0000U, 0, 89, 0, 90, 0, -32709,
          { 0x0000U }, { { 10, 0 } }, type_catalog.text.detect_good_text.parts.good, { { 0, 0 } } },
        /* 060:  tunnelling */
        { { 9, 5, 4 }, 1, 0, type_catalog.text.tunnelling_text,
          0x0010U, 0, 137, 0, 0, 92, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 061:  sheet of cold */
        { { 9, 9, 5 }, 6, 125, type_catalog.text.sheet_of_cold_text,
          0x0000U, 4101, 136, 0, 35, 0, 65,
          { 0x0000U }, { { 8, 0 } }, 0, { { 0, 0 } } },
        /* 062:  sheet of fire */
        { { 9, 9, 5 }, 6, 126, type_catalog.text.sheet_of_fire_text,
          0x0000U, 4101, 136, 8, 35, 0, 9,
          { 0x0000U }, { { 8, 0 } }, 0, { { 0, 0 } } },
        /* 063:  sheet of lightning */
        { { 9, 9, 5 }, 6, 39, type_catalog.text.sheet_of_lightning_text,
          0x0000U, 4101, 136, 0, 35, 0, 80,
          { 0x0000U }, { { 8, 0 } }, 0, { { 0, 0 } } },
        /* 064:  teleportation */
        { { 9, 10, 5 }, 7, 0, type_catalog.text.teleportation_text,
          0x0000U, 1624, 117, 27, 26, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 065:  invisibility */
        { { 9, 10, 5 }, 7, 0, type_catalog.text.invisibility_text,
          0x5300U, 0, 117, 0, 36, 0, 91,
          { 0x0020U }, { { 20, 0 } }, type_catalog.text.invisible_text, { { 0, 0 } } },
        /* 066:  see invisible */
        { { 9, 10, 5 }, 7, 0, type_catalog.text.see_invisible_text,
          0x5300U, 0, 117, 0, 36, 0, 92,
          { 0x0040U }, { { 20, 0 } }, type_catalog.text.able_to_see_invisible_text, { { 0, 0 } } },
        /* 067:  protect from evil */
        { { 9, 7, 5 }, 7, 0, type_catalog.text.protect_from_evil_text,
          0x0000U, 0, 117, 0, 91, 0, 158,
          { 0x0000U }, { { 10, 0 } }, 0, { { 144, 0 } } },
        /* 068:  protect from good */
        { { 9, 7, 5 }, 7, 0, type_catalog.text.protect_from_good_text,
          0x0000U, 0, 117, 0, 91, 0, 157,
          { 0x0000U }, { { 10, 0 } }, 0, { { 145, 0 } } },
        /* 069:  dispell magic */
        { { 9, 7, 5 }, 7, 0, type_catalog.text.dispell_magic_text,
          0x0000U, 0, 117, 102, 0, 0, 0,
          { 0x0000U }, { { 10, 0 } }, 0, { { 0, 0 } } },
        /* 070:  paralyze area */
        { { 10, 12, 6 }, 5, 112, type_catalog.text.paralyze_area_text,
          0x1100U, 4101, 136, 0, 36, 0, 75,
          { 0x0414U }, { { 10, 0 } }, type_catalog.text.paralyzed_text, { { 3, 0 } } },
        /* 071:  fear */
        { { 10, 10, 6 }, 5, 0, type_catalog.text.fear_text,
          0x0000U, 6157, 135, 0, 13, 0, 0,
          { 0x0000U }, { { 0, 0 } }, type_catalog.text.afraid_text, { { 0, 0 } } },
        /* 072:  remove fear */
        { { 10, 10, 6 }, 5, 0, type_catalog.text.remove_fear_text,
          0x0000U, 72, 117, 0, 28, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 073:  acid cloud */
        { { 10, 10, 6 }, 16, 0, type_catalog.text.acid_cloud_text,
          0x0008U, 4101, 136, 0, 19, 15, -32721,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 074:  water pool */
        { { 10, 10, 6 }, 15, 0, type_catalog.text.water_pool_text,
          0x0008U, 4101, 136, 0, 17, 16, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 075:  acid pool */
        { { 10, 10, 6 }, 15, 0, type_catalog.text.acid_pool_text,
          0x0008U, 4101, 136, 0, 19, 16, -32721,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 076:  see in dark */
        { { 10, 10, 6 }, 7, 0, type_catalog.text.see_in_dark_text,
          0x0122U, 72, 117, 0, 36, 0, 1115,
          { 0x0410U }, { { 44, 1 } }, type_catalog.text.infra_sensitive_text, { { 0, 0 } } },
        /* 077:  telekinese object */
        { { 10, 10, 6 }, 7, 0, type_catalog.text.telekinese_object_text,
          0x0000U, 2213, 71, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 078:  tame monster */
        { { 15, 12, 7 }, 1, 0, type_catalog.text.tame_monster_text,
          0x1000U, 0, 135, 0, 52, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 079:  fireball */
        { { 15, 12, 7 }, 5, 126, type_catalog.text.fireball_text,
          0x0000U, 4101, 135, 0, 0, 58, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 080:  lightning ball */
        { { 15, 12, 7 }, 5, 39, type_catalog.text.lightning_ball_text,
          0x0000U, 4101, 135, 0, 0, 60, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 081:  cold ball */
        { { 15, 12, 7 }, 5, 125, type_catalog.text.cold_ball_text,
          0x0000U, 4101, 135, 0, 0, 59, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 082:  summon monster */
        { { 20, 16, 7 }, 5, 0, type_catalog.text.summon_monster_text,
          0x0000U, 0, 69, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 083:  cure blindness */
        { { 15, 10, 7 }, 1, 0, type_catalog.text.cure_blindness_text,
          0x0000U, 72, 117, 0, 78, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 084:  exorcise */
        { { 20, 12, 7 }, 1, 0, type_catalog.text.exorcise_text,
          0x1000U, 0, 117, 0, 81, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 085:  fly */
        { { 15, 10, 7 }, 5, 0, type_catalog.text.fly_text,
          0x9100U, 0, 117, 0, 36, 0, 140,
          { 0x0010U }, { { 20, 0 } }, type_catalog.text.airborne_text, { { 0, 0 } } },
        /* 086:  detect magic */
        { { 15, 9, 7 }, 1, 0, type_catalog.text.detect_magic_text,
          0x0010U, 4105, 138, 0, 0, 96, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 087:  levitate */
        { { 15, 9, 7 }, 1, 0, type_catalog.text.levitate_text,
          0x9100U, 2053, 135, 0, 36, 0, 144,
          { 0x0020U }, { { 20, 0 } }, type_catalog.text.buoyant_text, { { 0, 0 } } },
        /* 088:  teleport group */
        { { 15, 12, 7 }, 1, 0, type_catalog.text.teleport_group_text,
          0x0000U, 0, 157, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 089: strike */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.strike_text,
          0x0000U, 4105, 11, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 090: claw */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.claw_text,
          0x0000U, 4105, 9, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 091: bite */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.bite_text,
          0x0000U, 4105, 9, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 092: sting */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.sting_text,
          0x0000U, 4105, 9, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 093: slime */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.slime_text,
          0x0000U, 4105, 9, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 094: crush */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.crush_text,
          0x0000U, 4105, 9, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 095: entangle */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.entangle_text,
          0x0000U, 4105, 9, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 096: tentacle strike */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.tentacle_strike_text,
          0x0000U, 4105, 9, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 097: move to target */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.move_to_target_text,
          0x0000U, 2213, 12, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 098: run away */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.run_away_text,
          0x0000U, 2248, 51, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 099:  resist heat */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.resist_heat_text,
          0x0002U, 0, 117, 0, 36, 0, 9,
          { 0x0000U }, { { 20, 0 } }, type_catalog.text.fire_resistant_text, { { 0, 0 } } },
        /* 100:  resist cold */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.resist_cold_text,
          0x0002U, 0, 117, 0, 36, 0, 65,
          { 0x0000U }, { { 20, 0 } }, type_catalog.text.cold_resistant_text, { { 0, 0 } } },
        /* 101:  resist lightning */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.resist_lightning_text,
          0x0002U, 0, 117, 0, 36, 0, 80,
          { 0x0000U }, { { 20, 0 } }, type_catalog.text.lightning_resistant_text, { { 0, 0 } } },
        /* 102:  resist fear */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.resist_fear_text,
          0x0002U, 0, 117, 0, 36, 0, 42,
          { 0x0000U }, { { 20, 0 } }, type_catalog.text.courageous_text, { { 0, 0 } } },
        /* 103:  resist sleep */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.resist_sleep_text,
          0x0002U, 0, 117, 0, 36, 0, 98,
          { 0x0000U }, { { 20, 0 } }, type_catalog.text.alert_text, { { 0, 0 } } },
        /* 104:  trap door */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.trap_door_text,
          0x0000U, 0, 117, 0, 55, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 105:  speed */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.speed_text,
          0x00c2U, 0, 117, 0, 36, 0, 120,
          { 0x0418U }, { { 20, 0 } }, type_catalog.text.fast_text, { { 0, 0 } } },
        /* 106:  strength */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.strength_text,
          0x0042U, 0, 117, 0, 36, 0, 110,
          { 0x0406U }, { { 20, 0 } }, type_catalog.text.strong_text, { { 0, 0 } } },
        /* 107:  dexterity */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.dexterity_text,
          0x0042U, 0, 117, 0, 36, 0, 111,
          { 0x041eU }, { { 20, 0 } }, type_catalog.text.nimble_text, { { 0, 0 } } },
        /* 108:  intelligence */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.intelligence_text,
          0x0042U, 0, 117, 0, 36, 0, 113,
          { 0x041bU }, { { 20, 0 } }, type_catalog.text.intelligent_text, { { 0, 0 } } },
        /* 109:  wisdom */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.wisdom_text,
          0x0042U, 0, 117, 0, 36, 0, 114,
          { 0x0460U }, { { 20, 0 } }, type_catalog.text.wise_text, { { 0, 0 } } },
        /* 110:  constitution */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.constitution_text,
          0x0042U, 0, 117, 0, 36, 0, 112,
          { 0x0461U }, { { 20, 0 } }, type_catalog.text.sturdy_text, { { 0, 0 } } },
        /* 111:  charisma */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.charisma_text,
          0x0042U, 0, 117, 0, 36, 0, 115,
          { 0x0462U }, { { 20, 0 } }, type_catalog.text.cute_text, { { 0, 0 } } },
        /* 112:  slowness */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.slowness_text,
          0x0042U, 0, 117, 0, 36, 0, 176,
          { 0x0418U }, { { 20, 0 } }, type_catalog.text.slow_text, { { 0, 0 } } },
        /* 113:  weakness */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.weakness_text,
          0x00c2U, 0, 117, 0, 36, 0, 170,
          { 0x0406U }, { { 20, 0 } }, type_catalog.text.weak_text, { { 0, 0 } } },
        /* 114:  clumsiness */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.clumsiness_text,
          0x00c2U, 0, 117, 0, 36, 0, 171,
          { 0x041eU }, { { 20, 0 } }, type_catalog.text.clumsy_text, { { 0, 0 } } },
        /* 115:  stupidity */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.stupidity_text,
          0x00c2U, 0, 117, 0, 36, 0, 173,
          { 0x041bU }, { { 20, 0 } }, type_catalog.text.stupid_text, { { 0, 0 } } },
        /* 116:  irrationality */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.irrationality_text,
          0x00c2U, 0, 117, 0, 36, 0, 174,
          { 0x0460U }, { { 20, 0 } }, type_catalog.text.foolish_text, { { 0, 0 } } },
        /* 117:  succuming */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.succuming_text,
          0x00c2U, 0, 117, 0, 36, 0, 172,
          { 0x0461U }, { { 20, 0 } }, type_catalog.text.frail_text, { { 0, 0 } } },
        /* 118:  ugliness */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.ugliness_text,
          0x00c2U, 0, 117, 0, 36, 0, 175,
          { 0x0462U }, { { 20, 0 } }, type_catalog.text.ugly_text, { { 0, 0 } } },
        /* 119: random move */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.random_move_text,
          0x0000U, 32905, 61, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 120:  teleport to me */
        { { 9, 1, 8 }, 7, 0, type_catalog.text.teleport_to_me_text,
          0x0000U, 2213, 135, 0, 62, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 121:  vamptowolf */
        { { 9, 1, 8 }, 1, 0, type_catalog.text.vamptowolf_text,
          0x0200U, 2213, 135, 0, 65, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 122:  vamptobat */
        { { 9, 1, 8 }, 1, 0, type_catalog.text.vamptobat_text,
          0x0200U, 2213, 135, 0, 63, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 123:  vampregain */
        { { 9, 1, 8 }, 1, 0, type_catalog.text.vampregain_text,
          0x0200U, 4105, 135, 0, 64, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 124:  life suck */
        { { 9, 1, 8 }, 1, 0, type_catalog.text.life_suck_text,
          0x0000U, 4105, 117, 0, 67, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 125:  throw monster */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.throw_monster_text,
          0x0000U, 2213, 135, 0, 68, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 126:  summon demon */
        { { 20, 1, 8 }, 5, 0, type_catalog.text.summon_demon_text,
          0x0000U, 72, 70, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 127:  resist paralyze */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.resist_paralyze_text,
          0x000aU, 0, 117, 0, 36, 0, 94,
          { 0x0000U }, { { 20, 0 } }, type_catalog.text.paralyze_resistant_text, { { 0, 0 } } },
        /* 128:  resist stun */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.resist_stun_text,
          0x000aU, 0, 117, 0, 36, 0, 126,
          { 0x0000U }, { { 20, 0 } }, type_catalog.text.stun_resistant_text, { { 0, 0 } } },
        /* 129: unnamed action */
        { { 20, 1, 8 }, 5, 0, 0,
          0x0000U, 0, 0, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 130:  see through walls */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.see_through_walls_text,
          0x5000U, 0, 117, 0, 36, 0, 133,
          { 0x0008U }, { { 20, 0 } }, type_catalog.text.clairvoyant_text, { { 0, 0 } } },
        /* 131: stone touch */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.stone_touch_text,
          0x1000U, 9, 117, 0, 36, 0, 134,
          { 0x03feU }, { { 2, 0 } }, type_catalog.text.fossilized_text, { { 141, 0 } } },
        /* 132:  walk through walls */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.walk_through_walls_text,
          0x0000U, 0, 117, 0, 36, 0, 135,
          { 0x0000U }, { { 20, 0 } }, type_catalog.text.etherial_text, { { 0, 0 } } },
        /* 133:  food */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.detect_food_text.parts.food,
          0x0000U, 0, 0, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 134: shopkeeper */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.shopkeeper_text,
          0x0000U, 32768, 76, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 135:  slay evil */
        { { 1, 1, 8 }, 5, 0, type_catalog.text.slay_evil_text,
          0x0000U, 0, 0, 0, 77, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 136:  slay good */
        { { 1, 1, 8 }, 5, 0, type_catalog.text.slay_good_text,
          0x0000U, 0, 0, 0, 77, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 137:  slay dragon */
        { { 1, 1, 8 }, 5, 0, type_catalog.text.slay_dragon_text,
          0x0000U, 0, 0, 0, 77, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 138:  blind monster */
        { { 1, 1, 8 }, 1, 0, type_catalog.text.blind_monster_text,
          0x9100U, 4105, 117, 0, 36, 0, 38,
          { 0x0080U }, { { 10, 0 } }, type_catalog.text.blinded_text, { { 0, 0 } } },
        /* 139:  confusion */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.confusion_text,
          0x1100U, 4105, 117, 0, 36, 0, 137,
          { 0x0000U }, { { 10, 0 } }, type_catalog.text.confused_text, { { 0, 0 } } },
        /* 140: jump to target */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.jump_to_target_text,
          0x0000U, 2213, 79, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 141:  teleport control */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.teleport_control_text,
          0x0002U, 0, 117, 0, 36, 0, 138,
          { 0x0000U }, { { 40, 0 } }, type_catalog.text.able_to_control_teleport_text, { { 0, 0 } } },
        /* 142:  possess monster */
        { { 1, 1, 8 }, 1, 0, type_catalog.text.possess_monster_text,
          0x1108U, 4105, 117, 0, 36, 0, 139,
          { 0x03feU }, { { 0, 0 } }, 0, { { 80, 0 } } },
        /* 143:  mastery */
        { { 1, 1, 8 }, 1, 0, type_catalog.text.mastery_text,
          0x1008U, 4105, 117, 0, 36, 0, -32690,
          { 0x0417U }, { { 1, 0 } }, type_catalog.text.dominating_text, { { 135, 0 } } },
        /* 144:  monster pray */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.monster_pray_text,
          0x0000U, 32768, 82, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 145:  steal */
        { { 1, 1, 8 }, 1, 0, type_catalog.text.steal_text,
          0x0000U, 4105, 117, 0, 84, 0, 0,
          { 0x0000U }, { { 40, 0 } }, 0, { { 0, 0 } } },
        /* 146:  wakeup area */
        { { 9, 1, 8 }, 1, 0, type_catalog.text.wakeup_area_text,
          0x0001U, 2213, 138, 0, 85, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 147:  throw item */
        { { 9, 1, 8 }, 1, 0, type_catalog.text.throw_item_text,
          0x0000U, 4365, 10, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 148:  summon undead */
        { { 9, 1, 8 }, 1, 0, type_catalog.text.summon_undead_text,
          0x0000U, 2213, 135, 0, 0, 88, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 149:  clone self */
        { { 9, 1, 8 }, 1, 0, type_catalog.text.clone_self_text,
          0x0000U, 2213, 135, 0, 87, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 150:  restore mana */
        { { 9, 1, 8 }, 1, 0, type_catalog.text.restore_mana_text,
          0x0000U, 4105, 117, 0, 97, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 151:  recharging */
        { { 9, 1, 8 }, 1, 0, type_catalog.text.recharging_text,
          0x0000U, 4105, 117, 98, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 152:  spray web */
        { { 9, 1, 8 }, 7, 0, type_catalog.text.spray_web_text,
          0x0000U, 2213, 135, 0, 0, 99, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 153:  shield enemy */
        { { 3, 3, 8 }, 1, 43, type_catalog.text.shield_enemy_text,
          0x0082U, 72, 117, 0, 36, 0, 161,
          { 0x0408U }, { { 20, 0 } }, type_catalog.text.clumsy_text, { { 0, 0 } } },
        /* 154:  aid enemy */
        { { 3, 3, 8 }, 1, 43, type_catalog.text.aid_enemy_text,
          0x00c2U, 72, 117, 0, 36, 0, 162,
          { 0x0409U }, { { 20, 0 } }, type_catalog.text.ineffective_text, { { 0, 0 } } },
        /* 155:  vulnerability */
        { { 3, 3, 8 }, 1, 43, type_catalog.text.vulnerability_text,
          0x00c2U, 4105, 117, 0, 36, 0, 163,
          { 0x040aU }, { { 20, 0 } }, type_catalog.text.vulnerable_text, { { 0, 0 } } },
        /* 156:  hallucination */
        { { 3, 3, 8 }, 1, 0, type_catalog.text.hallucination_text,
          0x5440U, 4105, 117, 0, 36, 0, 150,
          { 0x0010U }, { { 20, 0 } }, type_catalog.text.freaked_out_text, { { 0, 0 } } },
        /* 157:  air elemental control */
        { { 15, 12, 8 }, 1, 0, type_catalog.text.air_elemental_control_text,
          0x1000U, 0, 135, 0, 100, 0, 0,
          { 0x0014U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 158:  water elemental control */
        { { 15, 12, 8 }, 1, 0, type_catalog.text.water_elemental_control_text,
          0x1000U, 0, 135, 0, 100, 0, 0,
          { 0x0014U }, { { 1, 0 } }, 0, { { 0, 0 } } },
        /* 159:  earth elemental control */
        { { 15, 12, 8 }, 1, 0, type_catalog.text.earth_elemental_control_text,
          0x1000U, 0, 135, 0, 100, 0, 0,
          { 0x0014U }, { { 2, 0 } }, 0, { { 0, 0 } } },
        /* 160:  fire elemental control */
        { { 15, 12, 8 }, 1, 0, type_catalog.text.fire_elemental_control_text,
          0x1000U, 0, 135, 0, 100, 0, 0,
          { 0x0014U }, { { 3, 0 } }, 0, { { 0, 0 } } },
        /* 161:  alchemy */
        { { 15, 12, 8 }, 1, 0, type_catalog.text.alchemy_text,
          0x0000U, 0, 101, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 162:  breathe water */
        { { 3, 1, 8 }, 1, 0, type_catalog.text.breathe_water_text,
          0x0002U, 0, 117, 0, 36, 0, 93,
          { 0x0002U }, { { 20, 0 } }, type_catalog.text.amphibious_text, { { 0, 0 } } },
        /* 163:  demon control */
        { { 15, 12, 8 }, 1, 0, type_catalog.text.demon_control_text,
          0x1000U, 0, 135, 0, 100, 0, 0,
          { 0x0007U }, { { 255, 255 } }, 0, { { 0, 0 } } },
        /* 164:  enchant to hit */
        { { 3, 3, 8 }, 1, 43, type_catalog.text.enchant_to_hit_text,
          0x0040U, 72, 117, 0, 162, 0, 153,
          { 0x0408U }, { { 10, 0 } }, type_catalog.text.enchanted_text, { { 0, 0 } } },
        /* 165:  enchant to dam */
        { { 3, 3, 8 }, 1, 43, type_catalog.text.enchant_to_dam_text,
          0x0040U, 72, 117, 0, 162, 0, 154,
          { 0x0409U }, { { 10, 0 } }, type_catalog.text.enchanted_text, { { 0, 0 } } },
        /* 166:  enchant armor class */
        { { 3, 3, 8 }, 1, 43, type_catalog.text.enchant_armor_class_text,
          0x0040U, 72, 117, 0, 162, 0, 155,
          { 0x040aU }, { { 10, 0 } }, type_catalog.text.enchanted_text, { { 0, 0 } } },
        /* 167: monster fly */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.monster_fly_text,
          0x0000U, 2301, 168, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 168: monster land */
        { { 1, 0, 8 }, 30, 0, type_catalog.text.monster_land_text,
          0x0000U, 9, 169, 0, 0, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 169:  summon animal */
        { { 9, 1, 8 }, 1, 0, type_catalog.text.summon_animal_text,
          0x0000U, 2213, 135, 0, 0, 170, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 170:  knowledge */
        { { 1, 1, 8 }, 1, 0, type_catalog.text.knowledge_text,
          0x1100U, 4105, 117, 0, 36, 0, 168,
          { 0x0000U }, { { 10, 0 } }, type_catalog.text.knowledgable_text, { { 0, 0 } } },
        /* 171:  stone to flesh */
        { { 1, 1, 8 }, 1, 0, type_catalog.text.stone_to_flesh_text,
          0x1100U, 4105, 117, 0, 171, 0, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
        /* 172:  stuck trap */
        { { 1, 1, 8 }, 1, 0, type_catalog.text.stuck_trap_text,
          0x9100U, 4105, 117, 0, 36, 0, 131,
          { 0x0040U }, { { 40, 0 } }, type_catalog.text.stuck_text, { { 0, 0 } } },
        /* 173:  fog cloud */
        { { 3, 4, 8 }, 16, 35, type_catalog.text.fog_cloud_text,
          0x0008U, 6149, 136, 0, 176, 15, 177,
          { 0x0000U }, { { 10, 0 } }, 0, { { 0, 0 } } },
        /* 174:  poison cloud */
        { { 3, 4, 8 }, 16, 35, type_catalog.text.poison_cloud_text,
          0x0008U, 4101, 136, 0, 57, 15, -32739,
          { 0x0000U }, { { 10, 0 } }, 0, { { 0, 0 } } },
        /* 175:  stink cloud */
        { { 3, 4, 8 }, 16, 35, type_catalog.text.stink_cloud_text,
          0x0008U, 6149, 136, 0, 20, 15, -32720,
          { 0x0000U }, { { 10, 0 } }, 0, { { 0, 0 } } },
        /* 176:  make wall */
        { { 9, 5, 8 }, 1, 0, type_catalog.text.make_wall_text,
          0x0010U, 0, 137, 0, 0, 175, 0,
          { 0x0000U }, { { 0, 0 } }, 0, { { 0, 0 } } },
    },
    {
        0, /* 0: no handler */
        (qmajik_untyped_effect_handler)apply_blessing, /* 1 */
        (qmajik_untyped_effect_handler)apply_actor_curse, /* 2 */
        (qmajik_untyped_effect_handler)update_paralyzed_actor, /* 3 */
        (qmajik_untyped_effect_handler)adjust_scrolling_view, /* 4 */
        (qmajik_untyped_effect_handler)apply_definition_spell, /* 5 */
        (qmajik_untyped_effect_handler)process_flinch, /* 6 */
        (qmajik_untyped_effect_handler)create_map_field, /* 7 */
        (qmajik_untyped_effect_handler)apply_range_gated_effect, /* 8 */
        (qmajik_untyped_effect_handler)resolve_actor_cast, /* 9 */
        (qmajik_untyped_effect_handler)throw_actor_item, /* 10 */
        (qmajik_untyped_effect_handler)process_target_interaction, /* 11 */
        (qmajik_untyped_effect_handler)confused_wander_or_pursue_tick, /* 12 */
        (qmajik_untyped_effect_handler)apply_fear, /* 13 */
        (qmajik_untyped_effect_handler)create_poison_effects, /* 14 */
        (qmajik_untyped_effect_handler)generate_map_field, /* 15 */
        (qmajik_untyped_effect_handler)create_definition_field, /* 16 */
        (qmajik_untyped_effect_handler)apply_pool_immersion, /* 17 */
        (qmajik_untyped_effect_handler)update_actor_smoke_damage, /* 18 */
        (qmajik_untyped_effect_handler)resolve_weapon_impact, /* 19 */
        (qmajik_untyped_effect_handler)apply_noxious_gas, /* 20 */
        (qmajik_untyped_effect_handler)apply_scaled_effect_one, /* 21 */
        (qmajik_untyped_effect_handler)add_cell_light, /* 22 */
        (qmajik_untyped_effect_handler)subtract_cell_light, /* 23 */
        (qmajik_untyped_effect_handler)apply_scaled_effect_two, /* 24 */
        (qmajik_untyped_effect_handler)apply_light, /* 25 */
        (qmajik_untyped_effect_handler)relocate_actor, /* 26 */
        (qmajik_untyped_effect_handler)relocate_feature_distant, /* 27 */
        (qmajik_untyped_effect_handler)reduce_fear, /* 28 */
        (qmajik_untyped_effect_handler)finish_item_poisoning, /* 29 */
        (qmajik_untyped_effect_handler)apply_actor_linked_effects, /* 30 */
        (qmajik_untyped_effect_handler)poison_item, /* 31 */
        (qmajik_untyped_effect_handler)create_record_effect, /* 32 */
        (qmajik_untyped_effect_handler)create_actor_touch_effect, /* 33 */
        (qmajik_untyped_effect_handler)phase_actor_away, /* 34 */
        (qmajik_untyped_effect_handler)resolve_strike_damage, /* 35 */
        (qmajik_untyped_effect_handler)apply_definition_effect, /* 36 */
        (qmajik_untyped_effect_handler)possibly_escape_charm, /* 37 */
        (qmajik_untyped_effect_handler)apply_poison_damage, /* 38 */
        (qmajik_untyped_effect_handler)update_actor_revival, /* 39 */
        (qmajik_untyped_effect_handler)remove_item_curse, /* 40 */
        (qmajik_untyped_effect_handler)create_curse_effects, /* 41 */
        (qmajik_untyped_effect_handler)apply_actor_impact, /* 42 */
        (qmajik_untyped_effect_handler)process_collision_effect, /* 43 */
        (qmajik_untyped_effect_handler)halve_target_record, /* 44 */
        (qmajik_untyped_effect_handler)apply_actor_resource_drain, /* 45 */
        (qmajik_untyped_effect_handler)attach_scheduled_item_effect, /* 46 */
        (qmajik_untyped_effect_handler)apply_guarded_effect, /* 47 */
        (qmajik_untyped_effect_handler)update_map_display_cell, /* 48 */
        (qmajik_untyped_effect_handler)refresh_empty_mapchar, /* 49 */
        (qmajik_untyped_effect_handler)refresh_object_cell, /* 50 */
        (qmajik_untyped_effect_handler)choose_retreat_direction, /* 51 */
        (qmajik_untyped_effect_handler)tame_monster, /* 52 */
        (qmajik_untyped_effect_handler)feed_actor, /* 53 */
        (qmajik_untyped_effect_handler)reveal_hidden_hazard, /* 54 */
        (qmajik_untyped_effect_handler)select_mode_six_and_show_text, /* 55 */
        (qmajik_untyped_effect_handler)clear_map_hazard, /* 56 */
        (qmajik_untyped_effect_handler)apply_poison, /* 57 */
        (qmajik_untyped_effect_handler)split_source_records, /* 58 */
        (qmajik_untyped_effect_handler)split_source_records, /* 59 */
        (qmajik_untyped_effect_handler)split_source_records, /* 60 */
        (qmajik_untyped_effect_handler)choose_random_action, /* 61 */
        (qmajik_untyped_effect_handler)teleport_actor, /* 62 */
        (qmajik_untyped_effect_handler)change_focus_glyph_b, /* 63 */
        (qmajik_untyped_effect_handler)change_focus_glyph_v, /* 64 */
        (qmajik_untyped_effect_handler)change_focus_glyph_a, /* 65 */
        (qmajik_untyped_effect_handler)regenerate_focus_actor, /* 66 */
        (qmajik_untyped_effect_handler)drain_experience_level, /* 67 */
        (qmajik_untyped_effect_handler)apply_age_displacement, /* 68 */
        (qmajik_untyped_effect_handler)summon_monster_by_name, /* 69 */
        (qmajik_untyped_effect_handler)spawn_timed_context_effect, /* 70 */
        (qmajik_untyped_effect_handler)move_selected_object, /* 71 */
        (qmajik_untyped_effect_handler)drain_aura_bearer, /* 72 */
        (qmajik_untyped_effect_handler)identify_item_by_level, /* 73 */
        (qmajik_untyped_effect_handler)dispatch_acting_item_failure, /* 74 */
        (qmajik_untyped_effect_handler)apply_pit_trap, /* 75 */
        (qmajik_untyped_effect_handler)shopkeeper_track_customer, /* 76 */
        (qmajik_untyped_effect_handler)apply_conditional_damage, /* 77 */
        (qmajik_untyped_effect_handler)clear_blindness_status, /* 78 */
        (qmajik_untyped_effect_handler)update_actor_jump, /* 79 */
        (qmajik_untyped_effect_handler)object_confusion_effect_tick, /* 80 */
        (qmajik_untyped_effect_handler)remove_spirit, /* 81 */
        (qmajik_untyped_effect_handler)update_deity_prayer, /* 82 */
        (qmajik_untyped_effect_handler)craft_item_attachment, /* 83 */
        (qmajik_untyped_effect_handler)resolve_actor_theft, /* 84 */
        (qmajik_untyped_effect_handler)wake_on_noise, /* 85 */
        (qmajik_untyped_effect_handler)apply_actor_boost, /* 86 */
        (qmajik_untyped_effect_handler)apply_random_focus_action, /* 87 */
        (qmajik_untyped_effect_handler)apply_source_focus_action, /* 88 */
        (qmajik_untyped_effect_handler)create_sensitivity, /* 89 */
        (qmajik_untyped_effect_handler)apply_rank_gated_focus_link, /* 90 */
        (qmajik_untyped_effect_handler)apply_protection, /* 91 */
        (qmajik_untyped_effect_handler)trigger_cell_transition, /* 92 */
        (qmajik_untyped_effect_handler)apply_fleeing_if_vulnerable, /* 93 */
        (qmajik_untyped_effect_handler)cure_poison, /* 94 */
        (qmajik_untyped_effect_handler)apply_healing_or_pain, /* 95 */
        (qmajik_untyped_effect_handler)refresh_object_glyph, /* 96 */
        (qmajik_untyped_effect_handler)add_scaled_charge, /* 97 */
        (qmajik_untyped_effect_handler)process_charged_wand, /* 98 */
        (qmajik_untyped_effect_handler)create_item_in_empty_cell, /* 99 */
        (qmajik_untyped_effect_handler)apply_effect_if_type_matches, /* 100 */
        (qmajik_untyped_effect_handler)mix_carried_potions, /* 101 */
        (qmajik_untyped_effect_handler)consume_eligible_effect, /* 102 */
        (qmajik_untyped_effect_handler)apply_visible_impact, /* 103 */
        (qmajik_untyped_effect_handler)apply_probabilistic_actor_damage, /* 104 */
        (qmajik_untyped_effect_handler)update_actor_directed_walk, /* 105 */
        (qmajik_untyped_effect_handler)apply_bounded_area, /* 106 */
        (qmajik_untyped_effect_handler)spread_map_effect, /* 107 */
        (qmajik_untyped_effect_handler)apply_effect_at_compact_position, /* 108 */
        (qmajik_untyped_effect_handler)apply_pair_at_compact_position, /* 109 */
        (qmajik_untyped_effect_handler)execute_position_callbacks, /* 110 */
        (qmajik_untyped_effect_handler)execute_item_callbacks, /* 111 */
        (qmajik_untyped_effect_handler)apply_positioned_chain, /* 112 */
        (qmajik_untyped_effect_handler)execute_cell_position_callbacks, /* 113 */
        (qmajik_untyped_effect_handler)dispatch_kind_descriptor, /* 114 */
        (qmajik_untyped_effect_handler)apply_effect_at_actor_position, /* 115 */
        (qmajik_untyped_effect_handler)apply_pair_at_actor_position, /* 116 */
        (qmajik_untyped_effect_handler)dispatch_item_action, /* 117 */
        (qmajik_untyped_effect_handler)hunger_progression_turn, /* 118 */
        (qmajik_untyped_effect_handler)draw_six_line_panel, /* 119 */
        (qmajik_untyped_effect_handler)show_wall_collision_message, /* 120 */
        (qmajik_untyped_effect_handler)show_closed_door_message, /* 121 */
        (qmajik_untyped_effect_handler)inspect_current_cell, /* 122 */
        (qmajik_untyped_effect_handler)apply_actor_effect, /* 123 */
        (qmajik_untyped_effect_handler)show_triggered_trap_message, /* 124 */
        (qmajik_untyped_effect_handler)show_cursed_item_message, /* 125 */
        (qmajik_untyped_effect_handler)dispatch_acting_item_success, /* 126 */
        (qmajik_untyped_effect_handler)apply_current_action_pair, /* 127 */
        (qmajik_untyped_effect_handler)drain_positioned_actor, /* 128 */
        (qmajik_untyped_effect_handler)apply_two_operations, /* 129 */
        (qmajik_untyped_effect_handler)apply_web_to_actor, /* 130 */
        (qmajik_untyped_effect_handler)record_value_plus, /* 131 */
        (qmajik_untyped_effect_handler)dispatch_acting_item_success_alt, /* 132 */
        (qmajik_untyped_effect_handler)apply_entity_pending_command, /* 133 */
        (qmajik_untyped_effect_handler)clear_food_abuse, /* 134 */
        (qmajik_untyped_effect_handler)apply_actor_action, /* 135 */
        (qmajik_untyped_effect_handler)execute_selected_action, /* 136 */
        (qmajik_untyped_effect_handler)begin_actor_touch, /* 137 */
        (qmajik_untyped_effect_handler)apply_actor_effect_chain, /* 138 */
        (qmajik_untyped_effect_handler)report_lingering_status, /* 139 */
        (qmajik_untyped_effect_handler)update_actor_fleeing, /* 140 */
        (qmajik_untyped_effect_handler)apply_random_intoxication, /* 141 */
        (qmajik_untyped_effect_handler)detach_and_free_effect, /* 142 */
        (qmajik_untyped_effect_handler)decay_record, /* 143 */
        (qmajik_untyped_effect_handler)add_high_level_value, /* 144 */
        (qmajik_untyped_effect_handler)add_low_level_value, /* 145 */
        (qmajik_untyped_effect_handler)report_visible_effect, /* 146 */
        (qmajik_untyped_effect_handler)release_bound_actor, /* 147 */
        (qmajik_untyped_effect_handler)tamed_follower_turn, /* 148 */
        (qmajik_untyped_effect_handler)npc_seek_wander_tick, /* 149 */
        (qmajik_untyped_effect_handler)clear_other_flags, /* 150 */
        (qmajik_untyped_effect_handler)decay_position_record, /* 151 */
        (qmajik_untyped_effect_handler)update_decaying_record, /* 152 */
        (qmajik_untyped_effect_handler)accumulate_record_value, /* 153 */
        (qmajik_untyped_effect_handler)update_active_record_value, /* 154 */
        (qmajik_untyped_effect_handler)deity_favor_tick, /* 155 */
        (qmajik_untyped_effect_handler)apply_cell_silence, /* 156 */
        (qmajik_untyped_effect_handler)teleport_group_action, /* 157 */
        (qmajik_untyped_effect_handler)draw_six_line_panel, /* 158 */
        (qmajik_untyped_effect_handler)draw_six_line_panel, /* 159 */
        (qmajik_untyped_effect_handler)show_if_selected_record, /* 160 */
        (qmajik_untyped_effect_handler)show_rumor_event, /* 161 */
        (qmajik_untyped_effect_handler)apply_potion_to_held_item, /* 162 */
        (qmajik_untyped_effect_handler)transfer_selected_item, /* 163 */
        (qmajik_untyped_effect_handler)apply_action_at_position, /* 164 */
        (qmajik_untyped_effect_handler)update_actor_wandering, /* 165 */
        (qmajik_untyped_effect_handler)move_toward_linked_actor, /* 166 */
        (qmajik_untyped_effect_handler)object_tell_time_effect, /* 167 */
        (qmajik_untyped_effect_handler)start_flying, /* 168 */
        (qmajik_untyped_effect_handler)possibly_land, /* 169 */
        (qmajik_untyped_effect_handler)update_focused_actor, /* 170 */
        (qmajik_untyped_effect_handler)restore_actor_resources, /* 171 */
        (qmajik_untyped_effect_handler)draw_six_line_panel, /* 172 */
        (qmajik_untyped_effect_handler)spawn_random_single_record, /* 173 */
        (qmajik_untyped_effect_handler)update_timed_effect, /* 174 */
        (qmajik_untyped_effect_handler)mark_wall_cell, /* 175 */
        (qmajik_untyped_effect_handler)warn_about_fog, /* 176 */
        (qmajik_untyped_effect_handler)draw_six_line_panel, /* 177 */
    },
    {
        type_catalog.text.reaction_scream_text, /* reaction_scream */
        type_catalog.text.reaction_twitch_text, /* reaction_twitch */
        type_catalog.text.reaction_spin_text, /* reaction_spin */
        type_catalog.text.reaction_jump_text, /* reaction_jump */
        type_catalog.text.reaction_hiss_text, /* reaction_hiss */
        type_catalog.text.reaction_growl_text, /* reaction_growl */
        type_catalog.text.reaction_run_text, /* reaction_run */
        type_catalog.text.reaction_sway_text, /* reaction_sway */
        type_catalog.text.reaction_aggressive_text, /* reaction_aggressive */
        type_catalog.text.reaction_flinch_text, /* reaction_flinch */
        type_catalog.text.reaction_tantrum_text, /* reaction_tantrum */
        type_catalog.text.reaction_moan_text, /* reaction_moan */
        type_catalog.text.reaction_charge_text, /* reaction_charge */
    },
    { 0, 9, 8, 7, 6, 5, 4, 3, 2, 1 },
    0,
    0,
    {
        " magic mapping", /* magic_mapping_text */
        " detect item", /* detect_item_text */
        { " detect food" }, /* detect_food_text */
        " detect monster", /* detect_monster_text */
        " detect traps", /* detect_traps_text */
        " magic missle", /* magic_missle_text */
        " bless", /* bless_text */
        "blessed", /* blessed_text */
        " curse", /* curse_text */
        "cursed", /* cursed_text */
        " die command", /* die_command_text */
        "dead", /* dead_text */
        " halt command", /* halt_command_text */
        "held", /* held_text */
        " quit command", /* quit_command_text */
        "unmotivated", /* unmotivated_text */
        " charm monster", /* charm_monster_text */
        "charmed", /* charmed_text */
        " splash monsters", /* splash_monsters_text */
        " drown monster", /* drown_monster_text */
        " create water", /* create_water_text */
        " catch fire", /* catch_fire_text */
        " light this loc", /* light_this_loc_text */
        " darken this loc", /* darken_this_loc_text */
        " burning", /* burning_text */
        " smoke", /* smoke_text */
        " freeze", /* freeze_text */
        "frozen", /* frozen_text */
        " accuracy", /* accuracy_text */
        "accurate", /* accurate_text */
        " amplify damage", /* amplify_damage_text */
        "lethal", /* lethal_text */
        " protection", /* protection_text */
        "protected", /* protected_text */
        " displacement", /* displacement_text */
        "elusive", /* elusive_text */
        " transcription", /* transcription_text */
        " weave spell", /* weave_spell_text */
        " mend item", /* mend_item_text */
        " lightning bolt", /* lightning_bolt_text */
        " poison", /* poison_text */
        "poisoned", /* poisoned_text */
        " resist poison", /* resist_poison_text */
        "poison resistant", /* poison_resistant_text */
        " stun", /* stun_text */
        "stunned", /* stunned_text */
        " smoke cloud", /* smoke_cloud_text */
        " phase door", /* phase_door_text */
        " spoil food", /* spoil_food_text */
        " turn undead", /* turn_undead_text */
        " cure poison", /* cure_poison_text */
        " heal", /* heal_text */
        " fire bolt", /* fire_bolt_text */
        " paralyze", /* paralyze_text */
        "paralyzed", /* paralyzed_text */
        " make item light source", /* make_item_light_source_text */
        "increase", /* increase_text */
        " make item dark source", /* make_item_dark_source_text */
        "dim", /* dim_text */
        " concussion", /* concussion_text */
        " purify", /* purify_text */
        " unpurify", /* unpurify_text */
        " unmask monster", /* unmask_monster_text */
        "incisive", /* incisive_text */
        " silence", /* silence_text */
        "silenced", /* silenced_text */
        " acid", /* acid_text */
        " stink", /* stink_text */
        " holy", /* holy_text */
        " unholy", /* unholy_text */
        " prayer", /* prayer_text */
        " cursed'", /* cursed_text_2 */
        " remove curse", /* remove_curse_text */
        " identify item", /* identify_item_text */
        " line of cold", /* line_of_cold_text */
        " line of fire", /* line_of_fire_text */
        " line of lightning", /* line_of_lightning_text */
        { " detect evil" }, /* detect_evil_text */
        { " detect good" }, /* detect_good_text */
        " tunnelling", /* tunnelling_text */
        " sheet of cold", /* sheet_of_cold_text */
        " sheet of fire", /* sheet_of_fire_text */
        " sheet of lightning", /* sheet_of_lightning_text */
        " teleportation", /* teleportation_text */
        " invisibility", /* invisibility_text */
        "invisible", /* invisible_text */
        " see invisible", /* see_invisible_text */
        "able to see invisible", /* able_to_see_invisible_text */
        " protect from evil", /* protect_from_evil_text */
        " protect from good", /* protect_from_good_text */
        " dispell magic", /* dispell_magic_text */
        " paralyze area", /* paralyze_area_text */
        " fear", /* fear_text */
        "afraid", /* afraid_text */
        " remove fear", /* remove_fear_text */
        " acid cloud", /* acid_cloud_text */
        " water pool", /* water_pool_text */
        " acid pool", /* acid_pool_text */
        " see in dark", /* see_in_dark_text */
        "infra-sensitive", /* infra_sensitive_text */
        " telekinese object", /* telekinese_object_text */
        " tame monster", /* tame_monster_text */
        " fireball", /* fireball_text */
        " lightning ball", /* lightning_ball_text */
        " cold ball", /* cold_ball_text */
        " summon monster", /* summon_monster_text */
        " cure blindness", /* cure_blindness_text */
        " exorcise", /* exorcise_text */
        " fly", /* fly_text */
        "airborne", /* airborne_text */
        " detect magic", /* detect_magic_text */
        " levitate", /* levitate_text */
        "buoyant", /* buoyant_text */
        " teleport group", /* teleport_group_text */
        "strike", /* strike_text */
        "claw", /* claw_text */
        "bite", /* bite_text */
        "sting", /* sting_text */
        "slime", /* slime_text */
        "crush", /* crush_text */
        "entangle", /* entangle_text */
        "tentacle strike", /* tentacle_strike_text */
        "move to target", /* move_to_target_text */
        "run away", /* run_away_text */
        " resist heat", /* resist_heat_text */
        "fire resistant", /* fire_resistant_text */
        " resist cold", /* resist_cold_text */
        "cold resistant", /* cold_resistant_text */
        " resist lightning", /* resist_lightning_text */
        "lightning resistant", /* lightning_resistant_text */
        " resist fear", /* resist_fear_text */
        "courageous", /* courageous_text */
        " resist sleep", /* resist_sleep_text */
        "alert", /* alert_text */
        " trap door", /* trap_door_text */
        " speed", /* speed_text */
        "fast", /* fast_text */
        " strength", /* strength_text */
        "strong", /* strong_text */
        " dexterity", /* dexterity_text */
        "nimble", /* nimble_text */
        " intelligence", /* intelligence_text */
        "intelligent", /* intelligent_text */
        " wisdom", /* wisdom_text */
        "wise", /* wise_text */
        " constitution", /* constitution_text */
        "sturdy", /* sturdy_text */
        " charisma", /* charisma_text */
        "cute", /* cute_text */
        " slowness", /* slowness_text */
        "slow", /* slow_text */
        " weakness", /* weakness_text */
        "weak", /* weak_text */
        " clumsiness", /* clumsiness_text */
        "clumsy", /* clumsy_text */
        " stupidity", /* stupidity_text */
        "stupid", /* stupid_text */
        " irrationality", /* irrationality_text */
        "foolish", /* foolish_text */
        " succuming", /* succuming_text */
        "frail", /* frail_text */
        " ugliness", /* ugliness_text */
        "ugly", /* ugly_text */
        "random move", /* random_move_text */
        " teleport to me", /* teleport_to_me_text */
        " vamptowolf", /* vamptowolf_text */
        " vamptobat", /* vamptobat_text */
        " vampregain", /* vampregain_text */
        " life suck", /* life_suck_text */
        " throw monster", /* throw_monster_text */
        " summon demon", /* summon_demon_text */
        " resist paralyze", /* resist_paralyze_text */
        "paralyze resistant", /* paralyze_resistant_text */
        " resist stun", /* resist_stun_text */
        "stun resistant", /* stun_resistant_text */
        " see through walls", /* see_through_walls_text */
        "clairvoyant", /* clairvoyant_text */
        "stone touch", /* stone_touch_text */
        "fossilized", /* fossilized_text */
        " walk through walls", /* walk_through_walls_text */
        "etherial", /* etherial_text */
        "shopkeeper", /* shopkeeper_text */
        " slay evil", /* slay_evil_text */
        " slay good", /* slay_good_text */
        " slay dragon", /* slay_dragon_text */
        " blind monster", /* blind_monster_text */
        "blinded", /* blinded_text */
        " confusion", /* confusion_text */
        "confused", /* confused_text */
        "jump to target", /* jump_to_target_text */
        " teleport control", /* teleport_control_text */
        "able to control teleport", /* able_to_control_teleport_text */
        " possess monster", /* possess_monster_text */
        " mastery", /* mastery_text */
        "dominating", /* dominating_text */
        " monster pray", /* monster_pray_text */
        " steal", /* steal_text */
        " wakeup area", /* wakeup_area_text */
        " throw item", /* throw_item_text */
        " summon undead", /* summon_undead_text */
        " clone self", /* clone_self_text */
        " restore mana", /* restore_mana_text */
        " recharging", /* recharging_text */
        " spray web", /* spray_web_text */
        " shield enemy", /* shield_enemy_text */
        " aid enemy", /* aid_enemy_text */
        "ineffective", /* ineffective_text */
        " vulnerability", /* vulnerability_text */
        "vulnerable", /* vulnerable_text */
        " hallucination", /* hallucination_text */
        "freaked out", /* freaked_out_text */
        " air elemental control", /* air_elemental_control_text */
        " water elemental control", /* water_elemental_control_text */
        " earth elemental control", /* earth_elemental_control_text */
        " fire elemental control", /* fire_elemental_control_text */
        " alchemy", /* alchemy_text */
        " breathe water", /* breathe_water_text */
        "amphibious", /* amphibious_text */
        " demon control", /* demon_control_text */
        " enchant to hit", /* enchant_to_hit_text */
        "enchanted", /* enchanted_text */
        " enchant to dam", /* enchant_to_dam_text */
        " enchant armor class", /* enchant_armor_class_text */
        "monster fly", /* monster_fly_text */
        "monster land", /* monster_land_text */
        " summon animal", /* summon_animal_text */
        " knowledge", /* knowledge_text */
        "knowledgable", /* knowledgable_text */
        " stone to flesh", /* stone_to_flesh_text */
        " stuck trap", /* stuck_trap_text */
        "stuck", /* stuck_text */
        " fog cloud", /* fog_cloud_text */
        " poison cloud", /* poison_cloud_text */
        " stink cloud", /* stink_cloud_text */
        " make wall", /* make_wall_text */
        " screams in pain", /* reaction_scream_text */
        " jerks and twitches", /* reaction_twitch_text */
        " spins and shrieks", /* reaction_spin_text */
        " jumps in anger", /* reaction_jump_text */
        " hisses", /* reaction_hiss_text */
        " growls", /* reaction_growl_text */
        " considers running away", /* reaction_run_text */
        " sways back and forth", /* reaction_sway_text */
        " looks aggressive", /* reaction_aggressive_text */
        " flinches", /* reaction_flinch_text */
        " throws a tantrum", /* reaction_tantrum_text */
        " moans in agony", /* reaction_moan_text */
        " charges", /* reaction_charge_text */
        "The Human", /* disguised_actor_subject_text */
        "It", /* distant_actor_subject_text */
        "The ", /* visible_actor_subject_prefix_text */
        "taoe1", /* touch_internal_error_text */
        "touch what?", /* touch_prompt_text */
        "aborted", /* action_aborted_text */
        "target is too far away!", /* target_too_far_text */
        "touch item on (f)loor or in your (e)quipment? <esc>", /* touch_location_prompt_text */
        "you are levitated and cannot touch the ground", /* levitated_cannot_touch_text */
        "nothing to touch here!", /* nothing_to_touch_text */
        "none", /* none_text */
        "not wearing anyth", /* not_wearing_anything_text */
    }
};
