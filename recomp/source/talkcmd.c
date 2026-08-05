#include "items.h"
#include "gstate.h"
#include "legacyio.h"
/* Monster parley command. Recovered from MAJIK.EXE. */
/* 'h' parley command (talk to a monster) recovered from MAJIK.EXE. */

enum parley_layout_rule {
    PARLEY_KIND_PREFIX_BYTES = 5,
    PARLEY_GRID_TO_HERO_BYTES = 55,
    PARLEY_DISPLAY_PREFIX_BYTES = 2443,
    PARLEY_MESSAGE_METRICS_BYTES = 16,
    PARLEY_MORE_COLOUR_BYTES = 4,
    PARLEY_MOOD_COUNT = 11,
    PARLEY_STANDARD_ACTION_COUNT = 5,
    PARLEY_SHOP_ACTION_COUNT = 8,
    PARLEY_NUMBER_BUFFER_BYTES = 6,
    PARLEY_SPELL_LIST_ENTRIES = 47,
    PARLEY_SPELLBOOK_DEFINITION_OFFSET = 16094,
    PARLEY_SPELLBOOK_PAGE_OFFSET = 16083,
    PARLEY_CLASS_POINTER_TABLE_OFFSET = 16765,
    PARLEY_CREATURE_LIST_ANCHOR_DELTA = 4,
    PARLEY_FIELD_LIST_ANCHOR_DELTA = 8
};

typedef enum parley_disposition {
    PARLEY_DISPOSITION_HOSTILE = 0,
    PARLEY_DISPOSITION_FREE_ATTACK = 1,
    PARLEY_DISPOSITION_BREAKS_OFF = 2,
    PARLEY_DISPOSITION_NEUTRAL = 5,
    PARLEY_DISPOSITION_MAXIMUM = 10
} parley_disposition;

enum parley_rule {
    PARLEY_TOWNSFOLK_KIND = 0,
    PARLEY_MAXIMUM_DISTANCE = 1,
    PARLEY_LOW_TEMPERAMENT = 0,
    PARLEY_HIGH_TEMPERAMENT = 6,
    PARLEY_HERO_LOW_LIMIT = 3,
    PARLEY_HERO_HIGH_LIMIT = 5,
    PARLEY_ALWAYS_HOSTILE_TEMPERAMENT = 8,
    PARLEY_MINIMUM_INTELLIGENCE = 10,
    PARLEY_FIRST_OPTION_ROW = 2,
    PARLEY_SCREEN_ROW_COUNT = 16,
    PARLEY_SPLASH_COLOUR = 2,
    PARLEY_INFORMATION_ROLL_FACES = 20,
    PARLEY_INFORMATION_ROLL_UNDER = 10,
    PARLEY_ATTACK_STAT_LIMIT = 14,
    PARLEY_ATTACK_STAT_MULTIPLIER = 2,
    PARLEY_RIPOFF_STAT_MULTIPLIER = 3,
    PARLEY_STEAL_UNNOTICED_AT = 16,
    PARLEY_CAUGHT_ROLL_UNDER = 2,
    PARLEY_SEEN_ROLL_FACES = 10,
    PARLEY_SEEN_ROLL_UNDER = 7,
    PARLEY_GIFT_LEVEL_LIMIT = -7,
    PARLEY_GIFT_LEVEL_VALUE = 50,
    PARLEY_GIFT_BASE_VALUE = 10,
    PARLEY_FOLLOWER_EVENT_KIND = 147,
    PARLEY_FOLLOWER_BASE_MAGNITUDE = 400,
    PARLEY_WHEEDLE_ROLL_UNDER = 3,
    PARLEY_ENCHANTMENT_VALUE = 500,
    PARLEY_ENCHANTMENT_PRICE_DIVISOR = 3,
    PARLEY_UNKNOWN_ITEM_LEVEL_MARGIN = 5,
    PARLEY_SELL_PRICE_DIVISOR = 2,
    PARLEY_DECIMAL_RADIX = 10,
    PARLEY_TEACHER_LEVEL_DIVISOR = 3,
    PARLEY_FIRST_SPELL_LEVEL = 1,
    PARLEY_SPELL_LEVEL_END = 8,
    PARLEY_MAXIMUM_SPELL_LEVEL = 7,
    PARLEY_ESCAPE_KEY = 27
};

enum parley_recruitment_duration {
    PARLEY_MUCH_WEAKER_LEVEL_LIMIT = -5,
    PARLEY_WEAKER_LEVEL_LIMIT = -1,
    PARLEY_STRONGER_LEVEL_LIMIT = 1,
    PARLEY_MUCH_STRONGER_LEVEL_LIMIT = 5,
    PARLEY_MUCH_WEAKER_DURATION = 6000,
    PARLEY_WEAKER_DURATION = 5000,
    PARLEY_PEER_DURATION = 4000,
    PARLEY_STRONGER_DURATION = 3000,
    PARLEY_MUCH_STRONGER_DURATION = 1000
};

enum parley_profession_variant {
    PARLEY_ARCANE_CLASS_2 = 2,
    PARLEY_ARCANE_CLASS_3 = 3,
    PARLEY_DIVINE_CLASS_6 = 6,
    PARLEY_ARCANE_CLASS_7 = 7,
    PARLEY_ARCANE_CLASS_8 = 8,
    PARLEY_ARCANE_CLASS_9 = 9,
    PARLEY_DIVINE_CLASS_12 = 12,
    PARLEY_DIVINE_CLASS_14 = 14,
    PARLEY_DIVINE_CLASS_15 = 15,
    PARLEY_SHOPKEEPER_VARIANT = 17,
    PARLEY_SHARED_CLASS_20 = 20,
    PARLEY_ARCANE_CLASS_21 = 21,
    PARLEY_DIVINE_CLASS_22 = 22,
    PARLEY_DIVINE_CLASS_23 = 23
};

#define PARLEY_CLEAR_SHOP_STOCK_MASK 0xfffbU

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
/* The first three of the sixteen equipment-slot pointers at
   creature+0x1c: the two hand slots and the next slot along. */
struct parley_hands {
    qmajik_item far *primary;    /* slot 0 */
    qmajik_item far *secondary;  /* slot 1 */
    qmajik_item far *third_slot; /* slot 2; unread here */
};

/* Stats-block view (catalog section 4): the base stats parley reads. */
struct parley_statistics {
    unsigned char working_stats[QMAJIK_BASE_STAT_COUNT]; /* +0x00 */
    unsigned char base_strength;     /* +0x06 */
    unsigned char base_agility;      /* +0x07: attack and ripoff rolls */
    unsigned char base_constitution; /* +0x08 */
    unsigned char base_intelligence; /* +0x09: parley eligibility */
    unsigned char base_wisdom;       /* +0x0a */
    unsigned char base_charisma;     /* +0x0b: haggling */
};

/* Partial view of a creature record (catalog section 3). */
struct parley_actor {
    struct parley_actor far *next;      /* +0x00: pool-record chain */
    struct parley_actor far *previous;  /* +0x04 */
    struct parley_record far *effects;  /* +0x08: the creature's effect chain */
    struct parley_actor far *leader;    /* +0x0c: the creature it serves */
    struct parley_actor far *quarry;    /* +0x10: what it has fixed on */
    struct parley_statistics far *stats; /* +0x14: the 28-byte stats block */
    qmajik_item far *inventory;  /* +0x18: carried-item list */
    struct parley_hands far *equipment; /* +0x1c: equipment-slot block */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS]; /* +0x20 */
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
/* Item kind entry, 11 bytes (catalog section 7). */
/*
 * Master variant-table entry, 33 bytes (0x4_CA50, catalog section 7),
 * viewed as a spell: its level names the spellbook page, and the
 * strength/handler words are copied into the granted spell record.
 */
struct parley_spell_definition {
    char entry_head[QMAJIK_MASTER_HEADER_BYTES]; /* +0x00: leading word */
    unsigned char level;            /* +0x02: spell level (1..7 = spellbook page) */
    char entry_detail;              /* +0x03 */
    unsigned char glyph;            /* +0x04: the entry's glyph */
    char far *name;                 /* +0x05: spell name */
    unsigned int expiry_flags;      /* +0x09: expiry flag word */
    int strength;                   /* +0x0b: strength word the grant copies */
    int handler;                    /* +0x0d: handler word the grant copies */
    char entry_tail[QMAJIK_MASTER_DISPATCH_BYTES]; /* +0x0f: dispatch fields */
};

/* Grid entry, 8 bytes per map square (catalog section 9). */
typedef qmajik_index_cell parley_map_row[QMAJIK_MAP_COLUMNS];

/* Game-state view (catalog section 11). */
struct parley_shared_state {
    char game_state_head[QMAJIK_GRID_POINTER_OFFSET];
    parley_map_row far *map;            /* +0x108: grid pointer (0x4_0678) */
    char view_and_event_state[PARLEY_GRID_TO_HERO_BYTES]; /* +0x10c */
    struct parley_actor far *hero;      /* +0x143: the hero pointer (0x4_06B3) */
};

/*
 * View of the display setup block at 0x5_1940 (catalog section 12),
 * anchored below the video-class byte the code calls video_class.
 */
struct parley_display_constants {
    char display_setup_head[PARLEY_DISPLAY_PREFIX_BYTES]; /* glyphs and view frame */
    int step_across;                     /* +0x98b: pixel step across per square (0x5_22CB) */
    char message_metrics[PARLEY_MESSAGE_METRICS_BYTES]; /* message layout and colours */
    int text_colour;                    /* +0x99d: text colour (0x5_22DD) */
    char more_colour_words[PARLEY_MORE_COLOUR_BYTES]; /* second/step colours */
    int step_down;                    /* +0x9a3: pixel step down per square/menu row (0x5_22E3) */
};

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
/* The spellbook's and the spellbook page's 11-byte kind entries inside
   the item factory data (item_definition_data = 0x4_0AE0). */
#define spellbook_definition \
    (*(qmajik_item_kind far *) \
        (&item_definition_data + PARLEY_SPELLBOOK_DEFINITION_OFFSET))
#define spellbook_page_definition \
    (*(qmajik_item_kind far *) \
        (&item_definition_data + PARLEY_SPELLBOOK_PAGE_OFFSET))
/* Per-class kind-table pointers (the class-tables region the catalog
   places at 0x4_4C67, section 7). */
#define definition_groups \
    ((qmajik_item_kind far * far *) \
        (&item_definition_data + PARLEY_CLASS_POINTER_TABLE_OFFSET))
/* The master variant table (0x4_CA50), addressed off master_variant_table_end. */
#define spell_definitions \
    ((struct parley_spell_definition far *) \
        (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define parley_world \
    (*(struct parley_shared_state far *)QMAJIK_GAME_DATA_BASE)
typedef struct parley_actor far * far *parley_actor_table;
typedef struct parley_record far * far *parley_field_table;
/* +4 / +8 are the creature and record list tables at 0x4_0ACE and
   0x4_0AD2 (catalog section 9). */
#define parley_actor_lists \
    (*(parley_actor_table far *) \
        (&floor_list_table + PARLEY_CREATURE_LIST_ANCHOR_DELTA))
#define parley_field_lists \
    (*(parley_field_table far *) \
        (&floor_list_table + PARLEY_FIELD_LIST_ANCHOR_DELTA))
/* video_class is the video-class byte at 0x5_22B1 (catalog 12). */
#define display_constants \
    (*(struct parley_display_constants far *) \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define message_buffer ((char far *)shared_message_buffer)
#else
extern qmajik_item_kind far spellbook_definition;
extern qmajik_item_kind far spellbook_page_definition;
extern qmajik_item_kind far * far definition_groups[];
extern struct parley_spell_definition far spell_definitions[];
extern struct parley_shared_state parley_world;
extern struct parley_actor far * far *parley_actor_lists;
extern struct parley_record far * far *parley_field_lists;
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
extern int draw_game_text(int color, char far *message);
extern int show_splash_art(int color);
extern unsigned int read_key_code(void);
extern int read_and_echo_key(void);
extern char far *show_random_rumor(void);
extern int give_parley_change(struct parley_actor far *actor, int amount);
extern int detach_and_free_effect(struct parley_actor far *actor,
                                     struct parley_record far *record);
extern int place_on_map(int row, int column,
                            qmajik_item far *item);
extern int add_object_chain_to_cell(int row, int column,
                                    qmajik_item far *item);
extern void far *remove_actor_record(qmajik_item far *item,
                                     void far *announce_source);
extern void far *make_record();
extern int insert_node_after();
extern int create_event_record(
    int zero, struct parley_actor far *actor, int second_zero,
    int third_zero, struct parley_record far *record, int duration,
    int selector, int final_zero);
extern char far *itoa(int number, char far *text, int radix);

#ifdef QMAJIK_NAVIGATION_SHARED_DATA
/* These declarations reproduce the serialized C2844 DATA contribution.
   Each width is the matching literal below including its terminating NUL;
   the spell arrays are recovered ordered ID payloads, not control-flow
   constants. */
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
int divine_spells[PARLEY_SPELL_LIST_ENTRIES];
int arcane_spells[PARLEY_SPELL_LIST_ENTRIES];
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
                           int level_difference);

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
int parley_with_monster(struct parley_actor far *actor)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    struct parley_actor far *target;
    struct parley_record far *disposition_effect;
    struct parley_record far *follower_position_effect;
    struct parley_record far *current_effect;
    qmajik_item far *selected_item;
    int level_difference;
    int gift_result;
    int selection_index;
    int input_or_charisma;
    int item_count;
    int available_action_count;
    int purchase_answer;
    int rumor_already_given;
    qmajik_item_kind far *item_definition;
    qmajik_item_variant far *item_descriptor;
    char number_buffer[PARLEY_NUMBER_BUFFER_BYTES];
    char far *moods[PARLEY_MOOD_COUNT] = {
        parley_mood_prepared, parley_mood_angry, parley_mood_peeved,
        parley_mood_unhappy, parley_mood_irritated,
        parley_mood_noncommittal, parley_mood_more_pleased,
        parley_mood_optimistic, parley_mood_friendlier,
        parley_mood_cooperative, parley_mood_beneficiant
    };
    char far *actions[PARLEY_SHOP_ACTION_COUNT] = {
        parley_option_attack, parley_option_give, parley_option_wheedle,
        parley_option_ripoff, parley_option_information,
        parley_option_buy, parley_option_sell, parley_option_credit
    };
    /* Turbo C narrows this enum type and changes the recovered stack frame,
       so the runtime value keeps its original int representation. */
    register int disposition;
    register int item_value;

    row_pointer = &row;
    column_pointer = &column;
    rumor_already_given = 0;
    write_message_line(parley_select);
    pick_map_target(actor, row_pointer, column_pointer);
    target = parley_actor_lists[
        parley_world.map[*row_pointer][*column_pointer].creature];
    if (target == 0) {
        write_message_line(parley_no_monster);
        goto failed;
    }
    if (target == actor) {
        write_message_line(parley_self);
        goto failed;
    }
    if ((int)target->row - (int)actor->row > PARLEY_MAXIMUM_DISTANCE ||
        (int)target->column - (int)actor->column >
            PARLEY_MAXIMUM_DISTANCE) {
        write_message_line(parley_too_far);
        goto failed;
    }
    if ((actor->temperament == PARLEY_LOW_TEMPERAMENT &&
         parley_world.hero->temperament > PARLEY_HERO_HIGH_LIMIT) ||
        (actor->temperament == PARLEY_HIGH_TEMPERAMENT &&
         parley_world.hero->temperament < PARLEY_HERO_LOW_LIMIT) ||
        target->temperament == PARLEY_ALWAYS_HOSTILE_TEMPERAMENT) {
        write_message_line(parley_refused);
        goto failed;
    }
    if (find_record_by_kind(
            parley_field_lists[
                parley_world.map[actor->row][actor->column].record_list],
            QMAJIK_EFFECT_SILENCING_FIELD) != 0) {
        write_message_line(parley_silence);
        goto failed;
    }

    if (target->kind_index == 0 &&
        target->variant == PARLEY_SHOPKEEPER_VARIANT)
        available_action_count = PARLEY_SHOP_ACTION_COUNT;
    else
        available_action_count = PARLEY_STANDARD_ACTION_COUNT;

    if ((disposition_effect =
             find_record_by_kind(target->effects,
                                 QMAJIK_EFFECT_PARLEY_TEMPER)) != 0)
        disposition = disposition_effect->magnitude;
    else
        disposition = PARLEY_DISPOSITION_NEUTRAL;

    if (disposition < PARLEY_DISPOSITION_BREAKS_OFF) {
        write_message_line(parley_angry);
        if (disposition == PARLEY_DISPOSITION_HOSTILE)
            target->quarry = actor;
        actor->stored_moves += pace_after_effects(actor);
        if (disposition_effect == 0)
            prepend_effect_record(target, QMAJIK_EFFECT_PARLEY_TEMPER,
                                  0, disposition, 0, 0);
        else
            disposition_effect->magnitude = disposition;
        goto succeeded;
    }

    if (total_actor_effect(target, QMAJIK_TAG_INTELLIGENCE,
                           target->stats->base_intelligence) <
            PARLEY_MINIMUM_INTELLIGENCE) {
        write_message_line(parley_too_dumb);
        goto spend_turn;
    }

    write_message_line(parley_success);
    copy_visible_terrain(PARLEY_SCREEN_ROW_COUNT);

    item_value = 0;
parley_menu:
    clear_screen_rows(PARLEY_SCREEN_ROW_COUNT);
    moveto(display_constants.step_across,
           display_constants.step_down);
    sprintf(message_buffer, parley_title);
    draw_game_text(display_constants.text_colour, message_buffer);
    play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
    show_splash_art(PARLEY_SPLASH_COLOUR);
    if (available_action_count > PARLEY_STANDARD_ACTION_COUNT)
        write_message_line(parley_shopkeeper);

    selection_index = 0;
    while (selection_index < available_action_count) {
        moveto(
            display_constants.step_across,
            (selection_index + PARLEY_FIRST_OPTION_ROW) *
                display_constants.step_down +
                display_constants.step_down);
        sprintf(message_buffer, actions[selection_index]);
        draw_game_text(display_constants.text_colour, message_buffer);
        ++selection_index;
    }

    strcpy(message_buffer, parley_mood_prefix);
    strcat(message_buffer, moods[disposition]);
    if (disposition < PARLEY_DISPOSITION_BREAKS_OFF) {
        strcat(message_buffer, parley_breaks_off);
        if (disposition < PARLEY_DISPOSITION_FREE_ATTACK) {
            target->modes &= QMAJIK_CREATURE_CAN_NOTICE_MASK;
            set_record_state(target, QMAJIK_CREATURE_HUNTING);
            target->quarry = actor;
            strcat(message_buffer, parley_attacks);
        }
        if (disposition_effect == 0)
            prepend_effect_record(target, QMAJIK_EFFECT_PARLEY_TEMPER,
                                  0, disposition, 0, 0);
        write_message_line(message_buffer);
        write_message_line(parley_continue);
        read_and_echo_key();
        redraw_screen_rows(PARLEY_SCREEN_ROW_COUNT);
    } else
        goto continue_parley;

spend_turn:
    actor->stored_moves += pace_after_effects(actor);
    goto succeeded;

continue_parley:
    strcat(message_buffer, parley_prompt);
    write_message_line(message_buffer);
    input_or_charisma = read_key_code();

    switch (input_or_charisma) {
    case PARLEY_ESCAPE_KEY:
        redraw_screen_rows(PARLEY_SCREEN_ROW_COUNT);
        actor->stored_moves += pace_after_effects(actor);
        current_effect = find_record_by_kind(target->effects,
                                             QMAJIK_EFFECT_SHOP_CREDIT);
        if (current_effect == 0)
            goto succeeded;
        give_parley_change(actor, current_effect->magnitude);
        write_message_line(parley_change);
        detach_and_free_effect(target, current_effect);
        goto succeeded;

    case 'i':
        if (random_below(PARLEY_INFORMATION_ROLL_FACES) <
                PARLEY_INFORMATION_ROLL_UNDER &&
            rumor_already_given == 0) {
            write_message_line(show_random_rumor());
            rumor_already_given = 1;
        } else {
            write_message_line(parley_information_refused);
        }
        goto parley_menu;

    case 'a':
        if (target->stats->base_agility > PARLEY_ATTACK_STAT_LIMIT ||
            random_below(QMAJIK_PERCENT_ROLL_FACES) <
                (int)target->stats->base_agility *
                    PARLEY_ATTACK_STAT_MULTIPLIER) {
            write_message_line(parley_attack_failed);
            disposition = 0;
            if (disposition_effect == 0) {
create_hostile_record:
                prepend_effect_record(target, QMAJIK_EFFECT_PARLEY_TEMPER,
                                      0, disposition, 0, 0);
                goto make_hostile;
            }
            goto update_hostile_record;
        }
        write_message_line(parley_free_attack);
        target->stored_moves += pace_after_effects(target);
        disposition = PARLEY_DISPOSITION_FREE_ATTACK;
        if (disposition_effect == 0)
            prepend_effect_record(target, QMAJIK_EFFECT_PARLEY_TEMPER,
                                  0, disposition, 0, 0);
        else
            disposition_effect->magnitude = disposition;
        redraw_screen_rows(PARLEY_SCREEN_ROW_COUNT);
        goto failed;

    case 'r':
        write_message_line(parley_steal_attempt);
        if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
            total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                               actor->stats->base_agility) *
                PARLEY_RIPOFF_STAT_MULTIPLIER) {
            if (target->inventory == 0)
                goto nothing_to_steal;

            selected_item = target->inventory;
            item_count = 0;
            while (selected_item != 0) {
                ++item_count;
                while ((selected_item->flags & QMAJIK_ITEM_CHAINED) != 0)
                    selected_item = selected_item->next;
                selected_item = selected_item->next;
            }
            if (item_count != 0)
                selection_index = random_below(item_count);

            selected_item = target->inventory;
            while (selected_item != 0) {
                if (item_count == selection_index)
                    break;
                --item_count;
                while ((selected_item->flags & QMAJIK_ITEM_CHAINED) != 0)
                    selected_item = selected_item->next;
                selected_item = selected_item->next;
            }
            unlink_actor_node(target, selected_item);
            selected_item->row = actor->row;
            selected_item->column = actor->column;
            insert_inventory_chain(actor, selected_item);
            write_message_line(parley_stole);
            if (random_below(PARLEY_INFORMATION_ROLL_FACES) >=
                    PARLEY_STEAL_UNNOTICED_AT)
                goto clamp_disposition;
decrement_disposition:
            disposition--;
clamp_disposition:
            disposition = disposition < 0 ? 0 : disposition;
            goto parley_menu;

nothing_to_steal:
            write_message_line(parley_nothing_to_steal);
            if (random_below(PARLEY_INFORMATION_ROLL_FACES) <
                    PARLEY_CAUGHT_ROLL_UNDER) {
                write_message_line(parley_caught);
                disposition = 0;
                if (disposition_effect == 0)
                    goto create_hostile_record;
update_hostile_record:
                disposition_effect->magnitude = disposition;
make_hostile:
                target->quarry = actor;
                actor->stored_moves += pace_after_effects(actor);
                redraw_screen_rows(PARLEY_SCREEN_ROW_COUNT);
succeeded:
                return 1;
            }
            if (random_below(PARLEY_SEEN_ROLL_FACES) <
                    PARLEY_SEEN_ROLL_UNDER) {
                write_message_line(parley_seen);
                goto decrement_disposition_twice;
            }
            goto parley_menu;
        }
        write_message_line(parley_failed);
        goto parley_menu;

    case 'g':
        if (actor->equipment == 0 && actor->inventory == 0) {
            write_message_line(parley_nothing_to_give);
            goto parley_menu;
        }
        selected_item = notify_matching_items(actor, 0, 0);
        if (selected_item == 0) {
            write_message_line(parley_nothing_chosen);
            goto parley_menu;
        }
        if (actor->equipment->primary == selected_item &&
            any_effect_handles(actor->equipment->primary->effects,
                               QMAJIK_TAG_FASTENED_ITEM, actor) != 0)
            goto parley_menu;
        if (actor->equipment->secondary == selected_item &&
            any_effect_handles(actor->equipment->secondary->effects,
                               QMAJIK_TAG_FASTENED_ITEM, actor) != 0)
            goto parley_menu;

        if (actor->equipment->primary != selected_item &&
            actor->equipment->secondary != selected_item) {
            unlink_actor_node(actor, selected_item);
            selected_item->row = actor->row;
            selected_item->column = actor->column;
        }
        if (actor->equipment->primary == selected_item) {
            actor->equipment->primary = 0;
            if (actor->equipment->secondary == selected_item)
                actor->equipment->secondary = 0;
        }
        if (actor->equipment->secondary == selected_item)
            actor->equipment->secondary = 0;

        add_object_chain_to_cell(target->row, target->column, selected_item);
        ++disposition;
        disposition = disposition > PARLEY_DISPOSITION_MAXIMUM ?
                      PARLEY_DISPOSITION_MAXIMUM : disposition;
        item_definition = definition_groups[selected_item->item_class] + selected_item->kind;
        item_descriptor = item_definition->variants + selected_item->variant;
        item_value += item_descriptor->base_value;
        if ((current_effect = find_record_by_kind(
                 selected_item->effects,
                 QMAJIK_EFFECT_CURSE_INVERSION)) != 0) {
            remove_actor_record(selected_item, (void far *)1);
decrement_disposition_twice:
            --disposition;
            --disposition;
            goto clamp_disposition;
        }
        current_effect = selected_item->effects;
        while (current_effect != 0) {
            if ((current_effect->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
                item_value += PARLEY_ENCHANTMENT_VALUE;
            current_effect = current_effect->next;
        }
        remove_actor_record(selected_item, (void far *)1);
        gift_result = 0;
        level_difference = (int)target->level - (int)actor->level;
        if (level_difference <= PARLEY_GIFT_LEVEL_LIMIT ||
            item_value -
                (level_difference * PARLEY_GIFT_LEVEL_VALUE +
                 PARLEY_GIFT_BASE_VALUE) > 0)
            gift_result = 1;
        write_message_line(parley_thanks);
        if (gift_result == 0)
            goto parley_menu;
        if (target->leader != 0) {
            write_message_line(parley_master_thanks);
            goto parley_menu;
        }
        if (parley_spell_endowment(target, actor, level_difference) != 0)
            goto failed;
        if ((target->modes & QMAJIK_CREATURE_REJECTS_RECRUITING) != 0)
            goto parley_ungrateful_message;
        write_message_line(parley_help);
        write_message_line(parley_join);
        target->leader = actor;
        target->quarry = 0;
        follower_position_effect = prepend_effect_record(
            target, QMAJIK_EFFECT_FOLLOWER_POSITION, 0, 1,
            QMAJIK_TAG_ACTION_PHASE,
            QMAJIK_HANDLER_FOLLOWER_POSITION);
        current_effect = make_record(
            QMAJIK_EFFECT_FOLLOWER_DURATION, 0,
            PARLEY_FOLLOWER_BASE_MAGNITUDE,
            QMAJIK_TAG_PRE_ACTION_PHASE,
            QMAJIK_HANDLER_FOLLOWER_DURATION);
        insert_node_after(follower_position_effect, current_effect);
        if (level_difference < PARLEY_MUCH_WEAKER_LEVEL_LIMIT)
            gift_result = PARLEY_MUCH_WEAKER_DURATION;
        else if (level_difference < PARLEY_WEAKER_LEVEL_LIMIT)
            gift_result = PARLEY_WEAKER_DURATION;
        else if (level_difference < PARLEY_STRONGER_LEVEL_LIMIT)
            gift_result = PARLEY_PEER_DURATION;
        else if (level_difference < PARLEY_MUCH_STRONGER_LEVEL_LIMIT)
            gift_result = PARLEY_STRONGER_DURATION;
        else
            gift_result = PARLEY_MUCH_STRONGER_DURATION;
        create_event_record(0, target, 0, 0, follower_position_effect,
                            gift_result, PARLEY_FOLLOWER_EVENT_KIND, 0);
        goto parley_menu;

parley_ungrateful_message:
        write_message_line(parley_ungrateful);
        goto parley_menu;

    case 'w':
        write_message_line(parley_ignored);
        if (random_below(PARLEY_INFORMATION_ROLL_FACES) >=
                PARLEY_WHEEDLE_ROLL_UNDER)
            goto parley_menu;
        write_message_line(parley_warning);
        goto decrement_disposition;

    case 'b':
        if (available_action_count < PARLEY_SHOP_ACTION_COUNT)
            goto parley_menu;
        write_message_line(parley_buy_what);
        selected_item = notify_matching_items(actor, 0, 0);
        if (selected_item == 0)
            goto parley_menu;
        if ((selected_item->flags & QMAJIK_ITEM_SHOP_STOCK) == 0) {
            write_message_line(parley_not_stock);
            goto parley_menu;
        }
        item_definition = definition_groups[selected_item->item_class] + selected_item->kind;
        item_descriptor = item_definition->variants + selected_item->variant;
        item_value = 0;
        if ((selected_item->flags & QMAJIK_ITEM_IDENTIFIED) != 0) {
            if (item_descriptor->base_value != 0) {
                item_value += item_descriptor->base_value * selected_item->level;
                current_effect = selected_item->effects;
                while (current_effect != 0) {
                    if ((current_effect->kind &
                         QMAJIK_MASTER_VARIANT_MARK) != 0)
                        item_value +=
                            (current_effect->magnitude /
                             PARLEY_ENCHANTMENT_PRICE_DIVISOR) * item_value;
                    current_effect = current_effect->next;
                }
            }
        } else {
            item_value += item_descriptor->base_value;
        }

show_buy_price:
        strcpy(message_buffer, parley_costs);
        strcat(message_buffer,
               itoa(item_value, number_buffer, PARLEY_DECIMAL_RADIX));
        strcat(message_buffer, parley_pay);
        write_message_line(message_buffer);
        purchase_answer = read_key_code();
        if (purchase_answer == 'n') {
            input_or_charisma =
                total_actor_effect(actor, QMAJIK_TAG_CHARISMA,
                                   actor->stats->base_charisma);
            if (input_or_charisma > QMAJIK_AVERAGE_CHARISMA) {
                item_value -=
                    ((input_or_charisma - QMAJIK_AVERAGE_CHARISMA) *
                     item_value) / QMAJIK_CHARISMA_PRICE_DIVISOR;
                strcpy(message_buffer, parley_friend_price);
                strcat(message_buffer,
                       itoa(item_value, number_buffer,
                            PARLEY_DECIMAL_RADIX));
                strcat(message_buffer, parley_pay);
                write_message_line(message_buffer);
                purchase_answer = read_key_code();
            }
        }
        if (purchase_answer != 'y')
            goto parley_menu;
        current_effect = find_record_by_kind(target->effects,
                                             QMAJIK_EFFECT_SHOP_CREDIT);
        if (current_effect != 0) {
            if (current_effect->magnitude - item_value < 0) {
                write_message_line(parley_not_enough_credit);
                goto parley_menu;
            }
            current_effect->magnitude -= item_value;
            selected_item->flags &= PARLEY_CLEAR_SHOP_STOCK_MASK;
            goto parley_menu;
        }
        write_message_line(parley_no_credit_yet);
        goto parley_menu;

    case 's':
        if (available_action_count < PARLEY_SHOP_ACTION_COUNT)
            goto parley_menu;
        write_message_line(parley_sell_what);
        selected_item = notify_matching_items(actor, 0, 0);
        if (selected_item == 0)
            goto parley_menu;
        item_definition = definition_groups[selected_item->item_class] + selected_item->kind;
        item_descriptor = item_definition->variants + selected_item->variant;
        item_value = 0;
        if ((int)actor->level - PARLEY_UNKNOWN_ITEM_LEVEL_MARGIN >
                selected_item->level ||
            (selected_item->flags & QMAJIK_ITEM_IDENTIFIED) != 0) {
            if (item_descriptor->base_value == 0)
                goto show_sell_price;
            item_value += item_descriptor->base_value +
                          selected_item->level * PARLEY_GIFT_LEVEL_VALUE;
            current_effect = find_record_by_kind(
                selected_item->effects, QMAJIK_EFFECT_QUANTITY);
            if (current_effect != 0)
                item_value *= current_effect->magnitude;
            current_effect = selected_item->effects;
            while (current_effect != 0) {
                if ((current_effect->kind &
                     QMAJIK_MASTER_VARIANT_MARK) != 0) {
                    item_value *= PARLEY_SELL_PRICE_DIVISOR;
                    goto show_sell_price;
                }
                current_effect = current_effect->next;
            }
        } else {
            item_value += item_descriptor->base_value;
            current_effect = find_record_by_kind(
                selected_item->effects, QMAJIK_EFFECT_QUANTITY);
            if (current_effect != 0)
                item_value *= current_effect->magnitude;
        }

show_sell_price:
        strcpy(message_buffer, parley_will_pay);
        strcat(message_buffer,
               itoa(item_value / PARLEY_SELL_PRICE_DIVISOR + 1,
                    number_buffer, PARLEY_DECIMAL_RADIX));
        strcat(message_buffer, parley_sell_prompt);
        write_message_line(message_buffer);
        purchase_answer = read_key_code();
        if (purchase_answer != 'y')
            goto parley_menu;
        if ((selected_item->flags & QMAJIK_ITEM_SHOP_STOCK) != 0) {
            write_message_line(parley_own_stock);
            goto decrement_disposition;
        }
        current_effect = find_record_by_kind(target->effects,
                                             QMAJIK_EFFECT_SHOP_CREDIT);
        if (current_effect == 0)
            current_effect = prepend_effect_record(
                target, QMAJIK_EFFECT_SHOP_CREDIT, 0, 0, 0, 0);
        current_effect->magnitude +=
            item_value / PARLEY_SELL_PRICE_DIVISOR + 1;
        if (actor->equipment->primary == selected_item)
            actor->equipment->primary = 0;
        else if (actor->equipment->secondary == selected_item)
            actor->equipment->secondary = 0;
        else
            unlink_actor_node(actor, selected_item);
        selected_item->flags |= QMAJIK_ITEM_SHOP_STOCK;
        place_on_map(actor->row, actor->column, selected_item);
        write_message_line(parley_business);
        goto parley_menu;

    case 'c':
        if (available_action_count < PARLEY_SHOP_ACTION_COUNT)
            goto parley_menu;
        current_effect = find_record_by_kind(target->effects,
                                             QMAJIK_EFFECT_SHOP_CREDIT);
        while (current_effect != 0) {
            if (current_effect->handler == QMAJIK_HANDLER_NONE)
                break;
            current_effect = current_effect->next;
            current_effect = find_record_by_kind(
                current_effect, QMAJIK_EFFECT_SHOP_CREDIT);
        }
        if (current_effect != 0) {
            strcpy(message_buffer, parley_credit_prefix);
            strcat(message_buffer,
                   itoa(current_effect->magnitude, number_buffer,
                        PARLEY_DECIMAL_RADIX));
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
                           int level_difference)
{
    int far *eligible_spells;
    int far *spell_limit;
    qmajik_item far *book_or_page;
    register int count_or_level;
    register int chosen_index;

    if (level_difference < 0 ||
        teacher->kind_index != PARLEY_TOWNSFOLK_KIND)
        return 0;

    eligible_spells = 0;
    if ((teacher->variant == PARLEY_DIVINE_CLASS_6 ||
         teacher->variant == PARLEY_DIVINE_CLASS_12 ||
         teacher->variant == PARLEY_DIVINE_CLASS_14 ||
         teacher->variant == PARLEY_DIVINE_CLASS_15 ||
         teacher->variant == PARLEY_SHARED_CLASS_20 ||
         teacher->variant == PARLEY_DIVINE_CLASS_22 ||
         teacher->variant == PARLEY_DIVINE_CLASS_23) &&
        (student->variant == PARLEY_DIVINE_CLASS_6 ||
         student->variant == PARLEY_DIVINE_CLASS_12 ||
         student->variant == PARLEY_DIVINE_CLASS_14 ||
         student->variant == PARLEY_DIVINE_CLASS_15 ||
         student->variant == PARLEY_SHARED_CLASS_20 ||
         student->variant == PARLEY_DIVINE_CLASS_22 ||
         student->variant == PARLEY_DIVINE_CLASS_23))
        eligible_spells = divine_spells;

    if (eligible_spells == 0 &&
        (teacher->variant == PARLEY_ARCANE_CLASS_2 ||
         teacher->variant == PARLEY_ARCANE_CLASS_3 ||
         teacher->variant == PARLEY_ARCANE_CLASS_7 ||
         teacher->variant == PARLEY_ARCANE_CLASS_8 ||
         teacher->variant == PARLEY_ARCANE_CLASS_9 ||
         teacher->variant == PARLEY_SHARED_CLASS_20 ||
         teacher->variant == PARLEY_ARCANE_CLASS_21) &&
        (student->variant == PARLEY_ARCANE_CLASS_2 ||
         student->variant == PARLEY_ARCANE_CLASS_3 ||
         student->variant == PARLEY_ARCANE_CLASS_7 ||
         student->variant == PARLEY_ARCANE_CLASS_8 ||
         student->variant == PARLEY_ARCANE_CLASS_9 ||
         student->variant == PARLEY_SHARED_CLASS_20 ||
         student->variant == PARLEY_ARCANE_CLASS_21))
        eligible_spells = arcane_spells;

    if (eligible_spells == 0)
        return 0;

    spell_limit = eligible_spells;
    count_or_level = 0;
    while (spell_definitions[*spell_limit].level <
               teacher->level / PARLEY_TEACHER_LEVEL_DIVISOR + 1 &&
           *spell_limit != QMAJIK_MASTER_VARIANT_LIST_END) {
        ++count_or_level;
        ++spell_limit;
    }
    if (count_or_level == 0)
        return 0;

    chosen_index = random_below(count_or_level);
    --chosen_index;
    count_or_level = 0;
    while (count_or_level++ < chosen_index)
        ++eligible_spells;

    book_or_page = student->inventory;
    if (book_or_page != 0)
        goto find_book;
    goto missing_book;
find_book:
    while (book_or_page != 0 &&
           definition_groups[book_or_page->item_class] + book_or_page->kind !=
               &spellbook_definition &&
           book_or_page->variant != QMAJIK_SPELLBOOK_ANCHOR_VARIANT)
        book_or_page = book_or_page->next;
    if (book_or_page == 0) {
missing_book:
        write_message_line(no_spellbook);
        return 0;
    }

    while (book_or_page != 0 &&
           definition_groups[book_or_page->item_class] + book_or_page->kind !=
               &spellbook_page_definition &&
           book_or_page->variant != QMAJIK_SPELLBOOK_FOLLOWER_VARIANT)
        book_or_page = book_or_page->next;

    count_or_level = PARLEY_FIRST_SPELL_LEVEL;
    while (book_or_page != 0 &&
           spell_definitions[*eligible_spells].level != count_or_level &&
           count_or_level < PARLEY_SPELL_LEVEL_END) {
        ++count_or_level;
        book_or_page = book_or_page->next;
    }
    if (book_or_page == 0 ||
        count_or_level > PARLEY_MAXIMUM_SPELL_LEVEL) {
        write_message_line(no_page);
        return 0;
    }

    if (find_record_by_kind(
            book_or_page->effects,
            *eligible_spells | QMAJIK_MASTER_VARIANT_MARK) != 0) {
        write_message_line(already_has_spell);
        return 0;
    }

    write_message_line(endowed_spell);
    strcpy(message_buffer, give_spell_prefix);
    strcat(message_buffer, spell_definitions[*eligible_spells].name);
    write_message_line(message_buffer);
    attach_item_effect(
        book_or_page, *eligible_spells | QMAJIK_MASTER_VARIANT_MARK,
        spell_definitions[*eligible_spells].strength,
        spell_definitions[*eligible_spells].level, QMAJIK_TAG_TAUGHT_SPELL,
        spell_definitions[*eligible_spells].handler);
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    write_message_line(trainer_disappears);
    remove_parley_actor(teacher);
    return 1;
}

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#undef message_buffer
#undef display_constants
#undef parley_field_lists
#undef parley_actor_lists
#undef parley_world
#undef spell_definitions
#undef definition_groups
#undef spellbook_page_definition
#undef spellbook_definition
#endif
