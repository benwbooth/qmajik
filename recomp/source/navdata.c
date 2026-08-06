#include "navdata.h"

/*
 * Navigation, spell-list, and parley text data for segment C28440, in the
 * executable's exact emission order.  parley_with_monster's automatic-array
 * templates precede this block; every string is forward-declared by
 * the routines above that use it.
 */

int divine_spells[] = {
    3, 4, 2, 6, 7, 8, 9, 10, 11, 14, 20, 25, 26, 30, 31,
    32, 34, 35, 29, 36, 37, 39, 40, 41, 45, 43, 44, 49, 50,
    51, 52, 53, 58, 59, 66, 67, 68, 70, 72, 74, 76, 78, 86,
    83, 84, 88, 255
};

int arcane_spells[] = {
    0, 1, 2, 3, 4, 5, 21, 22, 23, 24, 25, 26, 27, 28, 30,
    31, 32, 33, 38, 39, 40, 41, 45, 46, 54, 55, 56, 57, 60,
    64, 65, 66, 69, 70, 72, 76, 77, 78, 79, 80, 81, 82, 85,
    86, 87, 88, 255
};

char less_tired_message[] = "you are less tired";

char jump_prefix[] = "the ";
char jump_towards_player[] = " jumps towards you";
char jump_suffix[] = " jumps";

char tracking_created_message[] = "Welcome to my Shoppe!";
char tracking_subject_prefix[] = "Hey! ";
char tracking_subject_suffix[] = ", you have not paid yet!";
char tracking_visible_message[] = "one more step and I call the guards!!";
char tracking_lost_message[] = "You thief!! Guards! Guards!!";

char parley_mood_prepared[] = "prepared to attack";
char parley_mood_angry[] = "angry";
char parley_mood_peeved[] = "peeved";
char parley_mood_unhappy[] = "unhappy";
char parley_mood_irritated[] = "irritated";
char parley_mood_noncommittal[] = "noncommittal";
char parley_mood_more_pleased[] = "more pleased";
char parley_mood_optimistic[] = "optimistic";
char parley_mood_friendlier[] = "friendlier";
char parley_mood_cooperative[] = "cooperative";
char parley_mood_beneficiant[] = "beneficiant";

char parley_option_attack[] = "a - sneak attack";
char parley_option_give[] = "g - give item or coins";
char parley_option_wheedle[] = "w - wheedle spare change";
char parley_option_ripoff[] = "r - attempt to ripoff";
char parley_option_information[] = "i - ask for information";
char parley_option_buy[] = "b - buy";
char parley_option_sell[] = "s - sell";
char parley_option_credit[] = "c - credit check";

char parley_select[] = "select monster to parley";
char parley_no_monster[] = "no monster here";
char parley_self[] = "you cannot parley yourself!";
char parley_too_far[] = "monster too far away to parley";
char parley_refused[] =
    "the monster sneers at you and attacks!";
char parley_silence[] = "he does not seem to hear you!";
char parley_angry[] = "this is an angry monster!";
char parley_too_dumb[] = "monster too dumb to parley";
char parley_success[] = "monster will parley!";
char parley_title[] = "PARLEY MONSTER";
char parley_shopkeeper[] = "ain't I cute?";
char parley_mood_prefix[] = "Monster is ";
char parley_breaks_off[] =
    ". The monster breaks off parley";
char parley_attacks[] = " and attacks";
char parley_continue[] = "hit any key to continue!";
char parley_prompt[] = ". Select action or <esc> parley";
char parley_change[] = "here's your change!";
char parley_information_refused[] =
    "it snarls, hummph..I've told you too much";
char parley_attack_failed[] =
    "the attack fails! The monster is angry!";
char parley_free_attack[] = "you get a free attack";
char parley_steal_attempt[] = "you attempt to steal";
char parley_stole[] = "you steal something!";
char parley_nothing_to_steal[] =
    "monster has nothing to steal";
char parley_caught[] = "but it caught you in the attempt";
char parley_seen[] = "it may have seen you try it";
char parley_failed[] = "you fail";
char parley_nothing_to_give[] = "nothing to give";
char parley_nothing_chosen[] = "nothing chosen to give";
char parley_thanks[] = "he mutters thanks...";
char parley_master_thanks[] =
    "the monster and his master mutter thanks";
char parley_help[] = "the monster says he will help you";
char parley_join[] = "by joining your party for a while";
char parley_ungrateful[] =
    "(pssst...he does not seem too terribly grateful)";
char parley_ignored[] = "the monster ignores you";
char parley_warning[] = "he tells you to stop bugging him";
char parley_buy_what[] = "buy what?";
char parley_not_stock[] =
    "that item is not in my inventory";
char parley_costs[] = "that costs ";
char parley_pay[] = ". Pay? (y/n)";
char parley_friend_price[] =
    "Ok Buddy, since you're my friend only ";
char parley_not_enough_credit[] =
    "you do not have enough credit for this";
char parley_no_credit_yet[] =
    "you have no credit with me yet!";
char parley_sell_what[] = "sell what?";
char parley_will_pay[] = "I will pay ";
char parley_sell_prompt[] = ". Sell? (y/n)";
char parley_own_stock[] = "I do not buy my own stock!";
char parley_business[] =
    "thanks for your business, fine adventurer!";
char parley_credit_prefix[] = "you have ";
char parley_credit_suffix[] =
    " gold pieces line of credit";
char parley_no_credit[] =
    "you have no credit with me, you bum!";
char parley_option_error[] =
    "you must enter the option letter!";

char no_spellbook[] = "you have no spellbook, too bad!";
char no_page[] = "cannot find page";
char already_has_spell[] = "Sorry, you already have this spell";
char endowed_spell[] =
    "he states, I endow you with a new spell!";
char give_spell_prefix[] = "I give you ";
char trainer_disappears[] = "he disappears";
