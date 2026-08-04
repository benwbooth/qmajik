#include "gstate.h"
/* 'h' parley command (talk to a monster) recovered from MAJIK.EXE. */

/*
 * Effect/pool record hanging off a creature's or item's chain
 * (catalog section 1).  Kinds met here: 0x6d parley temper (magnitude
 * = disposition 0..10), 0x84 shop credit (magnitude = gold), 0x80 the
 * factory's inversion mark, 10 quantity; a kind with the top bit
 * (0x8000) set is an enchantment indexing the master variant table.
 */
struct parley_record {
    struct parley_record far *next;
    struct parley_record far *previous;
    unsigned int kind;              /* +0x08: record kind */
    int handler;                    /* +0x0a: handler-table index */
    int flags;                      /* +0x0c */
    int tag;                        /* +0x0e */
    int strength;                   /* +0x10 */
    int magnitude;                  /* +0x12: disposition / gold / bonus, per kind */
};

/* Item record (catalog section 6). */
struct parley_item {
    struct parley_item far *next;
    struct parley_item far *previous;
    int level;                      /* +0x08: the clamped level the factory fills */
    unsigned char quality;          /* +0x0a */
    unsigned char appearance;       /* +0x0b */
    unsigned char grade;            /* +0x0c */
    unsigned char row;              /* +0x0d: the square it lies on */
    unsigned char column;           /* +0x0e */
    unsigned char variant;          /* +0x0f: variant within the kind's descriptors */
    unsigned int flags;             /* +0x10: bit 1 fastened link, 2 identified,
                                       4 shop stock */
    unsigned char kind;             /* +0x12: kind within the class table */
    unsigned char class;            /* +0x13: which class table */
    struct parley_record far *effects; /* +0x14: the item's effect chain */
};

/* The first three of the sixteen equipment-slot pointers at
   creature+0x1c: the two hand slots and the next slot along. */
struct parley_hands {
    struct parley_item far *primary;    /* slot 0 */
    struct parley_item far *secondary;  /* slot 1 */
    struct parley_item far *third_slot; /* slot 2; unread here */
};

/* Stats-block view (catalog section 4): the base stats parley reads. */
struct parley_statistics {
    unsigned char stat_copy[6];     /* +0x00: working copies of the six base stats */
    unsigned char first_base_stat;  /* +0x06: stats_base[0] */
    unsigned char combat_power;     /* +0x07: stats_base[1]; sneak-attack and
                                       ripoff rolls (tag 0x41e) */
    unsigned char third_base_stat;  /* +0x08: stats_base[2] */
    unsigned char intelligence;     /* +0x09: stats_base[3]; 10+ lets a monster
                                       parley (tag 0x41b) */
    unsigned char fifth_base_stat;  /* +0x0a: stats_base[4] */
    unsigned char charisma;         /* +0x0b: stats_base[5]; haggling (tag 0x462) */
};

/* Partial view of a creature record (catalog section 3). */
struct parley_actor {
    struct parley_actor far *next;      /* +0x00: pool-record chain */
    struct parley_actor far *previous;  /* +0x04 */
    struct parley_record far *effects;  /* +0x08: the creature's effect chain */
    struct parley_actor far *owner;     /* +0x0c: the creature it serves; set on joining */
    struct parley_actor far *quarry;    /* +0x10: what it has fixed on */
    struct parley_statistics far *statistics; /* +0x14: the 28-byte stats block */
    struct parley_item far *inventory;  /* +0x18: carried-item list */
    struct parley_hands far *hands;     /* +0x1c: the equipment-slot block */
    void far *slots_spare;              /* +0x20: cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template; for the townsfolk
                                           kind the profession (0x11 = shopkeeper),
                                           and the spell lists key on it */
    unsigned char kind_index;           /* +0x27: creature-kind index (0 = townsfolk) */
    unsigned char level;                /* +0x28: prices and spell grants compare it */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f: chase-ladder rank; 8 always hunts
                                           and refuses parley */
    unsigned char modes;                /* +0x30: 0x01 = never notices (cleared when
                                           it turns hostile); 0x02 checked before
                                           joining (ungrateful when set) */
};

/* Item variant descriptor, 33 bytes (catalog section 7); parley reads
   only the base gold value. */
struct parley_descriptor {
    char descriptor_head[4];        /* leading fields the catalog leaves unnamed */
    int armour_count;               /* +0x04: armour dice count */
    int armour_faces;               /* +0x06 */
    int armour_base;                /* +0x08 */
    char detail_fields[6];          /* +0x0a: fields between the dice and the value */
    int value;                      /* +0x10: base gold value */
    unsigned char rank;             /* +0x12: entry rank */
    unsigned char grade;            /* +0x13 */
    unsigned char appearance;       /* +0x14 */
    void far *enchantments;         /* +0x15: enchantment list, or null */
    void far *properties;           /* +0x19: property list; a zero word ends it */
    unsigned int categories;        /* +0x1d: category bits */
    unsigned int descriptor_flags;  /* +0x1f: descriptor flag bits */
};

/* Item kind entry, 11 bytes (catalog section 7). */
struct parley_definition {
    char kind_head[5];                          /* leading kind-entry fields */
    struct parley_descriptor far *descriptors;  /* +0x05: the kind's variant descriptors */
    unsigned int rank_flags;                    /* +0x09: kind rank flags */
};

/*
 * Master variant-table entry, 33 bytes (0x4_CA50, catalog section 7),
 * viewed as a spell: its level names the spellbook page, and the
 * strength/handler words are copied into the granted spell record.
 */
struct parley_spell_definition {
    char entry_head[2];             /* +0x00: leading word */
    unsigned char level;            /* +0x02: spell level (1..7 = spellbook page) */
    char entry_detail;              /* +0x03 */
    unsigned char glyph;            /* +0x04: the entry's glyph */
    char far *name;                 /* +0x05: spell name */
    unsigned int expiry_flags;      /* +0x09: expiry flag word */
    int strength;                   /* +0x0b: strength word the grant copies */
    int handler;                    /* +0x0d: handler word the grant copies */
    char entry_tail[0x12];          /* +0x0f: on-lying/on-creature/expiry fields */
};

/* Grid entry, 8 bytes per map square (catalog section 9). */
struct parley_cell {
    unsigned int objects;           /* +0x00: indexes the floor lists (0x4_0ACA) */
    unsigned int actors;            /* +0x02: indexes the creature lists (0x4_0ACE) */
    unsigned int fields;            /* +0x04: indexes the record lists (0x4_0AD2) */
    unsigned int terrain;           /* +0x06: the position's kind word */
};

typedef struct parley_cell parley_map_row[50];

/* Game-state view (catalog section 11). */
struct parley_shared_state {
    char game_state_head[0x108];
    parley_map_row far *map;            /* +0x108: grid pointer (0x4_0678) */
    char view_and_event_state[0x37];    /* +0x10c: view corner, clock, event queue ... */
    struct parley_actor far *hero;      /* +0x143: the hero pointer (0x4_06B3) */
};

/*
 * View of the display setup block at 0x5_1940 (catalog section 12),
 * anchored below the video-class byte the code calls video_class.
 */
struct parley_display_constants {
    char display_setup_head[0x98b];     /* glyph remap, layer table, view frame ... */
    int step_across;                     /* +0x98b: pixel step across per square (0x5_22CB) */
    char message_metrics[0x10];         /* +0x98d: message x, char width, ring/inner colours */
    int text_color;                     /* +0x99d: text colour (0x5_22DD) */
    char more_colour_words[4];          /* +0x99f: second/step colour words */
    int step_down;                    /* +0x9a3: pixel step down per square/menu row (0x5_22E3) */
};

#ifdef QMAJIK_C284_TRANSLATION_UNIT
/* The spellbook's and the spellbook page's 11-byte kind entries inside
   the item factory data (nd003a = 0x4_0AE0). */
#define spellbook_definition \
    (*(struct parley_definition far *)(&nd003a + 16094U))
#define spellbook_page_definition \
    (*(struct parley_definition far *)(&nd003a + 16083U))
/* Per-class kind-table pointers (the class-tables region the catalog
   places at 0x4_4C67, section 7). */
#define definition_groups \
    ((struct parley_definition far * far *)(&nd003a + 16765U))
/* The master variant table (0x4_CA50), addressed off master_variant_table_end. */
#define spell_definitions \
    ((struct parley_spell_definition far *)(&master_variant_table_end - 4257U))
#define special_shared \
    (*(struct parley_shared_state far *)QMAJIK_GAME_DATA_BASE)
typedef struct parley_actor far * far *parley_actor_table;
typedef struct parley_record far * far *parley_field_table;
/* +4 / +8 are the creature and record list tables at 0x4_0ACE and
   0x4_0AD2 (catalog section 9). */
#define special_actor_lists \
    (*(parley_actor_table far *)(&floor_list_table + 4U))
#define special_field_lists \
    (*(parley_field_table far *)(&floor_list_table + 8U))
/* video_class is the video-class byte at 0x5_22B1 (catalog 12). */
#define display_constants \
    (*(struct parley_display_constants far *) \
         ((unsigned char far *)&video_class - 2417U))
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
extern void far *attach_item_effect();
extern int play_sound_effect();
extern int remove_parley_actor(struct parley_actor far *actor);
extern int pick_map_target(struct parley_actor far *actor,
                           int far *row, int far *column);
extern void far *prepend_effect_record();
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
extern int detach_and_free_effect(struct parley_actor far *actor,
                                     struct parley_record far *record);
extern int place_on_map(int row, int column,
                            struct parley_item far *item);
extern int add_object_chain_to_cell(int row, int column,
                                    struct parley_item far *item);
extern void far *remove_actor_record(struct parley_item far *item,
                                     void far *announce_source);
extern void far *make_record();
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

/* The 'h' (parley) command.  Picks an adjacent monster and checks it
   will talk: not self, within one square, temperaments compatible (a
   rank-8 target attacks instead), no kind-0x98 muffling field on the
   actor's square, and effective intelligence (tag 0x41b) at least 10.
   The target's kind-0x6d temper record carries its disposition (0..10
   into the mood table); below 2 the parley breaks off, at 0 the
   monster attacks.  The menu then loops: (a)ttack, (g)ive, (w)heedle,
   (r)ipoff, (i)nformation, plus (b)uy / (s)ell / (c)redit when the
   target is a shopkeeper (townsfolk variant 0x11) trading against its
   kind-0x84 credit record; disposition drifts with each choice.  A
   generous enough gift can recruit the monster: the kind-0x58/0x59
   follower records are attached and a kind-0x93 expiry event is
   scheduled, running longer the stronger the recruit compared to the
   giver.  Returns 1 when the attempt consumed the turn. */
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
    if ((actor->temperament == 0 && special_shared.hero->temperament > 5) ||
        (actor->temperament == 6 && special_shared.hero->temperament < 3) ||
        target->temperament == 8) {
        write_message_line(parley_refused);
        goto failed;
    }
    if (find_record_by_kind(
            special_field_lists[
                special_shared.map[actor->row][actor->column].fields],
            0x98) != 0) {
        write_message_line(parley_silence);
        goto failed;
    }

    if (target->kind_index == 0 && target->variant == 0x11)
        action_count = 8;
    else
        action_count = 5;

    if ((temper_record =
             find_record_by_kind(target->effects, 0x6d)) != 0)
        disposition = temper_record->magnitude;
    else
        disposition = 5;

    if (disposition < 2) {
        write_message_line(parley_angry);
        if (disposition == 0)
            target->quarry = actor;
        actor->stored_moves += pace_after_effects(actor);
        if (temper_record == 0)
            prepend_effect_record(target, 0x6d, 0, disposition, 0, 0);
        else
            temper_record->magnitude = disposition;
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
    moveto(display_constants.step_across,
           display_constants.step_down);
    sprintf(message_buffer, parley_title);
    draw_game_text(display_constants.text_color, message_buffer);
    play_sound_effect(0x10);
    show_splash_art(2);
    if (action_count > 5)
        write_message_line(parley_shopkeeper);

    index = 0;
    while (index < action_count) {
        moveto(
            display_constants.step_across,
            (index + 2) * display_constants.step_down +
                display_constants.step_down);
        sprintf(message_buffer, actions[index]);
        draw_game_text(display_constants.text_color, message_buffer);
        ++index;
    }

    strcpy(message_buffer, parley_mood_prefix);
    strcat(message_buffer, moods[disposition]);
    if (disposition < 2) {
        strcat(message_buffer, parley_breaks_off);
        if (disposition < 1) {
            target->modes &= 0xfe;
            set_record_state(target, 1);
            target->quarry = actor;
            strcat(message_buffer, parley_attacks);
        }
        if (temper_record == 0)
            prepend_effect_record(target, 0x6d, 0, disposition, 0, 0);
        write_message_line(message_buffer);
        write_message_line(parley_continue);
        read_and_echo_key();
        redraw_screen_rows(0x10);
    } else
        goto continue_parley;

spend_turn:
    actor->stored_moves += pace_after_effects(actor);
    goto succeeded;

continue_parley:
    strcat(message_buffer, parley_prompt);
    write_message_line(message_buffer);
    key = read_key_code();

    switch (key) {
    case 0x1b:
        redraw_screen_rows(0x10);
        actor->stored_moves += pace_after_effects(actor);
        record = find_record_by_kind(target->effects, 0x84);
        if (record == 0)
            goto succeeded;
        give_parley_change(actor, record->magnitude);
        write_message_line(parley_change);
        detach_and_free_effect(target, record);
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
                prepend_effect_record(target, 0x6d, 0, disposition, 0, 0);
                goto make_hostile;
            }
            goto update_hostile_record;
        }
        write_message_line(parley_free_attack);
        target->stored_moves += pace_after_effects(target);
        disposition = 1;
        if (temper_record == 0)
            prepend_effect_record(target, 0x6d, 0, disposition, 0, 0);
        else
            temper_record->magnitude = disposition;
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
                temper_record->magnitude = disposition;
make_hostile:
                target->quarry = actor;
                actor->stored_moves += pace_after_effects(actor);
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
            any_effect_handles(actor->hands->primary->effects,
                               0x3eb, actor) != 0)
            goto parley_menu;
        if (actor->hands->secondary == selected &&
            any_effect_handles(actor->hands->secondary->effects,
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
        definition = definition_groups[selected->class] + selected->kind;
        descriptor = definition->descriptors + selected->variant;
        item_value += descriptor->value;
        if ((record = find_record_by_kind(
                 selected->effects, 0x80)) != 0) {
            remove_actor_record(selected, (void far *)1);
decrement_disposition_twice:
            --disposition;
            --disposition;
            goto clamp_disposition;
        }
        record = selected->effects;
        while (record != 0) {
            if ((record->kind & 0x8000) != 0)
                item_value += 500;
            record = record->next;
        }
        remove_actor_record(selected, (void far *)1);
        sufficient = 0;
        difference = (int)target->level - (int)actor->level;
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
        if ((target->modes & 2) != 0)
            goto parley_ungrateful_message;
        write_message_line(parley_help);
        write_message_line(parley_join);
        target->owner = actor;
        target->quarry = 0;
        position_record = prepend_effect_record(
            target, 0x58, 0, 1, 0x414, 0x94);
        record = make_record(0x59, 0, 0x190, 0x3fe, 0x76);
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
        definition = definition_groups[selected->class] + selected->kind;
        descriptor = definition->descriptors + selected->variant;
        item_value = 0;
        if ((selected->flags & 2) != 0) {
            if (descriptor->value != 0) {
                item_value += descriptor->value * selected->level;
                record = selected->effects;
                while (record != 0) {
                    if ((record->kind & 0x8000) != 0)
                        item_value += (record->magnitude / 3) * item_value;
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
        record = find_record_by_kind(target->effects, 0x84);
        if (record != 0) {
            if (record->magnitude - item_value < 0) {
                write_message_line(parley_not_enough_credit);
                goto parley_menu;
            }
            record->magnitude -= item_value;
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
        definition = definition_groups[selected->class] + selected->kind;
        descriptor = definition->descriptors + selected->variant;
        item_value = 0;
        if ((int)actor->level - 5 > selected->level ||
            (selected->flags & 2) != 0) {
            if (descriptor->value == 0)
                goto show_sell_price;
            item_value += descriptor->value + selected->level * 50;
            record = find_record_by_kind(selected->effects, 10);
            if (record != 0)
                item_value *= record->magnitude;
            record = selected->effects;
            while (record != 0) {
                if ((record->kind & 0x8000) != 0) {
                    item_value *= 2;
                    goto show_sell_price;
                }
                record = record->next;
            }
        } else {
            item_value += descriptor->value;
            record = find_record_by_kind(selected->effects, 10);
            if (record != 0)
                item_value *= record->magnitude;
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
        record = find_record_by_kind(target->effects, 0x84);
        if (record == 0)
            record = prepend_effect_record(target, 0x84, 0, 0, 0, 0);
        record->magnitude += item_value / 2 + 1;
        if (actor->hands->primary == selected)
            actor->hands->primary = 0;
        else if (actor->hands->secondary == selected)
            actor->hands->secondary = 0;
        else
            unlink_actor_node(actor, selected);
        selected->flags |= 4;
        place_on_map(actor->row, actor->column, selected);
        write_message_line(parley_business);
        goto parley_menu;

    case 'c':
        if (action_count < 8)
            goto parley_menu;
        record = find_record_by_kind(target->effects, 0x84);
        while (record != 0) {
            if (record->handler == 0)
                break;
            record = record->next;
            record = find_record_by_kind(record, 0x84);
        }
        if (record != 0) {
            strcpy(message_buffer, parley_credit_prefix);
            strcat(message_buffer,
                   itoa(record->magnitude, number_buffer, 10));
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

/* A gift to a townsfolk spell-caster of at least the student's level
   may teach a spell.  Both professions (the variant byte) must sit in
   the same list, divine or arcane; the candidates are the listed
   spells below level/3+1 of the teacher, one picked at random.  The
   student must carry the spellbook and the page matching the spell's
   level, and must not already know it (kind = spell | 0x8000 on the
   page).  On success the spell record is added to the page with the
   master-table strength and handler words, and the teacher announces
   the gift and disappears. */
int parley_spell_endowment(struct parley_actor far *teacher,
                           struct parley_actor far *student,
                           int difference)
{
    int far *spells;
    int far *scan;
    struct parley_item far *item;
    register int count;
    register int choice;

    if (difference < 0 || teacher->kind_index != 0)
        return 0;

    spells = 0;
    if ((teacher->variant == 6 || teacher->variant == 12 ||
         teacher->variant == 14 || teacher->variant == 15 ||
         teacher->variant == 20 || teacher->variant == 22 ||
         teacher->variant == 23) &&
        (student->variant == 6 || student->variant == 12 ||
         student->variant == 14 || student->variant == 15 ||
         student->variant == 20 || student->variant == 22 ||
         student->variant == 23))
        spells = divine_spells;

    if (spells == 0 &&
        (teacher->variant == 2 || teacher->variant == 3 ||
         teacher->variant == 7 || teacher->variant == 8 ||
         teacher->variant == 9 || teacher->variant == 20 ||
         teacher->variant == 21) &&
        (student->variant == 2 || student->variant == 3 ||
         student->variant == 7 || student->variant == 8 ||
         student->variant == 9 || student->variant == 20 ||
         student->variant == 21))
        spells = arcane_spells;

    if (spells == 0)
        return 0;

    scan = spells;
    count = 0;
    while (spell_definitions[*scan].level < teacher->level / 3 + 1 &&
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
           definition_groups[item->class] + item->kind !=
               &spellbook_definition &&
           item->variant != 0)
        item = item->next;
    if (item == 0) {
missing_book:
        write_message_line(no_spellbook);
        return 0;
    }

    while (item != 0 &&
           definition_groups[item->class] + item->kind !=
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

    if (find_record_by_kind(item->effects, *spells | 0x8000) != 0) {
        write_message_line(already_has_spell);
        return 0;
    }

    write_message_line(endowed_spell);
    strcpy(message_buffer, give_spell_prefix);
    strcat(message_buffer, spell_definitions[*spells].name);
    write_message_line(message_buffer);
    attach_item_effect(item, *spells | 0x8000,
                     spell_definitions[*spells].strength,
                     spell_definitions[*spells].level, 0x417,
                     spell_definitions[*spells].handler);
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
