#include "qconst.h"
/* Classify a creature's intelligence shortfall against its quarry. */

/* Partial view of the 28-byte creature stats block (recomp/NAMING.md),
   down to the compared byte at +0x09: the fourth base stat, which the
   advancement messages identify as intelligence. */
typedef struct intelligence_stats {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];         /* +0x00: working copies of the six stats */
    unsigned char base_strength;        /* +0x06 */
    unsigned char base_agility;         /* +0x07 */
    unsigned char base_constitution;    /* +0x08 */
    unsigned char base_intelligence;    /* +0x09: the compared stat */
} intelligence_stats;

/* Partial creature-record view: the quarry link and the stats pointer. */
typedef struct comparing_creature {
    struct comparing_creature far *next;     /* +0x00 */
    struct comparing_creature far *previous; /* +0x04 */
    void far *effects;                        /* +0x08: the creature's own effect chain */
    void far *leader;                         /* +0x0c: who it follows */
    struct comparing_creature far *quarry;   /* +0x10: what it has fixed on */
    intelligence_stats far *stats;           /* +0x14: the stats block above */
} comparing_creature;

/* Splits how far the creature's base intelligence falls below its
   quarry's into five bands of a fifth of the quarry's score each: band
   0 is the closest fifth, band 4 the farthest.  Answers 0 when the
   creature is not the weaker one (or no band brackets the shortfall). */
int intelligence_shortfall_band(comparing_creature far *creature)
{
    register int band;
    register int step;

    if (creature->stats->base_intelligence <
            creature->quarry->stats->base_intelligence) {
        step = creature->quarry->stats->base_intelligence /
               QMAJIK_INTELLIGENCE_BAND_COUNT;
        for (band = 0; band < QMAJIK_INTELLIGENCE_BAND_COUNT; ++band) {
            if (creature->quarry->stats->base_intelligence - step * band >=
                    creature->stats->base_intelligence &&
                creature->quarry->stats->base_intelligence -
                        (band + 1) * step <=
                    creature->stats->base_intelligence)
                return band;
        }
    }
    return 0;
}
