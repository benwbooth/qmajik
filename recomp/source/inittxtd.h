/*
 * Private storage definitions for gameinit.c: startup and initialization text.
 *
 * This file is included exactly once, at the original declaration position in
 * its owning translation unit.  These ordinary globals are intentionally kept
 * in the historical declaration order; the exact build verifies that Turbo C
 * and TLINK place them contiguously as the original data block was placed.
 */
/* ===== Begin inlined source: INITTEXT.C ===== */
#include "inittext.h"
char startup_out_of_memory_tail[] = "o memory";
char startup_monclock_not_incremented[] = "monclock not incd";
char startup_cannot_hear_feet[] = "it cannot hear your feet";
char startup_footsteps_awoke_monster[] = "your footsteps awoke the monster";
char startup_actor_subject_prefix[] = "the ";
char startup_actor_seen_suffix[] = " sees you.";
char startup_continue_prompt[] = " - strike <RETURN> to continue - ";
char startup_arrow_key_help[] = "arrowkeys - take a step";
char startup_quit_command[] = "(Q)uit";
char startup_pickup_command[] = "(p)ickup";
char startup_cast_command[] = "(c)ast";
char startup_inventory_command[] = "(i)nventory list";
char startup_put_in_pack_command[] = "(P)ut in pack";
char startup_get_from_pack_command[] = "(g)et from pack";
char startup_wear_command[] = "(w)ear";
char startup_takeoff_command[] = "(T)akeoff";
char startup_quaff_command[] = "(q)uaff";
char startup_zap_command[] = "(z)ap";
char startup_eat_command[] = "(E)at";
char startup_run_command[] = "(r)un";
char startup_wait_command[] = "(.)wait";
char startup_help_command[] = "(?)help";
char startup_operate_command[] = "(o)perate Item(door/chest/etc)";
char startup_move_map_command[] = "(shift arrows) move Map";
char startup_center_screen_command[] = "(INSERT KEY) center screen";
char startup_yell_command[] = "(Y)ell at Tamed";
char startup_options_command[] = "(O)ption selection";
char startup_equipment_command[] = "(e)quipment list";
char startup_drop_command[] = "(d)rop";
char startup_throw_command[] = "(t)hrow";
char startup_examine_command[] = "e(x)amine location";
char startup_search_command[] = "(s)earch";
char startup_bash_command[] = "(B)ash";
char startup_downstairs_command[] = "(>) go downstairs";
char startup_upstairs_command[] = "(<) go upstairs";
char startup_parley_command[] = "(H)old parley";
char startup_disarm_command[] = "(D)isarm trap";
char startup_kick_command[] = "(k)ick";
char startup_jump_command[] = "(j)ump";
char startup_name_command[] = "(n)ame Monster or Item";
char startup_commune_command[] = "(C)ommune with Gods";
char startup_weight_command[] = "(W)eight check";
char startup_status_command[] = "(S)tatus Screen";
char startup_command_summary_title[] = "MAJIK Command Summary";
char startup_overspeed_warning[] = "your speed is over 27!!";
char startup_die_or_wait_question[] = "die or wait out infinity?...die? (y/n)";
char startup_quit_question[] = "Really Quit?(y/n)";
char startup_run_word[] = "run";
char startup_broken_stairs_message[] = "these stairs are broken!";
char startup_help_hint[] = "? for help";
char startup_help_marker_fragment[] = "ge1";
char startup_status_effect_prefix[sizeof("you are no longer as ") - 1] =
    "you are no longer as ";
/* ===== End inlined source: INITTEXT.C ===== */
