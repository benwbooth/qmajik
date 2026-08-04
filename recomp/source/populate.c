#include "gstate.h"
/* Random level population recovered from MAJIK.EXE. */

/* Partial creature-record view (recomp/NAMING.md). */
struct population_actor {
    struct population_actor far *next;  /* +0x00 */
    struct population_actor far *previous; /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    void far *leader;                   /* +0x0c: who it follows */
    void far *quarry;                   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats block */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit, seeded from the clock */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
};

extern unsigned char nd001a;
/* The map builder's marked-level word (0x40A36): when set, stocking
   caps at twenty creatures instead of thirty (catalog section 5). */
#define reduced_population (*(int far *)(&nd001a + 70U))
/* Game clock (+0x11e) and creature-chain head (+0x13f); section 11. */
#define population_clock (*(int far *)(QMAJIK_GAME_DATA_BASE + 286U))
#define population_head \
    (*(struct population_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 319U))

extern int random_below(int upper);
extern int count_level_items(int kind, int level);
struct class_object;
extern struct class_object far *create_class_object();
extern int select_record_mode();
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern void add_population_default(struct population_actor far *actor);
#endif
extern int find_open_position(int far *row, int far *column);
extern int create_random_records();
extern int place_cell_payload();

/* Stocks a level with creatures: level*2+8 of them, capped at thirty
   (twenty on a marked level; catalog section 18).  Kinds roll d22-1
   per creature - or once for all when fixed_kind is 1 - refusing kinds
   1 and 17; each is made at level/3+1 with a rolled variant, armed
   with mode 1 (11 in 20) or 2, and banked until clock + d10 + 1.
   Past level 30, a creature outleveling (level-30)/2 becomes a band
   leader: up to ten more of its kind follow at a level that decays by
   a quarter half the time, are seeded near the leader, and the band
   ends with loot dropped at the leader's feet. */
int populate_level_actors(int level, int fixed_kind)
{
    int index;
    int kind;
    int maximum;
    int band_level;
    int far *row_pointer;
    int far *column_pointer;
    int row;
    int column;
    struct population_actor far *actor;
    struct population_actor far *tail;
    struct population_actor far *band_leader;
    register int variant;
    int band_remaining;

    band_remaining = 0;
    row_pointer = &row;
    column_pointer = &column;
    maximum = level * 2 + 8;
    maximum = maximum > 30 ? 30 : maximum;
    if (reduced_population != 0)
        maximum = maximum > 20 ? 20 : maximum;

    band_leader = 0;

    if (fixed_kind == 1) {
        do {
            kind = random_below(22) - 1;
        } while (kind == 1 || kind == 17);
    }

    for (index = 0; index < maximum; ++index) {
        if (band_remaining == 0) {
            *row_pointer = *column_pointer = 0;

            if (fixed_kind == 0)
                kind = random_below(22) - 1;

            variant = count_level_items(kind, level / 3 + 1);
            if (variant != 0)
                variant = random_below(variant) - 1;
            else
                variant = -1;

            actor = create_class_object(
                kind, variant, -1, level / 3 + 1);
            if (actor == 0) {
                --index;
                continue;
            }

            if (random_below(20) < 11)
                select_record_mode(actor, 1);
            else
                select_record_mode(actor, 2);

            if (level > 30 && band_remaining == 0 &&
                actor->level > (level - 30) / 2) {
                band_remaining = random_below(level - 30) + 1;
                band_remaining = band_remaining > 10 ? 10 : band_remaining;
                band_level = actor->level;
                band_leader = actor;
                select_record_mode(band_leader, 1);
                add_population_default(band_leader);
            }
        } else {
            if (random_below(10) < 5)
                band_level = band_level - band_level / 4 + 1;

            variant = count_level_items(kind, band_level);
            variant = variant - 1;
            actor = create_class_object(
                kind, variant, -1, band_level);
            if (actor == 0) {
                --index;
                band_remaining = 0;
                band_leader = 0;
                continue;
            }

            if (random_below(20) < 7)
                select_record_mode(actor, 1);
            else
                select_record_mode(actor, 2);

            --band_remaining;
            if (band_remaining == 0) {
                create_random_records(
                    band_leader->level, band_leader->level / 3 + 1,
                    band_leader->row, band_leader->column);
            }

            *row_pointer = band_leader->row;
            *column_pointer = band_leader->column;
            find_open_position(row_pointer, column_pointer);
        }

        if (actor == 0) {
            --index;
            continue;
        }

        actor->stored_moves = random_below(10) + population_clock + 1;
        place_cell_payload(*row_pointer, *column_pointer, actor);

        tail = actor;
        while (tail->next != 0)
            tail = tail->next;
        tail->next = population_head;
        if (population_head != 0)
            tail->next->previous = tail;
        population_head = actor;
    }

    return 0;
}
