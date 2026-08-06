#ifndef QMAJIK_NAVIGATION_DATA_H
#define QMAJIK_NAVIGATION_DATA_H

/* navdata.c is the single storage owner for the navigation, shopkeeper,
   parley, and spell-training data emitted by the original C2844 unit. */
enum navigation_data_layout {
    QMAJIK_NAVIGATION_SPELL_LIST_ENTRIES = 47
};

/* Turbo C must see these as tentative near-data declarations before their
   initialized definitions in navdata.c to preserve its relocation choices. */
#define QMAJIK_NAVIGATION_DATA_STORAGE

QMAJIK_NAVIGATION_DATA_STORAGE int near divine_spells[QMAJIK_NAVIGATION_SPELL_LIST_ENTRIES];
QMAJIK_NAVIGATION_DATA_STORAGE int near arcane_spells[QMAJIK_NAVIGATION_SPELL_LIST_ENTRIES];

QMAJIK_NAVIGATION_DATA_STORAGE char near less_tired_message[sizeof("you are less tired")];
QMAJIK_NAVIGATION_DATA_STORAGE char near jump_prefix[sizeof("the ")];
QMAJIK_NAVIGATION_DATA_STORAGE char near jump_towards_player[sizeof(" jumps towards you")];
QMAJIK_NAVIGATION_DATA_STORAGE char near jump_suffix[sizeof(" jumps")];
QMAJIK_NAVIGATION_DATA_STORAGE char near tracking_created_message[sizeof("Welcome to my Shoppe!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near tracking_subject_prefix[sizeof("Hey! ")];
QMAJIK_NAVIGATION_DATA_STORAGE char near tracking_subject_suffix[sizeof(", you have not paid yet!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near tracking_visible_message[sizeof("one more step and I call the guards!!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near tracking_lost_message[sizeof("You thief!! Guards! Guards!!")];

QMAJIK_NAVIGATION_DATA_STORAGE char near parley_mood_prepared[sizeof("prepared to attack")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_mood_angry[sizeof("angry")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_mood_peeved[sizeof("peeved")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_mood_unhappy[sizeof("unhappy")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_mood_irritated[sizeof("irritated")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_mood_noncommittal[sizeof("noncommittal")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_mood_more_pleased[sizeof("more pleased")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_mood_optimistic[sizeof("optimistic")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_mood_friendlier[sizeof("friendlier")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_mood_cooperative[sizeof("cooperative")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_mood_beneficiant[sizeof("beneficiant")];

QMAJIK_NAVIGATION_DATA_STORAGE char near parley_option_attack[sizeof("a - sneak attack")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_option_give[sizeof("g - give item or coins")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_option_wheedle[sizeof("w - wheedle spare change")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_option_ripoff[sizeof("r - attempt to ripoff")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_option_information[sizeof("i - ask for information")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_option_buy[sizeof("b - buy")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_option_sell[sizeof("s - sell")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_option_credit[sizeof("c - credit check")];

QMAJIK_NAVIGATION_DATA_STORAGE char near parley_select[sizeof("select monster to parley")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_no_monster[sizeof("no monster here")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_self[sizeof("you cannot parley yourself!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_too_far[sizeof("monster too far away to parley")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_refused[sizeof("the monster sneers at you and attacks!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_silence[sizeof("he does not seem to hear you!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_angry[sizeof("this is an angry monster!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_too_dumb[sizeof("monster too dumb to parley")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_success[sizeof("monster will parley!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_title[sizeof("PARLEY MONSTER")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_shopkeeper[sizeof("ain't I cute?")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_mood_prefix[sizeof("Monster is ")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_breaks_off[sizeof(". The monster breaks off parley")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_attacks[sizeof(" and attacks")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_continue[sizeof("hit any key to continue!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_prompt[sizeof(". Select action or <esc> parley")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_change[sizeof("here's your change!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_information_refused[sizeof("it snarls, hummph..I've told you too much")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_attack_failed[sizeof("the attack fails! The monster is angry!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_free_attack[sizeof("you get a free attack")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_steal_attempt[sizeof("you attempt to steal")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_stole[sizeof("you steal something!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_nothing_to_steal[sizeof("monster has nothing to steal")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_caught[sizeof("but it caught you in the attempt")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_seen[sizeof("it may have seen you try it")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_failed[sizeof("you fail")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_nothing_to_give[sizeof("nothing to give")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_nothing_chosen[sizeof("nothing chosen to give")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_thanks[sizeof("he mutters thanks...")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_master_thanks[sizeof("the monster and his master mutter thanks")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_help[sizeof("the monster says he will help you")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_join[sizeof("by joining your party for a while")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_ungrateful[sizeof("(pssst...he does not seem too terribly grateful)")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_ignored[sizeof("the monster ignores you")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_warning[sizeof("he tells you to stop bugging him")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_buy_what[sizeof("buy what?")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_not_stock[sizeof("that item is not in my inventory")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_costs[sizeof("that costs ")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_pay[sizeof(". Pay? (y/n)")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_friend_price[sizeof("Ok Buddy, since you're my friend only ")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_not_enough_credit[sizeof("you do not have enough credit for this")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_no_credit_yet[sizeof("you have no credit with me yet!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_sell_what[sizeof("sell what?")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_will_pay[sizeof("I will pay ")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_sell_prompt[sizeof(". Sell? (y/n)")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_own_stock[sizeof("I do not buy my own stock!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_business[sizeof("thanks for your business, fine adventurer!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_credit_prefix[sizeof("you have ")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_credit_suffix[sizeof(" gold pieces line of credit")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_no_credit[sizeof("you have no credit with me, you bum!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near parley_option_error[sizeof("you must enter the option letter!")];

QMAJIK_NAVIGATION_DATA_STORAGE char near no_spellbook[sizeof("you have no spellbook, too bad!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near no_page[sizeof("cannot find page")];
QMAJIK_NAVIGATION_DATA_STORAGE char near already_has_spell[sizeof("Sorry, you already have this spell")];
QMAJIK_NAVIGATION_DATA_STORAGE char near endowed_spell[sizeof("he states, I endow you with a new spell!")];
QMAJIK_NAVIGATION_DATA_STORAGE char near give_spell_prefix[sizeof("I give you ")];
QMAJIK_NAVIGATION_DATA_STORAGE char near trainer_disappears[sizeof("he disappears")];

#undef QMAJIK_NAVIGATION_DATA_STORAGE

#endif
