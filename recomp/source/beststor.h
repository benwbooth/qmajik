/*
 * Private storage definitions for actorsys.c: bestiary definitions,
 * descriptor tables, and relocated far pointers.
 *
 * This file is included exactly once, at the original declaration position
 * in its owning translation unit.  The named records in bestdata.h preserve
 * the original Turbo C data order and relocations.
 */
#include "bestdata.h"

bestiary_data_layout bestiary_data = {
    {
        { (char far *)0, 0 },
        { (char far *)bestiary_text_13884_brown, 1 },
        { (char far *)bestiary_text_13890_grey, 1 },
        { (char far *)bestiary_text_13895_black, 1 },
        { (char far *)bestiary_text_13901_red, 1 },
        { (char far *)bestiary_text_13905_fat, 1 },
        { (char far *)bestiary_text_13909_fruit, 1 },
        { (char far *)bestiary_text_13884_brown, 1 },
        { (char far *)bestiary_text_13890_grey, 1 },
        { (char far *)bestiary_text_13895_black, 1 },
        { (char far *)bestiary_text_13915_white, 1 },
        { (char far *)bestiary_text_13921_ugly, 1 },
        { (char far *)bestiary_text_13926_mangy, 1 },
        { (char far *)bestiary_text_13932_baby, 5 },
        { (char far *)bestiary_text_13937_small, 10 },
        { (char far *)bestiary_text_13943_adolesant, 15 },
        { (char far *)bestiary_text_13953_mature, 20 },
        { (char far *)bestiary_text_13960_old, 25 },
        { (char far *)bestiary_text_13964_ancient, 28 },
        { (char far *)bestiary_text_13901_red, 1 },
        { (char far *)bestiary_text_13972_green, 1 },
        { (char far *)bestiary_text_13978_blue, 1 },
        { (char far *)bestiary_text_13895_black, 2 },
        { (char far *)bestiary_text_13915_white, 4 },
        { (char far *)bestiary_text_13983_silver, 6 },
        { (char far *)bestiary_text_13990_gold, 8 },
        { (char far *)bestiary_text_13995_platinum, 10 },
        { (char far *)bestiary_text_14004_were, 1 },
        { (char far *)bestiary_text_14009_common, 3 },
        { (char far *)bestiary_text_14016_fighter, 10 },
        { (char far *)bestiary_text_14024_warrior, 20 },
        { (char far *)bestiary_text_14032_slayer, 30 },
        { (char far *)bestiary_text_14039_decaying, 5 },
        { (char far *)bestiary_text_14048_moldy, 10 },
        { (char far *)bestiary_text_14054_rotted, 20 },
        { (char far *)bestiary_text_14061_putrid, 30 },
    },
    {
        13, 0, 14, 0, 15, 0, 16, 0, 17, 0, 18, 0, 0, 0, 19, 0,
        20, 0, 21, 0, 22, 0, 23, 0, 24, 0, 25, 0, 26, 0, 0, 0,
        1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 6, 0, 0, 0, 7, 0,
        8, 0, 9, 0, 10, 0, 0, 0, 28, 0, 29, 0, 30, 0, 31, 0,
        0, 0, 32, 0, 33, 0, 34, 0, 35, 0, 0, 0,
    },
    /* Creature templates. */
    {
#include "btemp.h"
    },
    /* Category anchors and kind groups. */
    { (char far *)bestiary_text_16583_human, 0 },
    {
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 10056), 26, (char far *)bestiary_text_15479_mold, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 6856), 9, (char far *)bestiary_text_16589_animal, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 7656), 20, (char far *)bestiary_text_16596_undead, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 3406), 7, (char far *)bestiary_text_14917_lich, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 4156), 6, (char far *)bestiary_text_15341_vampire, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 5956), 8, (char far *)bestiary_text_15236_wraith, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 5556), 8, (char far *)bestiary_text_16603_demon, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 4456), 13, (char far *)bestiary_text_15163_devil, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 5106), 9, (char far *)bestiary_text_14891_ghost, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 3756), 8, (char far *)bestiary_text_16609_insect, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 9156), 18, (char far *)bestiary_text_16616_dragon, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 256), 23, (char far *)bestiary_text_16623_giant, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 6356), 10, (char far *)bestiary_text_16629_orc, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 1406), 6, (char far *)bestiary_text_16633_goblin, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 2406), 7, (char far *)bestiary_text_16640_frog, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 8656), 10, (char far *)bestiary_text_16645_fairy, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 2756), 13, (char far *)bestiary_text_16651_carnivorous_plant, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 7306), 7, (char far *)bestiary_text_16669_troll, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 1706), 14, (char far *)bestiary_text_16675_jelly, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 11356), 8, (char far *)bestiary_text_16681_elemental, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 11756), 4, (char far *)bestiary_text_16691_angel, 0 },
        { (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 11956), 4, (char far *)bestiary_text_16697_fish, 0 },
    },
    (qmajik_actor_template far *)((unsigned char far *)&bestiary_data + 12156),
    /* Class grant tables and relationship data. */
    {
        9, 0, 71, 128, 0, 0, 243, 3, 41, 128, 0, 0, 243, 3, 120, 128,
        0, 0, 243, 3, 33, 128, 0, 0, 243, 3, 38, 128, 0, 0, 243, 3,
        55, 128, 0, 0, 243, 3, 28, 128, 0, 0, 243, 3, 80, 128, 0, 0,
        243, 3, 29, 128, 0, 0, 243, 3, 73, 128, 0, 0, 243, 3, 124, 128,
        0, 0, 243, 3, 134, 128, 0, 0, 243, 3, 8, 128, 0, 0, 243, 3,
        10, 128, 0, 0, 243, 3, 79, 128, 0, 0, 243, 3, 48, 128, 0, 0,
        243, 3, 90, 128, 0, 0, 243, 3, 91, 128, 0, 0, 243, 3, 92, 128,
        0, 0, 243, 3, 93, 128, 0, 0, 243, 3, 161, 128, 0, 0, 243, 3,
        148, 128, 0, 0, 243, 3, 149, 128, 0, 0, 243, 3, 126, 128, 0, 0,
        243, 3, 0, 0, 0, 0, 243, 3, 89, 128, 0, 0, 243, 3, 94, 128,
        0, 0, 243, 3, 95, 128, 0, 0, 243, 3, 39, 128, 0, 0, 243, 3,
        11, 128, 0, 0, 243, 3, 97, 128, 0, 0, 243, 3, 98, 128, 0, 0,
        243, 3, 138, 128, 0, 0, 243, 3, 40, 128, 0, 0, 243, 3, 42, 128,
        0, 0, 243, 3, 92, 0, 0, 0, 0, 0, 91, 0, 0, 0, 0, 0,
        119, 128, 0, 0, 243, 3, 64, 128, 0, 0, 243, 3, 61, 4, 0, 0,
        243, 3, 140, 128, 0, 0, 243, 3, 145, 128, 0, 0, 243, 3, 87, 128,
        0, 0, 243, 3, 152, 128, 0, 0, 243, 3, 173, 128, 0, 0, 243, 3,
        156, 128, 0, 0, 243, 3, 139, 128, 0, 0, 243, 3, 142, 128, 0, 0,
        243, 3, 13, 128, 0, 0, 243, 3, 81, 128, 0, 0, 243, 3, 174, 128,
        0, 0, 243, 3, 121, 128, 0, 0, 243, 3, 122, 128, 0, 0, 243, 3,
        123, 128, 0, 0, 243, 3, 125, 128, 0, 0, 243, 3, 131, 128, 0, 0,
        243, 3, 77, 128, 0, 0, 243, 3, 7, 128, 0, 0, 243, 3, 6, 128,
        0, 0, 243, 3, 96, 128, 0, 0, 243, 3, 133, 0, 0, 0, 0, 0,
        26, 0, 165, 0, 20, 4, 18, 128, 0, 0, 243, 3, 167, 128, 0, 0,
        243, 3, 42, 0, 0, 0, 0, 0, 175, 128, 0, 0, 243, 3, 169, 128,
        0, 0, 0, 0, 79, 0, 0, 0, 0, 0, 168, 128, 0, 0, 243, 3,
        9, 0, 0, 0, 0, 0, 65, 0, 0, 0, 0, 0, 80, 0, 0, 0,
        0, 0, 50, 0, 0, 0, 0, 0, 68, 0, 0, 0, 0, 0, 81, 0,
        0, 0, 0, 0, 29, 0, 0, 0, 0, 0, 125, 0, 0, 0, 1, 0,
        69, 0, 0, 0, 0, 0, 13, 0, 0, 0, 0, 0, 164, 0, 0, 0,
        1, 0, 93, 0, 0, 0, 0, 0, 5, 128, 0, 0, 243, 3, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 94, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 101, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 126, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 108, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 147, 128, 10, 0, 23, 4, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        44, 4, 0, 0, 5, 4, 45, 4, 0, 0, 5, 4, 46, 4, 0, 0,
        5, 4, 47, 4, 0, 0, 5, 4, 48, 4, 0, 0, 5, 4, 49, 4,
        0, 0, 5, 4, 156, 0, 0, 0, 0, 0, 51, 4, 0, 0, 0, 0,
        159, 0, 0, 0, 0, 0, 160, 0, 0, 0, 0, 0, 135, 0, 0, 0,
        0, 0, 89, 4, 66, 0, 254, 3, 46, 128, 0, 0, 243, 3, 144, 128,
        0, 0, 243, 3, 58, 4, 0, 0, 5, 4, 59, 4, 0, 0, 5, 4,
        60, 4, 0, 0, 5, 4,
    },
    {
        (void far *)bestiary_text_16702_lawful_good,
        (void far *)bestiary_text_16714_neutral_good,
        (void far *)bestiary_text_16727_chaotic_good,
        (void far *)bestiary_text_16740_lawful_neutral,
        (void far *)bestiary_text_16755_neutral_neutral,
        (void far *)bestiary_text_16771_chaotic_neutral,
        (void far *)bestiary_text_16787_lawful_evil,
        (void far *)bestiary_text_16799_neutral_evil,
        (void far *)bestiary_text_16812_chaotic_evil,
    },
    { 1UL, 20UL, 35UL, 45UL, 45UL, 45UL, 50UL, 35UL, 35UL, 35UL, 10UL, 20UL, 25UL, 45UL, 25UL, 45UL, 10UL, 10UL, 10UL, 10UL, 50UL, 50UL },
    {
        (char far *)death_phrase_extreme_agony,
        (char far *)death_phrase_falls_dead,
        (char far *)death_phrase_convulsions,
        (char far *)death_phrase_ichor,
        (char far *)death_phrase_croaks,
        (char far *)death_phrase_expires,
        (char far *)death_phrase_ex_monster,
    },
    { -32624, 26, -32628, -32649, -32671, -32670, -32679, -32763, -32612, 1085, -32728 },
    {
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
    },
};

/* Literal-backed bestiary text, in original link order. */
char bestiary_text_13884_brown[sizeof("brown") - 1] = "brown";
char related_prefix_text[] = "";
char bestiary_text_13890_grey[] = "grey";
char bestiary_text_13895_black[] = "black";
char bestiary_text_13901_red[] = "red";
char bestiary_text_13905_fat[] = "fat";
char bestiary_text_13909_fruit[] = "fruit";
char bestiary_text_13915_white[] = "white";
char bestiary_text_13921_ugly[] = "ugly";
char bestiary_text_13926_mangy[] = "mangy";
char bestiary_text_13932_baby[] = "baby";
char bestiary_text_13937_small[] = "small";
char bestiary_text_13943_adolesant[] = "adolesant";
char bestiary_text_13953_mature[] = "mature";
char bestiary_text_13960_old[] = "old";
char bestiary_text_13964_ancient[] = "ancient";
char bestiary_text_13972_green[] = "green";
char bestiary_text_13978_blue[] = "blue";
char bestiary_text_13983_silver[] = "silver";
char bestiary_text_13990_gold[] = "gold";
char bestiary_text_13995_platinum[] = "platinum";
char bestiary_text_14004_were[] = "were";
char bestiary_text_14009_common[] = "common";
char bestiary_text_14016_fighter[] = "fighter";
char bestiary_text_14024_warrior[] = "warrior";
char bestiary_text_14032_slayer[] = "slayer";
char bestiary_text_14039_decaying[] = "decaying";
char bestiary_text_14048_moldy[] = "moldy";
char bestiary_text_14054_rotted[] = "rotted";
char bestiary_text_14061_putrid[] = "putrid";
char bestiary_text_14068_dracolizard[sizeof("draco") - 1] = "draco";
char bestiary_text_14073_lizard[] = "lizard";
char bestiary_text_14080_dracobat[sizeof("draco") - 1] = "draco";
char bestiary_text_14085_bat[] = "bat";
char bestiary_text_14089_dragon_lizard[] = "dragon lizard";
char bestiary_text_14103_dragon_bat[] = "dragon bat";
char bestiary_text_14114_green_dragon[] = "green dragon";
char bestiary_text_14127_green_dragon_egg[] = "green dragon egg";
char bestiary_text_14144_blue_dragon_egg[] = "blue dragon egg";
char bestiary_text_14160_blue_dragon[] = "blue dragon";
char bestiary_text_14172_red_dragon_egg[] = "red dragon egg";
char bestiary_text_14187_red_dragon[] = "red dragon";
char bestiary_text_14198_godzilla[] = "Godzilla";
char bestiary_text_14207_black_dragon_egg[] = "black dragon egg";
char bestiary_text_14224_black_dragon[] = "black dragon";
char bestiary_text_14237_white_dragon_egg[] = "white dragon egg";
char bestiary_text_14254_white_dragon[] = "white dragon";
char bestiary_text_14267_silver_dragon_egg[] = "silver dragon egg";
char bestiary_text_14285_silver_dragon[] = "silver dragon";
char bestiary_text_14299_nazgul_mount[] = "Nazgul mount";
char bestiary_text_14312_gold_dragon_egg[] = "gold dragon egg";
char bestiary_text_14328_gold_dragon[] = "gold dragon";
char bestiary_text_14340_platinum_dragon_egg[] = "platinum dragon egg";
char bestiary_text_14360_platinum_dragon[] = "platinum dragon";
char bestiary_text_14376_hydra[] = "Hydra";
char bestiary_text_14382_orc[] = "orc";
char bestiary_text_14386_black_orc[] = "black orc";
char bestiary_text_14396_white_hand_orc[] = "white hand orc";
char bestiary_text_14411_giant_orc[] = "giant orc";
char bestiary_text_14421_orc_chieften[] = "orc chieften";
char bestiary_text_14434_orc_warlord[] = "orc warlord";
char bestiary_text_14446_troll[] = "troll";
char bestiary_text_14452_ogre[] = "ogre";
char bestiary_text_14457_wight[] = "wight";
char bestiary_text_14463_homunculas[] = "homunculas";
char bestiary_text_14474_gargoyle[] = "gargoyle";
char bestiary_text_14483_juggernaut[] = "Juggernaut";
char bestiary_text_14494_clay_golem[] = "Clay Golem";
char bestiary_text_14505_iron_golem[] = "Iron Golem";
char bestiary_text_14516_stone_golem[] = "Stone Golem";
char bestiary_text_14528_basilisk[] = "basilisk";
char bestiary_text_14537_cockatrice[] = "cockatrice";
char bestiary_text_14548_salamander[] = "Salamander";
char bestiary_text_14559_gorgon[] = "Gorgon";
char bestiary_text_14566_medusa[] = "Medusa";
char bestiary_text_14573_golblin[] = "golblin";
char bestiary_text_14581_black_goblin[] = "black goblin";
char bestiary_text_14594_crimson_goblin[] = "crimson goblin";
char bestiary_text_14609_hobgoblin[] = "hobgoblin";
char bestiary_text_14619_goblin_chieften[] = "goblin chieften";
char bestiary_text_14635_goblin_mage[sizeof("goblin ") - 1] = "goblin ";
char bestiary_text_14642_mage[] = "mage";
char bestiary_text_14647_goblin_king[] = "goblin king";
char bestiary_text_14659_fairy[] = "fairy";
char bestiary_text_14665_sprite[] = "sprite";
char bestiary_text_14672_brownie[] = "brownie";
char bestiary_text_14680_dryad[] = "dryad";
char bestiary_text_14686_pixie[] = "pixie";
char bestiary_text_14692_nymph[] = "nymph";
char bestiary_text_14698_hobbit[] = "hobbit";
char bestiary_text_14705_dwarf[] = "Dwarf";
char bestiary_text_14711_leprachan[] = "leprachan";
char bestiary_text_14721_elf[] = "Elf";
char bestiary_text_14725_wood_elf[] = "Wood Elf";
char bestiary_text_14734_dark_elf[] = "Dark Elf";
char bestiary_text_14743_high_elf[] = "High Elf";
char bestiary_text_14752_skeleton[] = "skeleton";
char bestiary_text_14761_zombie[] = "zombie";
char bestiary_text_14768_ghoul[] = "ghoul";
char bestiary_text_14774_mummy[] = "mummy";
char bestiary_text_14780_undead_fighter[] = "undead fighter";
char bestiary_text_14795_undead_priest[sizeof("undead ") - 1] = "undead ";
char bestiary_text_14802_priest[] = "priest";
char bestiary_text_14809_automaton[] = "automaton";
char bestiary_text_14819_will_o_wisp[] = "Will o'wisp";
char bestiary_text_14831_nightmare[] = "nightmare";
char bestiary_text_14841_spirit[] = "spirit";
char bestiary_text_14848_groaning_spirit[] = "groaning spirit";
char bestiary_text_14864_poltergeist[] = "poltergeist";
char bestiary_text_14876_revenge_spirit[] = "revenge spirit";
char bestiary_text_14891_ghost[] = "Ghost";
char bestiary_text_14897_banshee[] = "Banshee";
char bestiary_text_14905_lich[] = "lich";
char bestiary_text_14910_knight_lich[sizeof("Knight ") - 1] = "Knight ";
char bestiary_text_14917_lich[] = "Lich";
char bestiary_text_14922_prince_lich[] = "Prince Lich";
char bestiary_text_14934_king_lich[] = "King Lich";
char bestiary_text_14944_emperor_lich[] = "Emperor Lich";
char bestiary_text_14957_ancient_lich[] = "Ancient Lich";
char bestiary_text_14970_gnome[] = "gnome";
char bestiary_text_14976_psychic_leech[] = "psychic leech";
char bestiary_text_14990_demon_dog[sizeof("demon ") - 1] = "demon ";
char bestiary_text_14996_dog[] = "dog";
char bestiary_text_15000_demon_child[] = "demon child";
char bestiary_text_15012_imp[] = "imp";
char bestiary_text_15016_succubus[] = "Succubus";
char bestiary_text_15025_azithoth[] = "AZITHOTH";
char bestiary_text_15034_baalzebub[] = "Baalzebub";
char bestiary_text_15044_shub_niggurath[] = "SHUB NIGGURATH";
char bestiary_text_15059_ythoth[] = "Ythoth";
char bestiary_text_15066_balrog[] = "Balrog";
char bestiary_text_15073_high_daemon[] = "High Daemon";
char bestiary_text_15085_cthulhu[] = "CTHULHU";
char bestiary_text_15093_little_devil[] = "little devil";
char bestiary_text_15106_grubs[] = "grubs";
char bestiary_text_15112_minor_devil[] = "minor devil";
char bestiary_text_15124_soul_eater[] = "soul eater";
char bestiary_text_15135_lesser_devil[] = "lesser devil";
char bestiary_text_15148_archdevil[] = "Archdevil";
char bestiary_text_15158_high_devil[sizeof("High ") - 1] = "High ";
char bestiary_text_15163_devil[] = "Devil";
char bestiary_text_15169_tiamat[] = "Tiamat";
char bestiary_text_15176_azimonious[sizeof("Azimonious") - 1] = "Azimonious";
char related_separator_text[] = " ";
char bestiary_text_15188_wraith[] = "wraith";
char bestiary_text_15195_spectre[] = "spectre";
char bestiary_text_15203_black_wraith[] = "black wraith";
char bestiary_text_15216_white_wraith[] = "white wraith";
char bestiary_text_15229_slayer_wraith[sizeof("Slayer ") - 1] = "Slayer ";
char bestiary_text_15236_wraith[] = "Wraith";
char bestiary_text_15243_high_wraith[] = "High Wraith";
char bestiary_text_15255_exaulted_wraith[] = "Exaulted Wraith";
char bestiary_text_15271_death[] = "Death";
char bestiary_text_15277_vampire_bat[] = "vampire bat";
char bestiary_text_15289_vampire_wolf[sizeof("vampire ") - 1] = "vampire ";
char bestiary_text_15297_wolf[] = "wolf";
char bestiary_text_15302_fledgling_vampire[sizeof("fledgling ") - 1] = "fledgling ";
char bestiary_text_15312_vampire[] = "vampire";
char bestiary_text_15320_young_vampire[] = "young vampire";
char bestiary_text_15334_prince_vampire[sizeof("Prince ") - 1] = "Prince ";
char bestiary_text_15341_vampire[] = "Vampire";
char bestiary_text_15349_count_vladimir[] = "Count Vladimir";
char bestiary_text_15364_nosferatu[] = "Nosferatu";
char bestiary_text_15374_midget_giant[sizeof("midget ") - 1] = "midget ";
char bestiary_text_15381_giant[] = "giant";
char bestiary_text_15387_fire_giant[] = "fire giant";
char bestiary_text_15398_frost_giant[] = "frost giant";
char bestiary_text_15410_stone_giant[] = "stone giant";
char bestiary_text_15422_bronze_giant[] = "bronze giant";
char bestiary_text_15435_earth_giant[] = "earth giant";
char bestiary_text_15447_cloud_giant[] = "cloud giant";
char bestiary_text_15459_storm_giant[] = "storm giant";
char bestiary_text_15471_cyclops[] = "Cyclops";
char bestiary_text_15479_mold[] = "mold";
char bestiary_text_15484_fungus[] = "fungus";
char bestiary_text_15491_slime_mold[] = "slime mold";
char bestiary_text_15502_mushroom[] = "mushroom";
char bestiary_text_15511_red_lichen[] = "red lichen";
char bestiary_text_15522_moss[] = "moss";
char bestiary_text_15527_toadstool[] = "toadstool";
char bestiary_text_15537_truffle[] = "truffle";
char bestiary_text_15545_spores[] = "spores";
char bestiary_text_15552_venus_flytrap[] = "venus flytrap";
char bestiary_text_15566_sundew[] = "sundew";
char bestiary_text_15573_pitcher_plant[] = "pitcher plant";
char bestiary_text_15587_cactus[] = "cactus";
char bestiary_text_15594_mesquite_tree[] = "mesquite tree";
char bestiary_text_15608_treeant[] = "Treeant";
char bestiary_text_15616_triffid[] = "triffid";
char bestiary_text_15624_rat[] = "rat";
char bestiary_text_15628_possum[] = "possum";
char bestiary_text_15635_raccoon[] = "raccoon";
char bestiary_text_15643_hyena[] = "hyena";
char bestiary_text_15649_giant_bear[] = "giant bear";
char bestiary_text_15660_water_buffalo[] = "water buffalo";
char bestiary_text_15674_giant_sloth[] = "giant sloth";
char bestiary_text_15686_large_dog[] = "large dog";
char bestiary_text_15696_panther[] = "panther";
char bestiary_text_15704_jaguar[] = "jaguar";
char bestiary_text_15711_leopard[] = "leopard";
char bestiary_text_15719_lion[] = "lion";
char bestiary_text_15724_sabertooth_tiger[] = "sabertooth tiger";
char bestiary_text_15741_war_dog[] = "war dog";
char bestiary_text_15749_centaur[] = "centaur";
char bestiary_text_15757_pegasus[] = "pegasus";
char bestiary_text_15765_frog[] = "frog";
char bestiary_text_15770_salamander[] = "salamander";
char bestiary_text_15781_toad[] = "toad";
char bestiary_text_15786_bullfrog[] = "bullfrog";
char bestiary_text_15795_giant_toad[] = "giant toad";
char bestiary_text_15806_killer_frog[] = "killer frog";
char bestiary_text_15818_poison_toad[] = "poison toad";
char bestiary_text_15830_carnivorous_frog[] = "carnivorous frog";
char bestiary_text_15847_red_speckled_frog[] = "red speckled frog";
char bestiary_text_15865_giant_flying_vampire_fro[] = "giant flying vampire frog";
char bestiary_text_15891_giant_ant[] = "giant ant";
char bestiary_text_15901_housefly[] = "housefly";
char bestiary_text_15910_giant_scorpian[] = "giant scorpian";
char bestiary_text_15925_giant_beetle[] = "giant beetle";
char bestiary_text_15938_giant_centipede[] = "giant centipede";
char bestiary_text_15954_giant_spider[] = "giant spider";
char bestiary_text_15967_behemoth_earwig[] = "behemoth earwig";
char bestiary_text_15983_giant_wasp[] = "giant wasp";
char bestiary_text_15994_dinosaur_tick[] = "dinosaur tick";
char bestiary_text_16008_silkworm[] = "silkworm";
char bestiary_text_16017_blue_beetle[] = "blue beetle";
char bestiary_text_16029_ice_beetle[] = "ice beetle";
char bestiary_text_16040_boring_beetle[] = "boring beetle";
char bestiary_text_16054_stag_beetle[] = "stag beetle";
char bestiary_text_16066_iridescent_beetle[] = "iridescent beetle";
char bestiary_text_16084_mantis[] = "Mantis";
char bestiary_text_16091_shelob[] = "Shelob";
char bestiary_text_16098_mothra[] = "Mothra";
char related_fallback_text[] = "townsperson";
char bestiary_text_16117_ranger[] = "ranger";
char bestiary_text_16124_knight[] = "knight";
char bestiary_text_16131_assassin[] = "assassin";
char bestiary_text_16140_monk[] = "monk";
char bestiary_text_16145_illusionist[] = "illusionist";
char bestiary_text_16157_necromancer[] = "necromancer";
char bestiary_text_16169_alchemist[] = "alchemist";
char bestiary_text_16179_rogue[] = "rogue";
char bestiary_text_16185_thief[] = "thief";
char bestiary_text_16191_ninja[] = "ninja";
char bestiary_text_16197_druid[] = "druid";
char bestiary_text_16203_paladin[] = "paladin";
char bestiary_text_16211_city_guard[] = "city guard";
char bestiary_text_16222_shopkeeper[] = "shopkeeper";
char bestiary_text_16233_master_fighter[] = "Master Fighter";
char bestiary_text_16248_master_thief[] = "Master Thief";
char bestiary_text_16261_bishop[] = "Bishop";
char bestiary_text_16268_samurai[] = "Samurai";
char bestiary_text_16276_priestess[] = "Priestess";
char bestiary_text_16286_cardinal[] = "Cardinal";
char bestiary_text_16295_old_crone[] = "old crone";
char bestiary_text_16305_witch[] = "witch";
char bestiary_text_16311_jelly[] = "jelly";
char bestiary_text_16317_ooze_cube[] = "ooze cube";
char bestiary_text_16327_red_jelly[] = "red jelly";
char bestiary_text_16337_black_ooze[] = "black ooze";
char bestiary_text_16348_blob[] = "blob";
char bestiary_text_16353_giant_amoeba[] = "giant amoeba";
char bestiary_text_16366_orange_slime[] = "orange slime";
char bestiary_text_16379_ochre_jelly[] = "ochre jelly";
char bestiary_text_16391_air_elemental[] = "air elemental";
char bestiary_text_16405_water_elemental[] = "water elemental";
char bestiary_text_16421_earth_elemental[] = "earth elemental";
char bestiary_text_16437_fire_elemental[] = "fire elemental";
char bestiary_text_16452_cherub[] = "cherub";
char bestiary_text_16459_angel[] = "angel";
char bestiary_text_16465_seraphim[] = "seraphim";
char bestiary_text_16474_holy_avenger[] = "holy avenger";
char bestiary_text_16487_alligator_snapper[] = "alligator snapper";
char bestiary_text_16505_alligator[] = "alligator";
char bestiary_text_16515_crocodile[] = "crocodile";
char bestiary_text_16525_giant_pirhana[] = "giant pirhana";
char bestiary_text_16539_giant_octopus[] = "giant octopus";
char bestiary_text_16553_merman[] = "merman";
char bestiary_text_16560_creature[] = "Creature";
char bestiary_text_16569_nellie[] = "Nellie";
char bestiary_text_16576_kraken[] = "Kraken";
char bestiary_text_16583_human[] = "Human";
char bestiary_text_16589_animal[] = "animal";
char bestiary_text_16596_undead[] = "Undead";
char bestiary_text_16603_demon[] = "Demon";
char bestiary_text_16609_insect[] = "insect";
char bestiary_text_16616_dragon[] = "Dragon";
char bestiary_text_16623_giant[] = "Giant";
char bestiary_text_16629_orc[] = "Orc";
char bestiary_text_16633_goblin[] = "Goblin";
char bestiary_text_16640_frog[] = "Frog";
char bestiary_text_16645_fairy[] = "Fairy";
char bestiary_text_16651_carnivorous_plant[] = "Carnivorous Plant";
char bestiary_text_16669_troll[] = "Troll";
char bestiary_text_16675_jelly[] = "Jelly";
char bestiary_text_16681_elemental[] = "Elemental";
char bestiary_text_16691_angel[] = "Angel";
char bestiary_text_16697_fish[] = "Fish";
char bestiary_text_16702_lawful_good[] = "lawful good";
char bestiary_text_16714_neutral_good[] = "neutral good";
char bestiary_text_16727_chaotic_good[] = "chaotic good";
char bestiary_text_16740_lawful_neutral[] = "lawful neutral";
char bestiary_text_16755_neutral_neutral[] = "neutral neutral";
char bestiary_text_16771_chaotic_neutral[] = "chaotic neutral";
char bestiary_text_16787_lawful_evil[] = "lawful evil";
char bestiary_text_16799_neutral_evil[] = "neutral evil";
char bestiary_text_16812_chaotic_evil[] = "chaotic evil";
char related_alert_text[] = "you see through the illusion!";
char secondary_actor_text[] = ", ";
char corpse_suffix[] = " corpse";
char findspot_failure_message[] = "fnc1";
char advancement_heading[] = "You are a higher level!";
char advancement_mana_message[] = "you get more mana!";
char advancement_strength_message[] = "you feel stronger!";
char advancement_intelligence_message[] = "you feel smarter!";
char advancement_wisdom_message[] = "you feel wiser!";
char advancement_agility_message[] = "you feel nimbler!";
char advancement_hit_point_message[] = "you get more hit points!";
char advancement_constitution_message[] = "you feel sturdier";
char death_phrase_extreme_agony[] = " dies in extreme agony";
char death_phrase_falls_dead[] = " moans, groans and falls down dead";
char death_phrase_convulsions[] = " shakes and dies in convulsions";
char death_phrase_ichor[] = " bleeds fountains of ichor and dies";
char death_phrase_croaks[] = " screams and croaks on the spot";
char death_phrase_expires[] = " teeters, totters and expires with a hiss";
char death_phrase_ex_monster[] = " is pushing up daisies, it is an ex-monster";
char dead_player_message[] = "you are dead, hit <esc> to exit game";
char escape_key_message[] = "press escape key!";
char pet_death_message[] = "some way to treat your pets!";
char death_prefix[] = "The ";
char missing_record_message[] = "km1";
char missing_owner_record[] = "dm1";
char first_missing_action_message[] = "mm1";
char second_missing_action_message[] = "mm2";
char third_missing_action_message[] = "mm3";
char missing_spawn_terrain_message[sizeof("no monster ") - 1] = "no monster ";
