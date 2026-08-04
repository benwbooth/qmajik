#include "gstate.h"
/* Map-cell display glyph selection recovered from MAJIK.EXE. */

/* Pool record view (recomp/NAMING.md); only the magnitude is read -
   for a kind-0x55/tag-0x413 conceal effect it is the glyph shown
   instead of the concealed thing (0xfa means the shared rubble glyph). */
struct glyph_effect {
    struct glyph_effect far *next;      /* +0x00 */
    struct glyph_effect far *previous;  /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    unsigned int strength;              /* +0x10 */
    unsigned int magnitude;             /* +0x12: the replacement glyph */
};

/* Creature record view (recomp/NAMING.md). */
struct glyph_actor {
    struct glyph_actor far *next;       /* +0x00 */
    struct glyph_actor far *previous;   /* +0x04 */
    void far *effects;                  /* +0x08: the creature's effect chain */
    void far *owner;                    /* +0x0c */
    void far *quarry;                   /* +0x10 */
    void far *stats;                    /* +0x14 */
    void far *pack;                     /* +0x18 */
    void far *slots;                    /* +0x1c */
    char spare_bytes[4];                /* +0x20: cleared on reuse; no reader */
    int stored_moves;                   /* +0x24 */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 0x20 hidden, 0x40 sees the hidden */
    unsigned char glyph;                /* +0x2e: display code */
};

/* Item record view (recomp/NAMING.md item family). */
struct glyph_node {
    struct glyph_node far *next;        /* +0x00 */
    struct glyph_node far *previous;    /* +0x04 */
    unsigned int level;                 /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10: 0x10 buried in a pile */
    unsigned char kind;                 /* +0x12 */
    unsigned char item_class;           /* +0x13 */
    void far *effects;                  /* +0x14: the item's effect chain */
};

/* Eleven-byte ground-glyph entry (one per kind, 0x4_4BAC); the glyph
   byte opens it. */
struct glyph_definition {
    unsigned char glyph;
    char undecoded[10];
};

/* Eight-byte grid entry (recomp/NAMING.md). */
struct glyph_map_cell {
    unsigned int floor_list;            /* +0x00: indexes the floor list table at 0x4_0ACA */
    unsigned int creature_list;         /* +0x02: indexes the creature list table at 0x4_0ACE */
    unsigned int record_list;           /* +0x04: indexes the record list table at 0x4_0AD2 */
    unsigned int terrain;               /* +0x06: the position's kind word */
};

typedef struct glyph_map_cell glyph_map_row[50];

/* Game-state block view (catalog 11): grid pointer and hero pointer. */
struct glyph_shared_state {
    char before_grid[0x108];
    glyph_map_row far *map;             /* +0x108 */
    char between_grid_and_hero[0x37];
    struct glyph_actor far *hero;       /* +0x143 */
};

extern unsigned char actor_detach_error;
#define glyph_shared \
    (*(struct glyph_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define glyph_object_lists \
    (*(struct glyph_node far * far * far *)&actor_detach_error)
#define glyph_actor_lists \
    (*(struct glyph_actor far * far * far *)(&actor_detach_error + 4U))
#define glyph_field_lists \
    (*(void far * far * far *)(&actor_detach_error + 8U))
extern int random_below(int upper);

#ifdef QMAJIK_NATIVE_DATA_C0D
#define glyph_definition_groups (*(struct glyph_definition far * near (*)[1])((unsigned char near *)&nd003 + 16775))
#define terrain_glyph_definitions (*(struct glyph_definition near (*)[1])((unsigned char near *)&nd003 + 16588))
#define obscured_glyph (*(unsigned char near *)((unsigned char near *)&nd003 + 16610))
#else
struct glyph_definition far *glyph_definition_groups[1];
struct glyph_definition terrain_glyph_definitions[1];
unsigned char obscured_glyph;
#endif

/* Pick the glyph a map square shows: a confused hero (state bit 0x10)
   sees random faces (0x40..0x79); a tag-0x413 conceal effect on the
   square's record list, its creature, or an unburied item substitutes
   its magnitude (0xfa meaning the rubble glyph); otherwise the visible
   creature's glyph, the first unconcealed item's kind glyph, or the
   terrain's glyph entry decides. */
unsigned int map_cell_glyph(register int row, int column)
{
    struct glyph_definition far *definition;
    struct glyph_actor far *actor;
    struct glyph_node far *node;
    struct glyph_effect far *effect;
    int terrain;
    register unsigned int result;

    if ((glyph_shared.hero->state_flags & 0x10) != 0)
        return random_below(0x3a) + 0x40;

    effect = (struct glyph_effect far *)
        glyph_field_lists[glyph_shared.map[row][column].record_list];
    if ((effect = find_record_by_key_14(effect, 0x413)) != 0) {
        if (effect->magnitude == 0xfa)
            return obscured_glyph;
        return effect->magnitude;
    }

    actor = glyph_actor_lists[glyph_shared.map[row][column].creature_list];
    if (actor != 0) {
        result = 0;
        if ((actor->state_flags & 0x20) == 0 ||
            (glyph_shared.hero->state_flags & 0x40) != 0)
            result = actor->glyph;
        if ((effect = find_record_by_key_14(actor->effects, 0x413)) != 0 &&
            result != 0) {
            if (effect->magnitude == 0xfa)
                result = obscured_glyph;
            else
                result = effect->magnitude;
        }
        if (result != 0)
            return result;
    }

    node = glyph_object_lists[glyph_shared.map[row][column].floor_list];
    while (node != 0) {
        if ((node->flags & 0x10) == 0) {
            if ((effect = find_record_by_key_14(node->effects, 0x413)) != 0) {
                if (effect->magnitude == 0xfa)
                    result = obscured_glyph;
                else
                    return effect->magnitude;
            }
        }
        if ((effect = find_record_by_key_8(node->effects, 0x55)) == 0 &&
            (node->flags & 0x10) == 0) {
            definition = &glyph_definition_groups[node->item_class][node->kind];
            goto use_definition;
        }
        node = node->next;
    }

    terrain =
        glyph_shared.map[row][column].terrain;
    definition = &terrain_glyph_definitions[terrain];

use_definition:
    return definition->glyph;
}


#undef glyph_field_lists
#undef glyph_actor_lists
#undef glyph_object_lists
#undef glyph_shared
