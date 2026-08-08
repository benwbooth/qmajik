#ifndef QMAJIK_ITEM_NAME_DATA_H
#define QMAJIK_ITEM_NAME_DATA_H

/* A material vulnerability and the weapon material that triggers it. */
typedef struct qmajik_material_reaction_requirement {
    int vulnerable_effect_kind;
    int weapon_material;
} qmajik_material_reaction_requirement;

typedef union qmajik_short_sword_text_parts {
    char full_text[12];
    struct {
        char leading_text[6];
        char sword[6];
    } parts;
} qmajik_short_sword_text_parts;

typedef union qmajik_long_knife_text_parts {
    char full_text[11];
    struct {
        char leading_text[5];
        char knife[6];
    } parts;
} qmajik_long_knife_text_parts;

typedef union qmajik_hand_axe_text_parts {
    char full_text[9];
    struct {
        char leading_text[5];
        char axe[4];
    } parts;
} qmajik_hand_axe_text_parts;

typedef union qmajik_war_hammer_text_parts {
    char full_text[11];
    struct {
        char leading_text[4];
        char hammer[7];
    } parts;
} qmajik_war_hammer_text_parts;

typedef union qmajik_pair_of_moccocins_text_parts {
    char full_text[18];
    struct {
        char leading_text[16];
        char plural_suffix[2];
    } parts;
} qmajik_pair_of_moccocins_text_parts;

typedef union qmajik_pair_of_boots_text_parts {
    char full_text[14];
    struct {
        char leading_text[8];
        char boots[6];
    } parts;
} qmajik_pair_of_boots_text_parts;

typedef union qmajik_small_shield_text_parts {
    char full_text[13];
    struct {
        char leading_text[6];
        char shield[7];
    } parts;
} qmajik_small_shield_text_parts;

typedef union qmajik_leather_girdle_text_parts {
    char full_text[15];
    struct {
        char leading_text[8];
        char girdle[7];
    } parts;
} qmajik_leather_girdle_text_parts;

typedef union qmajik_jeweled_ring_text_parts {
    char full_text[13];
    struct {
        char leading_text[8];
        char ring[5];
    } parts;
} qmajik_jeweled_ring_text_parts;

typedef union qmajik_pearl_necklace_text_parts {
    char full_text[15];
    struct {
        char leading_text[6];
        char necklace[9];
    } parts;
} qmajik_pearl_necklace_text_parts;

typedef union qmajik_pearl_amulet_text_parts {
    char full_text[13];
    struct {
        char leading_text[6];
        char amulet[7];
    } parts;
} qmajik_pearl_amulet_text_parts;

typedef union qmajik_pearl_brooch_text_parts {
    char full_text[13];
    struct {
        char leading_text[6];
        char brooch[7];
    } parts;
} qmajik_pearl_brooch_text_parts;

typedef union qmajik_eagle_feather_text_parts {
    char full_text[14];
    struct {
        char leading_text[6];
        char feather[8];
    } parts;
} qmajik_eagle_feather_text_parts;

typedef union qmajik_garnet_earring_text_parts {
    char full_text[15];
    struct {
        char leading_text[7];
        char earring[8];
    } parts;
} qmajik_garnet_earring_text_parts;

typedef union qmajik_paneled_door_text_parts {
    char full_text[13];
    struct {
        char leading_text[8];
        char door[5];
    } parts;
} qmajik_paneled_door_text_parts;

typedef union qmajik_manhole_cover_text_parts {
    char full_text[14];
    struct {
        char leading_text[8];
        char cover[6];
    } parts;
} qmajik_manhole_cover_text_parts;

typedef union qmajik_spellbook_text_parts {
    char full_text[10];
    struct {
        char leading_text[5];
        char book[5];
    } parts;
} qmajik_spellbook_text_parts;

typedef union qmajik_gnomish_rune_text_parts {
    char full_text[13];
    struct {
        char leading_text[8];
        char rune[5];
    } parts;
} qmajik_gnomish_rune_text_parts;

typedef union qmajik_red_potion_text_parts {
    char full_text[11];
    struct {
        char leading_text[4];
        char potion[7];
    } parts;
} qmajik_red_potion_text_parts;

typedef union qmajik_tripe_ration_text_parts {
    char full_text[13];
    struct {
        char leading_text[6];
        char ration[7];
    } parts;
} qmajik_tripe_ration_text_parts;

typedef union qmajik_touch_stone_text_parts {
    char full_text[12];
    struct {
        char leading_text[6];
        char stone[6];
    } parts;
} qmajik_touch_stone_text_parts;

typedef union qmajik_garnet_gem_text_parts {
    char full_text[11];
    struct {
        char leading_text[7];
        char gem[4];
    } parts;
} qmajik_garnet_gem_text_parts;

typedef union qmajik_small_chest_text_parts {
    char full_text[12];
    struct {
        char leading_text[6];
        char chest[6];
    } parts;
} qmajik_small_chest_text_parts;

typedef union qmajik_sparkling_fountain_text_parts {
    char full_text[19];
    struct {
        char leading_text[10];
        char fountain[9];
    } parts;
} qmajik_sparkling_fountain_text_parts;

typedef union qmajik_imposing_throne_text_parts {
    char full_text[16];
    struct {
        char leading_text[9];
        char throne[7];
    } parts;
} qmajik_imposing_throne_text_parts;

typedef union qmajik_ickey_fungus_text_parts {
    char full_text[13];
    struct {
        char leading_text[6];
        char fungus[7];
    } parts;
} qmajik_ickey_fungus_text_parts;

typedef union qmajik_black_orb_text_parts {
    char full_text[10];
    struct {
        char leading_text[6];
        char orb[4];
    } parts;
} qmajik_black_orb_text_parts;

typedef union qmajik_pile_of_rubble_text_parts {
    char full_text[15];
    struct {
        char leading_text[8];
        char rubble[7];
    } parts;
} qmajik_pile_of_rubble_text_parts;

typedef union qmajik_sit_on_the_throne_y_n_text_parts {
    char full_text[25];
    struct {
        char leading_text[23];
        char close_parenthesis[2];
    } parts;
} qmajik_sit_on_the_throne_y_n_text_parts;

typedef union qmajik_silver_text_parts {
    char full_text[8];
    struct {
        char leading_text[1];
        char silver[7];
    } parts;
} qmajik_silver_text_parts;

typedef union qmajik_iron_text_parts {
    char full_text[6];
    struct {
        char leading_text[1];
        char iron[5];
    } parts;
} qmajik_iron_text_parts;

typedef struct item_name_data_layout {
    qmajik_material_reaction_requirement material_reactions[3];
    char display_name[160];
    qmajik_short_sword_text_parts short_sword_text;
    char small_sword_text[12];
    char broad_sword_text[12];
    char sabre_text[6];
    char long_sword_text[11];
    char great_sword_text[12];
    char executioners_sword_text[20];
    char katana_text[7];
    char dagger_text[7];
    char stiletto_text[9];
    qmajik_long_knife_text_parts long_knife_text;
    char hunting_knife_text[14];
    char combat_knife_text[13];
    char bowie_knife_text[12];
    char sharp_knife_text[12];
    qmajik_hand_axe_text_parts hand_axe_text;
    char battle_axe_text[11];
    char great_axe_text[10];
    char executioners_axe_text[18];
    char axe_of_chopping_text[16];
    char halberd_text[8];
    char poleaxe_text[8];
    char glaive_text[7];
    char polearm_text[8];
    qmajik_war_hammer_text_parts war_hammer_text;
    char spiked_hammer_text[14];
    char thors_hammer_text[14];
    char hammer_of_pounding_text[19];
    char mace_text[5];
    char flail_text[6];
    char morning_star_text[13];
    char maul_text[5];
    char mace_of_crushing_text[17];
    char staff_text[6];
    char dart_text[5];
    char arrow_text[6];
    char throwing_knife_text[15];
    char shuriken_text[9];
    char throwing_axe_text[13];
    qmajik_pair_of_moccocins_text_parts pair_of_moccocins_text;
    char pair_of_slippers_text[17];
    qmajik_pair_of_boots_text_parts pair_of_boots_text;
    char pair_of_hobnail_boots_text[22];
    char pair_of_combat_boots_text[21];
    char pair_of_boots_of_jumping_text[25];
    char pair_of_boots_of_kicking_text[25];
    char pair_of_gloves_text[15];
    char pair_of_guantlets_text[18];
    char pair_of_chain_mesh_gloves_text[26];
    char pair_of_gloves_of_slaying_text[26];
    char pair_of_gloves_of_throwing_text[27];
    char pair_of_gloves_of_climbing_text[27];
    char cap_text[4];
    char helmet_text[7];
    char helm_text[5];
    char tiara_text[6];
    char crown_text[6];
    char helm_of_true_seeing_text[20];
    char tiara_of_the_gods_text[18];
    qmajik_small_shield_text_parts small_shield_text;
    char round_shield_text[13];
    char large_shield_text[13];
    char battle_shield_text[14];
    char shield_of_bashing_text[18];
    char shield_of_blocking_text[19];
    char soft_leather_text[13];
    char breastplate_text[12];
    char hard_leather_text[13];
    char partial_plate_text[14];
    char plate_mail_text[11];
    char reinforced_leather_text[19];
    char ribbed_plate_text[13];
    char cape_text[5];
    char cloak_text[6];
    char mail_shirt_text[11];
    char chain_mail_text[11];
    qmajik_leather_girdle_text_parts leather_girdle_text;
    char reinforced_girdle_text[18];
    char girdle_of_giant_strength_text[25];
    char pair_of_spectacles_text[19];
    char pair_of_eyeglasses_text[19];
    qmajik_jeweled_ring_text_parts jeweled_ring_text;
    char engraved_ring_text[14];
    char antique_ring_text[13];
    char wedding_ring_text[13];
    char bracelet_text[9];
    char charm_bracelet_text[15];
    char fancy_bracelet_text[15];
    char wristlet_text[9];
    qmajik_pearl_necklace_text_parts pearl_necklace_text;
    char ivory_necklace_text[15];
    char jeweled_necklace_text[17];
    char small_necklace_text[15];
    char gold_necklace_text[14];
    char garlic_necklace_text[16];
    qmajik_pearl_amulet_text_parts pearl_amulet_text;
    char one_gem_amulet_text[15];
    char two_gem_amulet_text[15];
    qmajik_pearl_brooch_text_parts pearl_brooch_text;
    char one_gem_brooch_text[15];
    char two_gem_brooch_text[15];
    char three_gem_brooch_text[17];
    qmajik_eagle_feather_text_parts eagle_feather_text;
    char hawk_feather_text[13];
    char chicken_feather_text[16];
    char crow_feather_text[13];
    char harpy_feather_text[14];
    char horse_feather_text[14];
    char dragon_feather_text[15];
    qmajik_garnet_earring_text_parts garnet_earring_text;
    char turquoise_earring_text[18];
    char ruby_earring_text[13];
    char scroll_text[7];
    char vellum_text[7];
    char parchment_text[10];
    char page_text[5];
    qmajik_paneled_door_text_parts paneled_door_text;
    char grated_door_text[12];
    char solid_core_door_text[16];
    char swinging_door_text[14];
    char upstairs_text[9];
    char winding_staircase_up_text[21];
    char tunnel_up_text[10];
    qmajik_manhole_cover_text_parts manhole_cover_text;
    char downstairs_text[11];
    char winding_staircase_down_text[23];
    char tunnel_down_text[12];
    qmajik_spellbook_text_parts spellbook_text;
    char tome_text[5];
    char hardback_book_text[14];
    char paperback_book_text[15];
    char notebook_text[9];
    qmajik_gnomish_rune_text_parts gnomish_rune_text;
    char dwarven_rune_text[13];
    char druidic_rune_text[13];
    char tablet_text[7];
    char clay_tablet_text[12];
    char wood_tablet_text[12];
    char steel_tablet_text[13];
    char cuneiform_tablet_text[17];
    qmajik_red_potion_text_parts red_potion_text;
    char ruby_potion_text[12];
    char black_potion_text[13];
    char orange_potion_text[14];
    char purple_potion_text[14];
    char aqua_potion_text[12];
    char spotted_potion_text[15];
    char shining_potion_text[15];
    char green_potion_text[13];
    char vial_text[5];
    char bottle_text[7];
    char jug_text[4];
    char pitcher_text[8];
    char canteen_text[8];
    char wineskin_text[9];
    char wafer_text[6];
    char cookie_text[7];
    char candy_text[6];
    qmajik_tripe_ration_text_parts tripe_ration_text;
    char fruit_text[6];
    char dried_fruit_text[12];
    char clutch_of_eggs_text[15];
    char mushroom_text[9];
    char cheese_text[7];
    char jerky_text[6];
    char waybread_text[9];
    char pill_text[5];
    char capsule_text[8];
    char lozenge_text[8];
    char herb_text[5];
    char seed_text[5];
    char corpse_text[7];
    char bloody_stump_text[13];
    char rotted_corpse_text[14];
    char eyeball_text[8];
    char ripped_up_arm_text[14];
    char monster_leg_text[12];
    char torn_up_monster_part_text[21];
    char burnt_monster_tail_text[19];
    char drape_text[6];
    char curtain_of_chains_text[18];
    char rug_text[4];
    char curtain_text[8];
    char carpet_text[7];
    char drop_rug_text[9];
    char lamp_text[5];
    char torch_text[6];
    char lantern_text[8];
    char shining_rock_text[13];
    qmajik_touch_stone_text_parts touch_stone_text;
    char round_stone_text[12];
    char rhinestone_text[11];
    char rubbingstone_text[13];
    char worrystone_text[11];
    char granite_stone_text[14];
    char stone_statue_text[13];
    char stone_dish_text[11];
    char charm_stone_text[12];
    qmajik_garnet_gem_text_parts garnet_gem_text;
    char crystal_gem_text[12];
    char polished_gem_text[13];
    char faceted_gem_text[12];
    char diamond_gem_text[12];
    char ruby_gem_text[9];
    char opal_gem_text[9];
    char sapphire_gem_text[13];
    char moonstone_gem_text[14];
    char bloodstone_gem_text[15];
    char gods_jewel_text[12];
    char copper_coin_text[12];
    char silver_coin_text[12];
    char gold_coin_text[10];
    char platinum_coin_text[14];
    char electrum_coin_text[14];
    char mithral_coin_text[13];
    char gold_nugget_text[12];
    char silver_ingot_text[13];
    char silver_bar_text[11];
    char gold_bar_text[9];
    qmajik_small_chest_text_parts small_chest_text;
    char large_chest_text[12];
    char gold_chest_text[11];
    char steel_chest_text[12];
    char lockbox_text[8];
    char trap_text[5];
    char broken_stick_text[13];
    char filthy_rag_text[11];
    char empty_bag_text[10];
    char beer_can_text[9];
    char pile_of_coffee_grounds_text[23];
    char cigarette_butt_text[15];
    char dusty_bone_text[11];
    char broken_crockery_text[16];
    char pile_of_garbage_text[16];
    char yellow_snowball_text[16];
    char rod_text[4];
    char wand_text[5];
    qmajik_sparkling_fountain_text_parts sparkling_fountain_text;
    char multiple_fountain_text[18];
    char shining_fountain_text[17];
    char enchanted_fountain_text[19];
    char glowing_fountain_text[17];
    qmajik_imposing_throne_text_parts imposing_throne_text;
    char jeweled_throne_text[15];
    char high_throne_text[12];
    qmajik_ickey_fungus_text_parts ickey_fungus_text;
    char blue_fungus_text[12];
    char grey_fungus_text[12];
    char spotted_fungus_text[15];
    char yellow_fungus_text[14];
    char cactus_text[7];
    char palmtree_fragment_text[18];
    char branch_of_leaves_text[17];
    char peyote_button_text[14];
    char sprig_of_poison_ivy_text[20];
    char jimsonweed_text[11];
    char crystal_ball_text[13];
    qmajik_black_orb_text_parts black_orb_text;
    char grey_orb_text[9];
    char blue_orb_text[9];
    char swirling_orb_text[13];
    char vaporous_orb_text[13];
    char obsidian_orb_text[13];
    char key_text[4];
    char screwdriver_text[12];
    char wrench_text[7];
    char shovel_text[7];
    char lockpick_text[9];
    char clock_text[6];
    char stave_text[6];
    char missle_text[7];
    char armor_text[6];
    char overcoat_text[9];
    char pair_of_glasses_text[16];
    char food_text[5];
    char lite_text[5];
    char tool_text[5];
    char plant_text[6];
    char floor_text[6];
    char room_floor_text[11];
    char wall_text[5];
    char boundry_wall_text[13];
    char low_wall_text[9];
    qmajik_pile_of_rubble_text_parts pile_of_rubble_text;
    char pile_of_bricks_text[15];
    char debris_text[7];
    char some_coins_text[11];
    char you_stumble_over_something_text[27];
    char you_see_a_pile_of_stuff_text[24];
    char you_hover_over_a_text[17];
    char you_stand_on_a_text[15];
    qmajik_sit_on_the_throne_y_n_text_parts sit_on_the_throne_y_n_text;
    char burning_text[9];
    char space_text[2];
    char bunch_of_text[11];
    char group_of_text[11];
    char pile_of_text[10];
    char broken_text[8];
    qmajik_silver_text_parts silver_text;
    qmajik_iron_text_parts iron_text;
    char wooden_text[8];
    char tin_text[5];
    char steel_text[7];
    char positive_bonus_text[3];
    char level_marker_text[3];
    char decimal_format_text[3];
    char comma_text[2];
    char open_parenthesis_text[3];
    char unpaid_text[9];
    char you_have_collected_all_the_gems_text[33];
    char you_are_a_winner_text[20];
    char please_retire_this_character_text[29];
    char the_s_flinches_away_from_the_text[31];
    char wood_text[5];
    char trailing_terminator;
} item_name_data_layout;

extern item_name_data_layout item_name_data;

#endif
