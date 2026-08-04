#include "gstate.h"
/* H parley action recovered from MAJIK.EXE. */

struct parley_record {
    struct parley_record far *next;
    char unused_0004[4];
    unsigned int flags;
    int link_kind;
    char unused_000c[2];
    int code;
    char unused_0010[2];
    int amount;
};

struct parley_item {
    struct parley_item far *next;
    struct parley_item far *previous;
    int quantity;
    char unused_000a[3];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int flags;
    unsigned char type;
    unsigned char group;
    struct parley_record far *records;
};

struct parley_hands {
    struct parley_item far *primary;
    struct parley_item far *secondary;
    struct parley_item far *paired;
};

struct parley_statistics {
    char unused_0000[7];
    unsigned char combat_power;
    unsigned char unused_0008;
    unsigned char intelligence;
    unsigned char unused_000a;
    unsigned char charisma;
};

struct parley_actor {
    char unused_0000[8];
    struct parley_record far *records;
    struct parley_actor far *owner;
    struct parley_actor far *target;
    struct parley_statistics far *statistics;
    struct parley_item far *inventory;
    struct parley_hands far *hands;
    char unused_0020[4];
    int action_count;
    unsigned char actor_class;
    unsigned char actor_subclass;
    unsigned char power;
    char unused_0029[2];
    unsigned char row;
    unsigned char column;
    char unused_002d[2];
    unsigned char deity;
    unsigned char state_flags;
};

struct parley_descriptor {
    char unused_0000[0x10];
    int value;
    char unused_0012[0x0f];
};

struct parley_definition {
    char unused_0000[5];
    struct parley_descriptor far *descriptors;
    char unused_0009[2];
};

struct parley_spell_definition {
    char unused_0000[2];
    unsigned char level;
    char unused_0003[2];
    char far *name;
    char unused_0009[2];
    int word_000b;
    int word_000d;
    char unused_000f[0x12];
};

struct parley_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct parley_cell parley_map_row[50];

struct parley_shared_state {
    char unused_0000[0x108];
    parley_map_row far *map;
    char unused_010c[0x37];
    struct parley_actor far *current_actor;
};

struct parley_display_constants {
    char unused_0000[0x98b];
    int cell_width;
    char unused_098d[0x10];
    int text_color;
    char unused_099f[4];
    int cell_height;
};

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#define spellbook_definition \
    (*(struct parley_definition far *)(&nd003a + 16094U))
#define spellbook_page_definition \
    (*(struct parley_definition far *)(&nd003a + 16083U))
#define definition_groups \
    ((struct parley_definition far * far *)(&nd003a + 16765U))
#define spell_definitions \
    ((struct parley_spell_definition far *)(&type_data_tail - 4257U))
#define special_shared \
    (*(struct parley_shared_state far *)QMAJIK_GAME_DATA_BASE)
typedef struct parley_actor far * far *parley_actor_table;
typedef struct parley_record far * far *parley_field_table;
#define special_actor_lists \
    (*(parley_actor_table far *)(&actor_detach_error + 4U))
#define special_field_lists \
    (*(parley_field_table far *)(&actor_detach_error + 8U))
#define display_constants \
    (*(struct parley_display_constants far *) \
         ((unsigned char far *)&display_mode - 2417U))
#define message_buffer ((char far *)shared_message_buffer)
#else
extern struct parley_definition far spellbook_definition;
extern struct parley_definition far spellbook_page_definition;
extern struct parley_definition far * far definition_groups[];
extern struct parley_spell_definition far spell_definitions[];
extern struct parley_shared_state special_shared;
extern struct parley_actor far * far *special_actor_lists;
extern struct parley_record far * far *special_field_lists;
extern struct parley_display_constants display_constants;
extern char far message_buffer[];
#endif

extern int write_message_line();
extern int random_below(int upper);
extern int strcpy();
extern int strcat();
extern void far *add_actor_record();
extern int play_sound_effect();
extern int remove_parley_actor(struct parley_actor far *actor);
extern int pick_map_target(struct parley_actor far *actor,
                           int far *row, int far *column);
extern void far *create_at_head_8();
extern int copy_visible_terrain(int window);
extern int clear_screen_rows(int window);
extern int redraw_screen_rows(int window);
extern int moveto(int x, int y);
extern int sprintf();
extern int draw_game_text(int color, char far *message);
extern int show_splash_art(int color);
extern unsigned int read_key_code(void);
extern int read_and_echo_key(void);
extern char far *show_random_rumor(void);
extern int give_parley_change(struct parley_actor far *actor, int amount);
extern int remove_actor_effect_chain(struct parley_actor far *actor,
                                     struct parley_record far *record);
extern int place_map_object(int row, int column,
                            struct parley_item far *item);
extern int add_object_chain_to_cell(int row, int column,
                                    struct parley_item far *item);
extern void far *remove_actor_record(struct parley_item far *item,
                                     void far *announce_source);
extern void far *create_word_record();
extern int insert_node_after();
extern int create_event_record(
    int zero, struct parley_actor far *actor, int second_zero,
    int third_zero, struct parley_record far *record, int duration,
    int selector, int final_zero);
extern char far *itoa(int value, char far *text, int radix);

#ifdef QMAJIK_C2844_SHARED_DATA
char parley_mood_prepared[19];
char parley_mood_angry[6];
char parley_mood_peeved[7];
char parley_mood_unhappy[8];
char parley_mood_irritated[10];
char parley_mood_noncommittal[13];
char parley_mood_more_pleased[13];
char parley_mood_optimistic[11];
char parley_mood_friendlier[11];
char parley_mood_cooperative[12];
char parley_mood_beneficiant[12];
char parley_option_attack[17];
char parley_option_give[23];
char parley_option_wheedle[25];
char parley_option_ripoff[22];
char parley_option_information[24];
char parley_option_buy[8];
char parley_option_sell[9];
char parley_option_credit[17];
char parley_select[25];
char parley_no_monster[16];
char parley_self[28];
char parley_too_far[31];
char parley_refused[39];
char parley_silence[30];
char parley_angry[26];
char parley_too_dumb[27];
char parley_success[21];
char parley_title[15];
char parley_shopkeeper[14];
char parley_mood_prefix[12];
char parley_breaks_off[32];
char parley_attacks[13];
char parley_continue[25];
char parley_prompt[32];
char parley_change[20];
char parley_information_refused[42];
char parley_attack_failed[40];
char parley_free_attack[22];
char parley_steal_attempt[21];
char parley_stole[21];
char parley_nothing_to_steal[29];
char parley_caught[33];
char parley_seen[28];
char parley_failed[9];
char parley_nothing_to_give[16];
char parley_nothing_chosen[23];
char parley_thanks[21];
char parley_master_thanks[41];
char parley_help[34];
char parley_join[34];
char parley_ungrateful[49];
char parley_ignored[24];
char parley_warning[33];
char parley_buy_what[10];
char parley_not_stock[33];
char parley_costs[12];
char parley_pay[13];
char parley_friend_price[39];
char parley_not_enough_credit[39];
char parley_no_credit_yet[32];
char parley_sell_what[11];
char parley_will_pay[12];
char parley_sell_prompt[14];
char parley_own_stock[27];
char parley_business[43];
char parley_credit_prefix[10];
char parley_credit_suffix[28];
char parley_no_credit[37];
char parley_option_error[34];
int divine_spells[47];
int arcane_spells[47];
char no_spellbook[32];
char no_page[17];
char already_has_spell[35];
char endowed_spell[41];
char give_spell_prefix[12];
char trainer_disappears[14];
#else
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

static char parley_select[] = "select monster to parley";
static char parley_no_monster[] = "no monster here";
static char parley_self[] = "you cannot parley yourself!";
static char parley_too_far[] = "monster too far away to parley";
static char parley_refused[] =
    "the monster sneers at you and attacks!";
static char parley_silence[] = "he does not seem to hear you!";
static char parley_angry[] = "this is an angry monster!";
static char parley_too_dumb[] = "monster too dumb to parley";
static char parley_success[] = "monster will parley!";
static char parley_title[] = "PARLEY MONSTER";
static char parley_shopkeeper[] = "ain't I cute?";
static char parley_mood_prefix[] = "Monster is ";
static char parley_breaks_off[] =
    ". The monster breaks off parley";
static char parley_attacks[] = " and attacks";
static char parley_continue[] = "hit any key to continue!";
static char parley_prompt[] = ". Select action or <esc> parley";
static char parley_change[] = "here's your change!";
static char parley_information_refused[] =
    "it snarls, hummph..I've told you too much";
static char parley_attack_failed[] =
    "the attack fails! The monster is angry!";
static char parley_free_attack[] = "you get a free attack";
static char parley_steal_attempt[] = "you attempt to steal";
static char parley_stole[] = "you steal something!";
static char parley_nothing_to_steal[] =
    "monster has nothing to steal";
static char parley_caught[] = "but it caught you in the attempt";
static char parley_seen[] = "it may have seen you try it";
static char parley_failed[] = "you fail";
static char parley_nothing_to_give[] = "nothing to give";
static char parley_nothing_chosen[] = "nothing chosen to give";
static char parley_thanks[] = "he mutters thanks...";
static char parley_master_thanks[] =
    "the monster and his master mutter thanks";
static char parley_help[] = "the monster says he will help you";
static char parley_join[] = "by joining your party for a while";
static char parley_ungrateful[] =
    "(pssst...he does not seem too terribly grateful)";
static char parley_ignored[] = "the monster ignores you";
static char parley_warning[] = "he tells you to stop bugging him";
static char parley_buy_what[] = "buy what?";
static char parley_not_stock[] =
    "that item is not in my inventory";
static char parley_costs[] = "that costs ";
static char parley_pay[] = ". Pay? (y/n)";
static char parley_friend_price[] =
    "Ok Buddy, since you're my friend only ";
static char parley_not_enough_credit[] =
    "you do not have enough credit for this";
static char parley_no_credit_yet[] =
    "you have no credit with me yet!";
static char parley_sell_what[] = "sell what?";
static char parley_will_pay[] = "I will pay ";
static char parley_sell_prompt[] = ". Sell? (y/n)";
static char parley_own_stock[] = "I do not buy my own stock!";
static char parley_business[] =
    "thanks for your business, fine adventurer!";
static char parley_credit_prefix[] = "you have ";
static char parley_credit_suffix[] =
    " gold pieces line of credit";
static char parley_no_credit[] =
    "you have no credit with me, you bum!";
static char parley_option_error[] =
    "you must enter the option letter!";

static int divine_spells[] = {
    3, 4, 2, 6, 7, 8, 9, 10, 11, 14, 20, 25, 26, 30, 31,
    32, 34, 35, 29, 36, 37, 39, 40, 41, 45, 43, 44, 49, 50,
    51, 52, 53, 58, 59, 66, 67, 68, 70, 72, 74, 76, 78, 86,
    83, 84, 88, 255
};

static int arcane_spells[] = {
    0, 1, 2, 3, 4, 5, 21, 22, 23, 24, 25, 26, 27, 28, 30,
    31, 32, 33, 38, 39, 40, 41, 45, 46, 54, 55, 56, 57, 60,
    64, 65, 66, 69, 70, 72, 76, 77, 78, 79, 80, 81, 82, 85,
    86, 87, 88, 255
};

static char no_spellbook[] = "you have no spellbook, too bad!";
static char no_page[] = "cannot find page";
static char already_has_spell[] = "Sorry, you already have this spell";
static char endowed_spell[] =
    "he states, I endow you with a new spell!";
static char give_spell_prefix[] = "I give you ";
static char trainer_disappears[] = "he disappears";
#endif

int parley_spell_endowment(struct parley_actor far *teacher,
                           struct parley_actor far *student,
                           int difference);

int action_h(struct parley_actor far *actor)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    struct parley_actor far *target;
    struct parley_record far *temper_record;
    struct parley_record far *position_record;
    struct parley_record far *record;
    struct parley_item far *selected;
    int difference;
    int sufficient;
    int index;
    int key;
    int item_count;
    int action_count;
    int answer;
    int already_replied;
    struct parley_definition far *definition;
    struct parley_descriptor far *descriptor;
    char number_buffer[6];
    char far *moods[11] = {
        parley_mood_prepared, parley_mood_angry, parley_mood_peeved,
        parley_mood_unhappy, parley_mood_irritated,
        parley_mood_noncommittal, parley_mood_more_pleased,
        parley_mood_optimistic, parley_mood_friendlier,
        parley_mood_cooperative, parley_mood_beneficiant
    };
    char far *actions[8] = {
        parley_option_attack, parley_option_give, parley_option_wheedle,
        parley_option_ripoff, parley_option_information,
        parley_option_buy, parley_option_sell, parley_option_credit
    };
    register int disposition;
    register int item_value;

    row_pointer = &row;
    column_pointer = &column;
    already_replied = 0;
    write_message_line(parley_select);
    pick_map_target(actor, row_pointer, column_pointer);
    target = special_actor_lists[
        special_shared.map[*row_pointer][*column_pointer].actors];
    if (target == 0) {
        write_message_line(parley_no_monster);
        goto failed;
    }
    if (target == actor) {
        write_message_line(parley_self);
        goto failed;
    }
    if ((int)target->row - (int)actor->row > 1 ||
        (int)target->column - (int)actor->column > 1) {
        write_message_line(parley_too_far);
        goto failed;
    }
    if ((actor->deity == 0 && special_shared.current_actor->deity > 5) ||
        (actor->deity == 6 && special_shared.current_actor->deity < 3) ||
        target->deity == 8) {
        write_message_line(parley_refused);
        goto failed;
    }
    if (find_record_by_key_8(
            special_field_lists[
                special_shared.map[actor->row][actor->column].fields],
            0x98) != 0) {
        write_message_line(parley_silence);
        goto failed;
    }

    if (target->actor_subclass == 0 && target->actor_class == 0x11)
        action_count = 8;
    else
        action_count = 5;

    if ((temper_record =
             find_record_by_key_8(target->records, 0x6d)) != 0)
        disposition = temper_record->amount;
    else
        disposition = 5;

    if (disposition < 2) {
        write_message_line(parley_angry);
        if (disposition == 0)
            target->target = actor;
        actor->action_count += actor_minimum_value(actor);
        if (temper_record == 0)
            create_at_head_8(target, 0x6d, 0, disposition, 0, 0);
        else
            temper_record->amount = disposition;
        goto succeeded;
    }

    if (total_actor_effect(target, 0x41b,
                           target->statistics->intelligence) < 10) {
        write_message_line(parley_too_dumb);
        goto spend_turn;
    }

    write_message_line(parley_success);
    copy_visible_terrain(0x10);

    item_value = 0;
parley_menu:
    clear_screen_rows(0x10);
    moveto(display_constants.cell_width,
           display_constants.cell_height);
    sprintf(message_buffer, parley_title);
    draw_game_text(display_constants.text_color, message_buffer);
    play_sound_effect(0x10);
    show_splash_art(2);
    if (action_count > 5)
        write_message_line(parley_shopkeeper);

    index = 0;
    while (index < action_count) {
        moveto(
            display_constants.cell_width,
            (index + 2) * display_constants.cell_height +
                display_constants.cell_height);
        sprintf(message_buffer, actions[index]);
        draw_game_text(display_constants.text_color, message_buffer);
        ++index;
    }

    strcpy(message_buffer, parley_mood_prefix);
    strcat(message_buffer, moods[disposition]);
    if (disposition < 2) {
        strcat(message_buffer, parley_breaks_off);
        if (disposition < 1) {
            target->state_flags &= 0xfe;
            select_record_mode(target, 1);
            target->target = actor;
            strcat(message_buffer, parley_attacks);
        }
        if (temper_record == 0)
            create_at_head_8(target, 0x6d, 0, disposition, 0, 0);
        write_message_line(message_buffer);
        write_message_line(parley_continue);
        read_and_echo_key();
        redraw_screen_rows(0x10);
    } else
        goto continue_parley;

spend_turn:
    actor->action_count += actor_minimum_value(actor);
    goto succeeded;

continue_parley:
    strcat(message_buffer, parley_prompt);
    write_message_line(message_buffer);
    key = read_key_code();

    switch (key) {
    case 0x1b:
        redraw_screen_rows(0x10);
        actor->action_count += actor_minimum_value(actor);
        record = find_record_by_key_8(target->records, 0x84);
        if (record == 0)
            goto succeeded;
        give_parley_change(actor, record->amount);
        write_message_line(parley_change);
        remove_actor_effect_chain(target, record);
        goto succeeded;

    case 'i':
        if (random_below(20) < 10 && already_replied == 0) {
            write_message_line(show_random_rumor());
            already_replied = 1;
        } else {
            write_message_line(parley_information_refused);
        }
        goto parley_menu;

    case 'a':
        if (target->statistics->combat_power > 14 ||
            random_below(100) <
                (int)target->statistics->combat_power * 2) {
            write_message_line(parley_attack_failed);
            disposition = 0;
            if (temper_record == 0) {
create_hostile_record:
                create_at_head_8(target, 0x6d, 0, disposition, 0, 0);
                goto make_hostile;
            }
            goto update_hostile_record;
        }
        write_message_line(parley_free_attack);
        target->action_count += actor_minimum_value(target);
        disposition = 1;
        if (temper_record == 0)
            create_at_head_8(target, 0x6d, 0, disposition, 0, 0);
        else
            temper_record->amount = disposition;
        redraw_screen_rows(0x10);
        goto failed;

    case 'r':
        write_message_line(parley_steal_attempt);
        if (random_below(100) <
            total_actor_effect(actor, 0x41e,
                               actor->statistics->combat_power) * 3) {
            if (target->inventory == 0)
                goto nothing_to_steal;

            selected = target->inventory;
            item_count = 0;
            while (selected != 0) {
                ++item_count;
                while ((selected->flags & 1) != 0)
                    selected = selected->next;
                selected = selected->next;
            }
            if (item_count != 0)
                index = random_below(item_count);

            selected = target->inventory;
            while (selected != 0) {
                if (item_count == index)
                    break;
                --item_count;
                while ((selected->flags & 1) != 0)
                    selected = selected->next;
                selected = selected->next;
            }
            unlink_actor_node(target, selected);
            selected->row = actor->row;
            selected->column = actor->column;
            insert_inventory_chain(actor, selected);
            write_message_line(parley_stole);
            if (random_below(20) >= 16)
                goto clamp_disposition;
decrement_disposition:
            disposition--;
clamp_disposition:
            disposition = disposition < 0 ? 0 : disposition;
            goto parley_menu;

nothing_to_steal:
            write_message_line(parley_nothing_to_steal);
            if (random_below(20) < 2) {
                write_message_line(parley_caught);
                disposition = 0;
                if (temper_record == 0)
                    goto create_hostile_record;
update_hostile_record:
                temper_record->amount = disposition;
make_hostile:
                target->target = actor;
                actor->action_count += actor_minimum_value(actor);
                redraw_screen_rows(0x10);
succeeded:
                return 1;
            }
            if (random_below(10) < 7) {
                write_message_line(parley_seen);
                goto decrement_disposition_twice;
            }
            goto parley_menu;
        }
        write_message_line(parley_failed);
        goto parley_menu;

    case 'g':
        if (actor->hands == 0 && actor->inventory == 0) {
            write_message_line(parley_nothing_to_give);
            goto parley_menu;
        }
        selected = notify_matching_items(actor, 0, 0);
        if (selected == 0) {
            write_message_line(parley_nothing_chosen);
            goto parley_menu;
        }
        if (actor->hands->primary == selected &&
            visit_action_nodes(actor->hands->primary->records,
                               0x3eb, actor) != 0)
            goto parley_menu;
        if (actor->hands->secondary == selected &&
            visit_action_nodes(actor->hands->secondary->records,
                               0x3eb, actor) != 0)
            goto parley_menu;

        if (actor->hands->primary != selected &&
            actor->hands->secondary != selected) {
            unlink_actor_node(actor, selected);
            selected->row = actor->row;
            selected->column = actor->column;
        }
        if (actor->hands->primary == selected) {
            actor->hands->primary = 0;
            if (actor->hands->secondary == selected)
                actor->hands->secondary = 0;
        }
        if (actor->hands->secondary == selected)
            actor->hands->secondary = 0;

        add_object_chain_to_cell(target->row, target->column, selected);
        ++disposition;
        disposition = disposition > 10 ? 10 : disposition;
        definition = definition_groups[selected->group] + selected->type;
        descriptor = definition->descriptors + selected->variant;
        item_value += descriptor->value;
        if ((record = find_record_by_key_8(
                 selected->records, 0x80)) != 0) {
            remove_actor_record(selected, (void far *)1);
decrement_disposition_twice:
            --disposition;
            --disposition;
            goto clamp_disposition;
        }
        record = selected->records;
        while (record != 0) {
            if ((record->flags & 0x8000) != 0)
                item_value += 500;
            record = record->next;
        }
        remove_actor_record(selected, (void far *)1);
        sufficient = 0;
        difference = (int)target->power - (int)actor->power;
        if (difference <= -7 ||
            item_value - (difference * 50 + 10) > 0)
            sufficient = 1;
        write_message_line(parley_thanks);
        if (sufficient == 0)
            goto parley_menu;
        if (target->owner != 0) {
            write_message_line(parley_master_thanks);
            goto parley_menu;
        }
        if (parley_spell_endowment(target, actor, difference) != 0)
            goto failed;
        if ((target->state_flags & 2) != 0)
            goto parley_ungrateful_message;
        write_message_line(parley_help);
        write_message_line(parley_join);
        target->owner = actor;
        target->target = 0;
        position_record = create_at_head_8(
            target, 0x58, 0, 1, 0x414, 0x94);
        record = create_word_record(0x59, 0, 0x190, 0x3fe, 0x76);
        insert_node_after(position_record, record);
        if (difference < -5)
            sufficient = 6000;
        else if (difference < -1)
            sufficient = 5000;
        else if (difference < 1)
            sufficient = 4000;
        else if (difference < 5)
            sufficient = 3000;
        else
            sufficient = 1000;
        create_event_record(0, target, 0, 0, position_record,
                            sufficient, 0x93, 0);
        goto parley_menu;

parley_ungrateful_message:
        write_message_line(parley_ungrateful);
        goto parley_menu;

    case 'w':
        write_message_line(parley_ignored);
        if (random_below(20) >= 3)
            goto parley_menu;
        write_message_line(parley_warning);
        goto decrement_disposition;

    case 'b':
        if (action_count < 8)
            goto parley_menu;
        write_message_line(parley_buy_what);
        selected = notify_matching_items(actor, 0, 0);
        if (selected == 0)
            goto parley_menu;
        if ((selected->flags & 4) == 0) {
            write_message_line(parley_not_stock);
            goto parley_menu;
        }
        definition = definition_groups[selected->group] + selected->type;
        descriptor = definition->descriptors + selected->variant;
        item_value = 0;
        if ((selected->flags & 2) != 0) {
            if (descriptor->value != 0) {
                item_value += descriptor->value * selected->quantity;
                record = selected->records;
                while (record != 0) {
                    if ((record->flags & 0x8000) != 0)
                        item_value += (record->amount / 3) * item_value;
                    record = record->next;
                }
            }
        } else {
            item_value += descriptor->value;
        }

show_buy_price:
        strcpy(message_buffer, parley_costs);
        strcat(message_buffer,
               itoa(item_value, number_buffer, 10));
        strcat(message_buffer, parley_pay);
        write_message_line(message_buffer);
        answer = read_key_code();
        if (answer == 'n') {
            key = total_actor_effect(actor, 0x462,
                                     actor->statistics->charisma);
            if (key > 12) {
                item_value -= ((key - 12) * item_value) / 12;
                strcpy(message_buffer, parley_friend_price);
                strcat(message_buffer,
                       itoa(item_value, number_buffer, 10));
                strcat(message_buffer, parley_pay);
                write_message_line(message_buffer);
                answer = read_key_code();
            }
        }
        if (answer != 'y')
            goto parley_menu;
        record = find_record_by_key_8(target->records, 0x84);
        if (record != 0) {
            if (record->amount - item_value < 0) {
                write_message_line(parley_not_enough_credit);
                goto parley_menu;
            }
            record->amount -= item_value;
            selected->flags &= 0xfffb;
            goto parley_menu;
        }
        write_message_line(parley_no_credit_yet);
        goto parley_menu;

    case 's':
        if (action_count < 8)
            goto parley_menu;
        write_message_line(parley_sell_what);
        selected = notify_matching_items(actor, 0, 0);
        if (selected == 0)
            goto parley_menu;
        definition = definition_groups[selected->group] + selected->type;
        descriptor = definition->descriptors + selected->variant;
        item_value = 0;
        if ((int)actor->power - 5 > selected->quantity ||
            (selected->flags & 2) != 0) {
            if (descriptor->value == 0)
                goto show_sell_price;
            item_value += descriptor->value + selected->quantity * 50;
            record = find_record_by_key_8(selected->records, 10);
            if (record != 0)
                item_value *= record->amount;
            record = selected->records;
            while (record != 0) {
                if ((record->flags & 0x8000) != 0) {
                    item_value *= 2;
                    goto show_sell_price;
                }
                record = record->next;
            }
        } else {
            item_value += descriptor->value;
            record = find_record_by_key_8(selected->records, 10);
            if (record != 0)
                item_value *= record->amount;
        }

show_sell_price:
        strcpy(message_buffer, parley_will_pay);
        strcat(message_buffer,
               itoa(item_value / 2 + 1, number_buffer, 10));
        strcat(message_buffer, parley_sell_prompt);
        write_message_line(message_buffer);
        answer = read_key_code();
        if (answer != 'y')
            goto parley_menu;
        if ((selected->flags & 4) != 0) {
            write_message_line(parley_own_stock);
            goto decrement_disposition;
        }
        record = find_record_by_key_8(target->records, 0x84);
        if (record == 0)
            record = create_at_head_8(target, 0x84, 0, 0, 0, 0);
        record->amount += item_value / 2 + 1;
        if (actor->hands->primary == selected)
            actor->hands->primary = 0;
        else if (actor->hands->secondary == selected)
            actor->hands->secondary = 0;
        else
            unlink_actor_node(actor, selected);
        selected->flags |= 4;
        place_map_object(actor->row, actor->column, selected);
        write_message_line(parley_business);
        goto parley_menu;

    case 'c':
        if (action_count < 8)
            goto parley_menu;
        record = find_record_by_key_8(target->records, 0x84);
        while (record != 0) {
            if (record->link_kind == 0)
                break;
            record = record->next;
            record = find_record_by_key_8(record, 0x84);
        }
        if (record != 0) {
            strcpy(message_buffer, parley_credit_prefix);
            strcat(message_buffer,
                   itoa(record->amount, number_buffer, 10));
            strcat(message_buffer, parley_credit_suffix);
            write_message_line(message_buffer);
        } else {
            write_message_line(parley_no_credit);
        }
        goto parley_menu;

    default:
        write_message_line(parley_option_error);
        goto parley_menu;
    }

failed:
    return 0;
}

int parley_spell_endowment(struct parley_actor far *teacher,
                           struct parley_actor far *student,
                           int difference)
{
    int far *spells;
    int far *scan;
    struct parley_item far *item;
    register int count;
    register int choice;

    if (difference < 0 || teacher->actor_subclass != 0)
        return 0;

    spells = 0;
    if ((teacher->actor_class == 6 || teacher->actor_class == 12 ||
         teacher->actor_class == 14 || teacher->actor_class == 15 ||
         teacher->actor_class == 20 || teacher->actor_class == 22 ||
         teacher->actor_class == 23) &&
        (student->actor_class == 6 || student->actor_class == 12 ||
         student->actor_class == 14 || student->actor_class == 15 ||
         student->actor_class == 20 || student->actor_class == 22 ||
         student->actor_class == 23))
        spells = divine_spells;

    if (spells == 0 &&
        (teacher->actor_class == 2 || teacher->actor_class == 3 ||
         teacher->actor_class == 7 || teacher->actor_class == 8 ||
         teacher->actor_class == 9 || teacher->actor_class == 20 ||
         teacher->actor_class == 21) &&
        (student->actor_class == 2 || student->actor_class == 3 ||
         student->actor_class == 7 || student->actor_class == 8 ||
         student->actor_class == 9 || student->actor_class == 20 ||
         student->actor_class == 21))
        spells = arcane_spells;

    if (spells == 0)
        return 0;

    scan = spells;
    count = 0;
    while (spell_definitions[*scan].level < teacher->power / 3 + 1 &&
           *scan != 255) {
        ++count;
        ++scan;
    }
    if (count == 0)
        return 0;

    choice = random_below(count);
    --choice;
    count = 0;
    while (count++ < choice)
        ++spells;

    item = student->inventory;
    if (item != 0)
        goto find_book;
    goto missing_book;
find_book:
    while (item != 0 &&
           definition_groups[item->group] + item->type !=
               &spellbook_definition &&
           item->variant != 0)
        item = item->next;
    if (item == 0) {
missing_book:
        write_message_line(no_spellbook);
        return 0;
    }

    while (item != 0 &&
           definition_groups[item->group] + item->type !=
               &spellbook_page_definition &&
           item->variant != 3)
        item = item->next;

    count = 1;
    while (item != 0 &&
           spell_definitions[*spells].level != count && count < 8) {
        ++count;
        item = item->next;
    }
    if (item == 0 || count > 7) {
        write_message_line(no_page);
        return 0;
    }

    if (find_record_by_key_8(item->records, *spells | 0x8000) != 0) {
        write_message_line(already_has_spell);
        return 0;
    }

    write_message_line(endowed_spell);
    strcpy(message_buffer, give_spell_prefix);
    strcat(message_buffer, spell_definitions[*spells].name);
    write_message_line(message_buffer);
    add_actor_record(item, *spells | 0x8000,
                     spell_definitions[*spells].word_000b,
                     spell_definitions[*spells].level, 0x417,
                     spell_definitions[*spells].word_000d);
    play_sound_effect(13);
    write_message_line(trainer_disappears);
    remove_parley_actor(teacher);
    return 1;
}

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#undef message_buffer
#undef display_constants
#undef special_field_lists
#undef special_actor_lists
#undef special_shared
#undef spell_definitions
#undef definition_groups
#undef spellbook_page_definition
#undef spellbook_definition
#endif
