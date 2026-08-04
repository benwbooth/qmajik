/* Creature noticing-the-hero check recovered from MAJIK.EXE (MAJIK+0x4C8B). */

/* Creature record, 49 bytes (recomp/NAMING.md). The check reads the
   quarry, the level (half-plus-ten is the hearing radius), the
   state-flag bit 2 (asleep/banked), the temperament ladder byte, and
   the modes byte (bit 1 never notices, bit 0x10 treads softly). */
struct notice_actor {
    struct notice_actor far *next;
    struct notice_actor far *previous;
    void far *effects;                 /* +0x08: its own effect chain */
    unsigned int flags_word;           /* +0x0c: generic record flags */
    unsigned int tag;                  /* +0x0e */
    struct notice_actor far *quarry;   /* +0x10: what it has fixed on */
    void far *stats;                   /* +0x14: 28-byte stats block */
    int cleared_on_reuse[2];           /* +0x18: cleared by the pool; no reader recovered */
    void far *slots;                   /* +0x1c: sixteen equipment-slot pointers */
    void far *pending_action;          /* +0x20: record run in place of a turn */
    int stored_moves;                  /* +0x24: the tick this creature acts on */
    unsigned char variant;             /* +0x26 */
    unsigned char kind_index;          /* +0x27 */
    unsigned char level;               /* +0x28: half-plus-ten is its hearing radius */
    unsigned char armour;              /* +0x29 */
    unsigned char shield;              /* +0x2a */
    unsigned char row;                 /* +0x2b */
    unsigned char column;              /* +0x2c */
    unsigned char state_flags;         /* +0x2d: bit 2 = asleep, 0x80 = gone */
    unsigned char glyph;               /* +0x2e */
    unsigned char temperament;         /* +0x2f: the chase ladder's rank */
    unsigned char modes;               /* +0x30: bit 1 never notices, 0x10 treads softly */
};

/* One 8-byte grid entry; only the record-list slot is read here. */
struct notice_cell {
    unsigned int floor_list;
    unsigned int creature_list;
    int record_list;
    unsigned int terrain;
};

struct notice_row {
    struct notice_cell cells[50];
};

#ifdef QMAJIK_NATIVE_DATA_C041
#define notice_hero (*(struct notice_actor far * near *)QMAJIK_ND000_ADDRESS(323))
#define notice_map (*(struct notice_row far * near *)QMAJIK_ND000_ADDRESS(264))
#else
struct notice_actor far *notice_hero;
struct notice_row far *notice_map;
#endif
extern unsigned char actor_detach_error;
/* The record-list table at image 0x40AD2, one far pointer a slot. */
#define notice_field_groups \
    (*(void far * far * far *)(&actor_detach_error + 8U))
extern char far shared_message_buffer[];
#define notice_message shared_message_buffer

extern int random_below(int upper);
extern void far *find_record_by_key_8();
extern void select_record_mode(struct notice_actor far *actor, int state);
struct sight_actor;
extern struct sight_actor far *find_visible_actor(
    int first_row, int first_column, int second_row, int second_column);
extern char far *describe_related_owner(struct notice_actor far *actor);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern int write_message_line(char far *message);

#ifdef QMAJIK_NATIVE_DATA_C041
#define notice_muffled_message ((char near *)QMAJIK_ND000_ADDRESS(383))
#define notice_awoke_message ((char near *)QMAJIK_ND000_ADDRESS(408))
#define notice_target_prefix ((char near *)QMAJIK_ND000_ADDRESS(441))
#define notice_target_suffix ((char near *)QMAJIK_ND000_ADDRESS(446))
#else
char notice_muffled_message[] = "it cannot hear your feet";
char notice_awoke_message[] = "your footsteps awoke the monster";
char notice_target_prefix[] = "the ";
char notice_target_suffix[] = " sees you.";
#endif

/* Does this creature notice the hero (MAJIK+0x4C8B)? The hero must be
   inside the creature's hearing radius (level/2 + 10). A sleeping
   creature can be woken by footsteps -- a 2-in-40 roll within ten
   squares, or automatically within three -- unless a muffling record
   (kind 0x98) lies on either square or the hero treads softly. An awake
   one climbs the temperament ladder (7/8/4/5 always hunt; 0 timid hunts
   only past hero rank 5; 6 wary only under hero rank 3; 2 and 5 give up
   on a d20 under 5) and then fixes on the hero if it can see it,
   printing "the <name> sees you." when the hero can see it back. */
int update_actor_awareness(struct notice_actor far *actor)
{
    int column_difference;
    int hero_row;
    int hero_column;
    int hearing_radius;
    struct notice_actor far *spotted_hero;
    register int distance_squared;
    register int row_difference;

    if ((actor->modes & 1) != 0)
        return 0;

    hearing_radius = actor->level / 2 + 10;
    row_difference = notice_hero->row - actor->row;
    column_difference = notice_hero->column - actor->column;
    distance_squared = row_difference * row_difference +
               column_difference * column_difference;
    if (hearing_radius * hearing_radius <= distance_squared)
        return 0;

    if (random_below(40) < 2 && distance_squared <= 100 &&
        (actor->state_flags & 2) != 0) {
        if (find_record_by_key_8(
                notice_field_groups[
                    notice_map[notice_hero->row]
                        .cells[notice_hero->column]
                        .record_list],
                0x98) == 0 &&
            (notice_hero->modes & 0x10) == 0)
            select_record_mode(actor, 1);
    }

    if (actor->quarry != 0 && (actor->quarry->state_flags & 0x80) == 0)
        select_record_mode(actor, 1);

    if (distance_squared <= 9 && (actor->state_flags & 2) != 0) {
        if (find_record_by_key_8(
                notice_field_groups[
                    notice_map[notice_hero->row]
                        .cells[notice_hero->column]
                        .record_list],
                0x98) != 0 ||
            find_record_by_key_8(
                notice_field_groups[
                    notice_map[actor->row]
                        .cells[actor->column]
                        .record_list],
                0x98) != 0) {
            if (find_visible_actor(
                    notice_hero->row,
                    notice_hero->column,
                    actor->row, actor->column) != 0)
                write_message_line(notice_muffled_message);
            return 0;
        } else if (find_visible_actor(
                       actor->row, actor->column,
                       notice_hero->row,
                       notice_hero->column) != 0 &&
                   (notice_hero->modes & 0x10) == 0) {
            write_message_line(notice_awoke_message);
            select_record_mode(actor, 1);
        }
    }

    if ((actor->state_flags & 2) != 0)
        return 0;

    if (actor->temperament != 7 && actor->temperament != 8 &&
        actor->temperament != 4 && actor->temperament != 5) {
        if ((actor->temperament != 0 ||
             notice_hero->temperament <= 5) &&
            (actor->temperament != 6 ||
             notice_hero->temperament >= 3)) {
            if (actor->temperament == 2 || actor->temperament == 5) {
                if (random_below(20) < 5)
                    return 0;
            } else {
                return 0;
            }
        }
    }

    hero_row = notice_hero->row;
    hero_column = notice_hero->column;
    if ((spotted_hero = (struct notice_actor far *)find_visible_actor(
             actor->row, actor->column,
             hero_row, hero_column)) != 0) {
        actor->quarry = spotted_hero;

        if (find_visible_actor(
                notice_hero->row,
                notice_hero->column,
                actor->row, actor->column) != 0) {
            strcpy(notice_message, notice_target_prefix);
            strcat(notice_message, describe_related_owner(actor));
            strcat(notice_message, notice_target_suffix);
            write_message_line(notice_message);
        }
        return 1;
    }
    return 0;
}
