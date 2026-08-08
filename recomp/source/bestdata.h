#ifndef QMAJIK_BESTIARY_DATA_H
#define QMAJIK_BESTIARY_DATA_H

#include "actors.h"

/* Five-byte name/rank records occupy the first part of the bestiary image.
   Slot zero is intentionally empty; the remaining slots are adjective,
   colour, age, and condition names used by creature descriptions. */
typedef struct qmajik_bestiary_name_entry {
    char far *name;
    unsigned char rank;
} qmajik_bestiary_name_entry;

/* Starting indices of the optional form-name runs within
   bestiary_data.form_name_indices. */
enum qmajik_bestiary_form_name_index {
    FORM_NAME_DRAGON_INDEX = 0,
    FORM_NAME_DRAG_LIZARD_INDEX = 7,
    FORM_NAME_DRAG_BAT_INDEX = 16,
    FORM_NAME_ANIMAL_INDEX = 23,
    FORM_NAME_HUMANOID_INDEX = 28,
    FORM_NAME_UNDEAD_INDEX = 33
};

/* Starting actor_templates index for each creature kind. */
enum qmajik_bestiary_kind_template_index {
    KIND_TEMPLATE_HUMAN = 196,
    KIND_TEMPLATE_MOLD = 132,
    KIND_TEMPLATE_ANIMAL = 148,
    KIND_TEMPLATE_UNDEAD = 63,
    KIND_TEMPLATE_LICH = 78,
    KIND_TEMPLATE_VAMPIRE = 114,
    KIND_TEMPLATE_WRAITH = 106,
    KIND_TEMPLATE_DEMON = 84,
    KIND_TEMPLATE_DEVIL = 97,
    KIND_TEMPLATE_GHOST = 70,
    KIND_TEMPLATE_INSECT = 178,
    KIND_TEMPLATE_DRAGON = 0,
    KIND_TEMPLATE_GIANT = 122,
    KIND_TEMPLATE_ORC = 23,
    KIND_TEMPLATE_GOBLIN = 43,
    KIND_TEMPLATE_FROG = 168,
    KIND_TEMPLATE_FAIRY = 50,
    KIND_TEMPLATE_CARNIVOROUS_PLANT = 141,
    KIND_TEMPLATE_TROLL = 29,
    KIND_TEMPLATE_JELLY = 222,
    KIND_TEMPLATE_ELEMENTAL = 230,
    KIND_TEMPLATE_ANGEL = 234,
    KIND_TEMPLATE_FISH = 238,
    KIND_TEMPLATE_END = 247
};

enum qmajik_bestiary_class_grant_layout {
    QMAJIK_CLASS_GRANT_TABLE_ENTRIES = 16,
    QMAJIK_CLASS_FLAG_GRANT_ENTRIES = 6
};

/* The class section begins with a two-byte compiler prefix, followed by
   seven sixteen-entry effect tables and a six-entry flag table.  A grant is
   a kind/handler/tag triple, so this view describes all 710 bytes without
   pretending they are an anonymous byte stream. */
typedef struct qmajik_class_grant_tables {
    qmajik_actor_grant first_attribute_table[QMAJIK_CLASS_GRANT_TABLE_ENTRIES];
    qmajik_actor_grant second_attribute_table[QMAJIK_CLASS_GRANT_TABLE_ENTRIES];
    qmajik_actor_grant third_attribute_table[QMAJIK_CLASS_GRANT_TABLE_ENTRIES];
    qmajik_actor_grant fourth_attribute_table[QMAJIK_CLASS_GRANT_TABLE_ENTRIES];
    qmajik_actor_grant fifth_attribute_table[QMAJIK_CLASS_GRANT_TABLE_ENTRIES];
    qmajik_actor_grant sixth_attribute_table[QMAJIK_CLASS_GRANT_TABLE_ENTRIES];
    qmajik_actor_grant seventh_attribute_table[QMAJIK_CLASS_GRANT_TABLE_ENTRIES];
    qmajik_actor_grant eighth_flag_table[QMAJIK_CLASS_FLAG_GRANT_ENTRIES];
} qmajik_class_grant_tables;

typedef qmajik_bestiary_name_index qmajik_bestiary_form_name_indices[38];

typedef char far *qmajik_alignment_choice;
typedef uint32_t qmajik_experience_requirement;
typedef int qmajik_related_effect_kind;

/* The sweep list mixes ordinary effect kinds with master-variant kinds.  The
   latter are stored as signed int words because their high master-variant bit is
   set; the short names preserve the low master-table index for readers. */
enum qmajik_related_effect_kind_value {
    REL_MASTER_144 = -32624,
    REL_WANDERING = 26,
    REL_MASTER_140 = -32628,
    REL_MASTER_119 = -32649,
    REL_MASTER_97 = -32671,
    REL_MASTER_98 = -32670,
    REL_MASTER_89 = -32679,
    REL_MASTER_5 = -32763,
    REL_MASTER_156 = -32612,
    REL_DISGUISE = 1085,
    REL_MASTER_40 = -32728
};

typedef struct qmajik_bestiary_filter_result {
    qmajik_effect_record far *node;
    int mark;
} qmajik_bestiary_filter_result;

typedef struct qmajik_bestiary_ai_result {
    qmajik_pool_record far *action;
    int used;
} qmajik_bestiary_ai_result;

enum qmajik_bestiary_scratch_layout {
    QMAJIK_BESTIARY_FILTER_CAPACITY = 20,
    QMAJIK_BESTIARY_RELATIONSHIP_CAPACITY = 60
};

#ifdef QMAJIK_MODERN
#define QMAJIK_BESTIARY_FILTER_STORAGE_CAPACITY \
    (QMAJIK_BESTIARY_FILTER_CAPACITY + 1)
#else
#define QMAJIK_BESTIARY_FILTER_STORAGE_CAPACITY \
    QMAJIK_BESTIARY_FILTER_CAPACITY
#endif

/* Effect filtering and monster AI share the sixty-word scratch region which
   follows the persistent related-kind list.  They never use it concurrently.
   The recovered collector writes its terminating entry one slot beyond this
   original twenty-entry DOS region when all slots fill.  The native layout
   provides that sentinel slot explicitly. */
typedef union qmajik_bestiary_scratch {
    unsigned int
        unused_relationship_capacity[QMAJIK_BESTIARY_RELATIONSHIP_CAPACITY];
    qmajik_bestiary_filter_result
        filter_results[QMAJIK_BESTIARY_FILTER_STORAGE_CAPACITY];
    qmajik_bestiary_ai_result
        ai_results[QMAJIK_BESTIARY_FILTER_STORAGE_CAPACITY];
} qmajik_bestiary_scratch;

typedef struct qmajik_bestiary_work_area {
    qmajik_related_effect_kind related_kinds[11];
    qmajik_bestiary_scratch scratch;
} qmajik_bestiary_work_area;

typedef struct bestiary_data_layout {
    qmajik_bestiary_name_entry name_entries[36];
    qmajik_bestiary_form_name_indices form_name_indices;
    qmajik_actor_template actor_templates[247];
    qmajik_actor_kind species[QMAJIK_CREATURE_KIND_TABLE_ENTRIES];
    qmajik_class_grant_tables class_grant_tables;
    qmajik_alignment_choice related_choices[9];
    qmajik_experience_requirement experience_requirements[22];
    char far *death_phrases[7];
    qmajik_bestiary_work_area work_area;
} bestiary_data_layout;

extern bestiary_data_layout bestiary_data;


extern char bestiary_text_13884_brown[];
extern char related_prefix_text[];
extern char bestiary_text_13890_grey[];
extern char bestiary_text_13895_black[];
extern char bestiary_text_13901_red[];
extern char bestiary_text_13905_fat[];
extern char bestiary_text_13909_fruit[];
extern char bestiary_text_13915_white[];
extern char bestiary_text_13921_ugly[];
extern char bestiary_text_13926_mangy[];
extern char bestiary_text_13932_baby[];
extern char bestiary_text_13937_small[];
extern char bestiary_text_13943_adolesant[];
extern char bestiary_text_13953_mature[];
extern char bestiary_text_13960_old[];
extern char bestiary_text_13964_ancient[];
extern char bestiary_text_13972_green[];
extern char bestiary_text_13978_blue[];
extern char bestiary_text_13983_silver[];
extern char bestiary_text_13990_gold[];
extern char bestiary_text_13995_platinum[];
extern char bestiary_text_14004_were[];
extern char bestiary_text_14009_common[];
extern char bestiary_text_14016_fighter[];
extern char bestiary_text_14024_warrior[];
extern char bestiary_text_14032_slayer[];
extern char bestiary_text_14039_decaying[];
extern char bestiary_text_14048_moldy[];
extern char bestiary_text_14054_rotted[];
extern char bestiary_text_14061_putrid[];
extern char bestiary_text_14068_dracolizard[];
extern char bestiary_text_14073_lizard[];
extern char bestiary_text_14080_dracobat[];
extern char bestiary_text_14085_bat[];
extern char bestiary_text_14089_dragon_lizard[];
extern char bestiary_text_14103_dragon_bat[];
extern char bestiary_text_14114_green_dragon[];
extern char bestiary_text_14127_green_dragon_egg[];
extern char bestiary_text_14144_blue_dragon_egg[];
extern char bestiary_text_14160_blue_dragon[];
extern char bestiary_text_14172_red_dragon_egg[];
extern char bestiary_text_14187_red_dragon[];
extern char bestiary_text_14198_godzilla[];
extern char bestiary_text_14207_black_dragon_egg[];
extern char bestiary_text_14224_black_dragon[];
extern char bestiary_text_14237_white_dragon_egg[];
extern char bestiary_text_14254_white_dragon[];
extern char bestiary_text_14267_silver_dragon_egg[];
extern char bestiary_text_14285_silver_dragon[];
extern char bestiary_text_14299_nazgul_mount[];
extern char bestiary_text_14312_gold_dragon_egg[];
extern char bestiary_text_14328_gold_dragon[];
extern char bestiary_text_14340_platinum_dragon_egg[];
extern char bestiary_text_14360_platinum_dragon[];
extern char bestiary_text_14376_hydra[];
extern char bestiary_text_14382_orc[];
extern char bestiary_text_14386_black_orc[];
extern char bestiary_text_14396_white_hand_orc[];
extern char bestiary_text_14411_giant_orc[];
extern char bestiary_text_14421_orc_chieften[];
extern char bestiary_text_14434_orc_warlord[];
extern char bestiary_text_14446_troll[];
extern char bestiary_text_14452_ogre[];
extern char bestiary_text_14457_wight[];
extern char bestiary_text_14463_homunculas[];
extern char bestiary_text_14474_gargoyle[];
extern char bestiary_text_14483_juggernaut[];
extern char bestiary_text_14494_clay_golem[];
extern char bestiary_text_14505_iron_golem[];
extern char bestiary_text_14516_stone_golem[];
extern char bestiary_text_14528_basilisk[];
extern char bestiary_text_14537_cockatrice[];
extern char bestiary_text_14548_salamander[];
extern char bestiary_text_14559_gorgon[];
extern char bestiary_text_14566_medusa[];
extern char bestiary_text_14573_golblin[];
extern char bestiary_text_14581_black_goblin[];
extern char bestiary_text_14594_crimson_goblin[];
extern char bestiary_text_14609_hobgoblin[];
extern char bestiary_text_14619_goblin_chieften[];
extern char bestiary_text_14635_goblin_mage[];
extern char bestiary_text_14642_mage[];
extern char bestiary_text_14647_goblin_king[];
extern char bestiary_text_14659_fairy[];
extern char bestiary_text_14665_sprite[];
extern char bestiary_text_14672_brownie[];
extern char bestiary_text_14680_dryad[];
extern char bestiary_text_14686_pixie[];
extern char bestiary_text_14692_nymph[];
extern char bestiary_text_14698_hobbit[];
extern char bestiary_text_14705_dwarf[];
extern char bestiary_text_14711_leprachan[];
extern char bestiary_text_14721_elf[];
extern char bestiary_text_14725_wood_elf[];
extern char bestiary_text_14734_dark_elf[];
extern char bestiary_text_14743_high_elf[];
extern char bestiary_text_14752_skeleton[];
extern char bestiary_text_14761_zombie[];
extern char bestiary_text_14768_ghoul[];
extern char bestiary_text_14774_mummy[];
extern char bestiary_text_14780_undead_fighter[];
extern char bestiary_text_14795_undead_priest[];
extern char bestiary_text_14802_priest[];
extern char bestiary_text_14809_automaton[];
extern char bestiary_text_14819_will_o_wisp[];
extern char bestiary_text_14831_nightmare[];
extern char bestiary_text_14841_spirit[];
extern char bestiary_text_14848_groaning_spirit[];
extern char bestiary_text_14864_poltergeist[];
extern char bestiary_text_14876_revenge_spirit[];
extern char bestiary_text_14891_ghost[];
extern char bestiary_text_14897_banshee[];
extern char bestiary_text_14905_lich[];
extern char bestiary_text_14910_knight_lich[];
extern char bestiary_text_14917_lich[];
extern char bestiary_text_14922_prince_lich[];
extern char bestiary_text_14934_king_lich[];
extern char bestiary_text_14944_emperor_lich[];
extern char bestiary_text_14957_ancient_lich[];
extern char bestiary_text_14970_gnome[];
extern char bestiary_text_14976_psychic_leech[];
extern char bestiary_text_14990_demon_dog[];
extern char bestiary_text_14996_dog[];
extern char bestiary_text_15000_demon_child[];
extern char bestiary_text_15012_imp[];
extern char bestiary_text_15016_succubus[];
extern char bestiary_text_15025_azithoth[];
extern char bestiary_text_15034_baalzebub[];
extern char bestiary_text_15044_shub_niggurath[];
extern char bestiary_text_15059_ythoth[];
extern char bestiary_text_15066_balrog[];
extern char bestiary_text_15073_high_daemon[];
extern char bestiary_text_15085_cthulhu[];
extern char bestiary_text_15093_little_devil[];
extern char bestiary_text_15106_grubs[];
extern char bestiary_text_15112_minor_devil[];
extern char bestiary_text_15124_soul_eater[];
extern char bestiary_text_15135_lesser_devil[];
extern char bestiary_text_15148_archdevil[];
extern char bestiary_text_15158_high_devil[];
extern char bestiary_text_15163_devil[];
extern char bestiary_text_15169_tiamat[];
extern char bestiary_text_15176_azimonious[];
extern char related_separator_text[];
extern char bestiary_text_15188_wraith[];
extern char bestiary_text_15195_spectre[];
extern char bestiary_text_15203_black_wraith[];
extern char bestiary_text_15216_white_wraith[];
extern char bestiary_text_15229_slayer_wraith[];
extern char bestiary_text_15236_wraith[];
extern char bestiary_text_15243_high_wraith[];
extern char bestiary_text_15255_exaulted_wraith[];
extern char bestiary_text_15271_death[];
extern char bestiary_text_15277_vampire_bat[];
extern char bestiary_text_15289_vampire_wolf[];
extern char bestiary_text_15297_wolf[];
extern char bestiary_text_15302_fledgling_vampire[];
extern char bestiary_text_15312_vampire[];
extern char bestiary_text_15320_young_vampire[];
extern char bestiary_text_15334_prince_vampire[];
extern char bestiary_text_15341_vampire[];
extern char bestiary_text_15349_count_vladimir[];
extern char bestiary_text_15364_nosferatu[];
extern char bestiary_text_15374_midget_giant[];
extern char bestiary_text_15381_giant[];
extern char bestiary_text_15387_fire_giant[];
extern char bestiary_text_15398_frost_giant[];
extern char bestiary_text_15410_stone_giant[];
extern char bestiary_text_15422_bronze_giant[];
extern char bestiary_text_15435_earth_giant[];
extern char bestiary_text_15447_cloud_giant[];
extern char bestiary_text_15459_storm_giant[];
extern char bestiary_text_15471_cyclops[];
extern char bestiary_text_15479_mold[];
extern char bestiary_text_15484_fungus[];
extern char bestiary_text_15491_slime_mold[];
extern char bestiary_text_15502_mushroom[];
extern char bestiary_text_15511_red_lichen[];
extern char bestiary_text_15522_moss[];
extern char bestiary_text_15527_toadstool[];
extern char bestiary_text_15537_truffle[];
extern char bestiary_text_15545_spores[];
extern char bestiary_text_15552_venus_flytrap[];
extern char bestiary_text_15566_sundew[];
extern char bestiary_text_15573_pitcher_plant[];
extern char bestiary_text_15587_cactus[];
extern char bestiary_text_15594_mesquite_tree[];
extern char bestiary_text_15608_treeant[];
extern char bestiary_text_15616_triffid[];
extern char bestiary_text_15624_rat[];
extern char bestiary_text_15628_possum[];
extern char bestiary_text_15635_raccoon[];
extern char bestiary_text_15643_hyena[];
extern char bestiary_text_15649_giant_bear[];
extern char bestiary_text_15660_water_buffalo[];
extern char bestiary_text_15674_giant_sloth[];
extern char bestiary_text_15686_large_dog[];
extern char bestiary_text_15696_panther[];
extern char bestiary_text_15704_jaguar[];
extern char bestiary_text_15711_leopard[];
extern char bestiary_text_15719_lion[];
extern char bestiary_text_15724_sabertooth_tiger[];
extern char bestiary_text_15741_war_dog[];
extern char bestiary_text_15749_centaur[];
extern char bestiary_text_15757_pegasus[];
extern char bestiary_text_15765_frog[];
extern char bestiary_text_15770_salamander[];
extern char bestiary_text_15781_toad[];
extern char bestiary_text_15786_bullfrog[];
extern char bestiary_text_15795_giant_toad[];
extern char bestiary_text_15806_killer_frog[];
extern char bestiary_text_15818_poison_toad[];
extern char bestiary_text_15830_carnivorous_frog[];
extern char bestiary_text_15847_red_speckled_frog[];
extern char bestiary_text_15865_giant_flying_vampire_fro[];
extern char bestiary_text_15891_giant_ant[];
extern char bestiary_text_15901_housefly[];
extern char bestiary_text_15910_giant_scorpian[];
extern char bestiary_text_15925_giant_beetle[];
extern char bestiary_text_15938_giant_centipede[];
extern char bestiary_text_15954_giant_spider[];
extern char bestiary_text_15967_behemoth_earwig[];
extern char bestiary_text_15983_giant_wasp[];
extern char bestiary_text_15994_dinosaur_tick[];
extern char bestiary_text_16008_silkworm[];
extern char bestiary_text_16017_blue_beetle[];
extern char bestiary_text_16029_ice_beetle[];
extern char bestiary_text_16040_boring_beetle[];
extern char bestiary_text_16054_stag_beetle[];
extern char bestiary_text_16066_iridescent_beetle[];
extern char bestiary_text_16084_mantis[];
extern char bestiary_text_16091_shelob[];
extern char bestiary_text_16098_mothra[];
extern char related_fallback_text[];
extern char bestiary_text_16117_ranger[];
extern char bestiary_text_16124_knight[];
extern char bestiary_text_16131_assassin[];
extern char bestiary_text_16140_monk[];
extern char bestiary_text_16145_illusionist[];
extern char bestiary_text_16157_necromancer[];
extern char bestiary_text_16169_alchemist[];
extern char bestiary_text_16179_rogue[];
extern char bestiary_text_16185_thief[];
extern char bestiary_text_16191_ninja[];
extern char bestiary_text_16197_druid[];
extern char bestiary_text_16203_paladin[];
extern char bestiary_text_16211_city_guard[];
extern char bestiary_text_16222_shopkeeper[];
extern char bestiary_text_16233_master_fighter[];
extern char bestiary_text_16248_master_thief[];
extern char bestiary_text_16261_bishop[];
extern char bestiary_text_16268_samurai[];
extern char bestiary_text_16276_priestess[];
extern char bestiary_text_16286_cardinal[];
extern char bestiary_text_16295_old_crone[];
extern char bestiary_text_16305_witch[];
extern char bestiary_text_16311_jelly[];
extern char bestiary_text_16317_ooze_cube[];
extern char bestiary_text_16327_red_jelly[];
extern char bestiary_text_16337_black_ooze[];
extern char bestiary_text_16348_blob[];
extern char bestiary_text_16353_giant_amoeba[];
extern char bestiary_text_16366_orange_slime[];
extern char bestiary_text_16379_ochre_jelly[];
extern char bestiary_text_16391_air_elemental[];
extern char bestiary_text_16405_water_elemental[];
extern char bestiary_text_16421_earth_elemental[];
extern char bestiary_text_16437_fire_elemental[];
extern char bestiary_text_16452_cherub[];
extern char bestiary_text_16459_angel[];
extern char bestiary_text_16465_seraphim[];
extern char bestiary_text_16474_holy_avenger[];
extern char bestiary_text_16487_alligator_snapper[];
extern char bestiary_text_16505_alligator[];
extern char bestiary_text_16515_crocodile[];
extern char bestiary_text_16525_giant_pirhana[];
extern char bestiary_text_16539_giant_octopus[];
extern char bestiary_text_16553_merman[];
extern char bestiary_text_16560_creature[];
extern char bestiary_text_16569_nellie[];
extern char bestiary_text_16576_kraken[];
extern char bestiary_text_16583_human[];
extern char bestiary_text_16589_animal[];
extern char bestiary_text_16596_undead[];
extern char bestiary_text_16603_demon[];
extern char bestiary_text_16609_insect[];
extern char bestiary_text_16616_dragon[];
extern char bestiary_text_16623_giant[];
extern char bestiary_text_16629_orc[];
extern char bestiary_text_16633_goblin[];
extern char bestiary_text_16640_frog[];
extern char bestiary_text_16645_fairy[];
extern char bestiary_text_16651_carnivorous_plant[];
extern char bestiary_text_16669_troll[];
extern char bestiary_text_16675_jelly[];
extern char bestiary_text_16681_elemental[];
extern char bestiary_text_16691_angel[];
extern char bestiary_text_16697_fish[];
extern char bestiary_text_16702_lawful_good[];
extern char bestiary_text_16714_neutral_good[];
extern char bestiary_text_16727_chaotic_good[];
extern char bestiary_text_16740_lawful_neutral[];
extern char bestiary_text_16755_neutral_neutral[];
extern char bestiary_text_16771_chaotic_neutral[];
extern char bestiary_text_16787_lawful_evil[];
extern char bestiary_text_16799_neutral_evil[];
extern char bestiary_text_16812_chaotic_evil[];
extern char related_alert_text[];
extern char secondary_actor_text[];
extern char corpse_suffix[];
extern char findspot_failure_message[];
extern char advancement_heading[];
extern char advancement_mana_message[];
extern char advancement_strength_message[];
extern char advancement_intelligence_message[];
extern char advancement_wisdom_message[];
extern char advancement_agility_message[];
extern char advancement_hit_point_message[];
extern char advancement_constitution_message[];
extern char death_phrase_extreme_agony[];
extern char death_phrase_falls_dead[];
extern char death_phrase_convulsions[];
extern char death_phrase_ichor[];
extern char death_phrase_croaks[];
extern char death_phrase_expires[];
extern char death_phrase_ex_monster[];
extern char dead_player_message[];
extern char escape_key_message[];
extern char pet_death_message[];
extern char death_prefix[];
extern char missing_record_message[];
extern char missing_owner_record[];
extern char first_missing_action_message[];
extern char second_missing_action_message[];
extern char third_missing_action_message[];
extern char missing_spawn_terrain_message[];

#endif
