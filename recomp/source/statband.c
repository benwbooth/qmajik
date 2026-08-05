#include "qapi.h"
#include "actors.h"
/* Classify a creature's intelligence shortfall against its quarry. */

typedef qmajik_actor comparing_creature;

/* Splits how far the creature's base intelligence falls below its
   quarry's into five bands of a fifth of the quarry's score each: band
   0 is the closest fifth, band 4 the farthest.  Answers 0 when the
   creature is not the weaker one (or no band brackets the shortfall). */
int intelligence_shortfall_band(comparing_creature far *creature)
{
    register int band;
    register int step;

    if (creature->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] <
            creature->quarry->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]) {
        step = creature->quarry->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] /
               QMAJIK_INTELLIGENCE_BAND_COUNT;
        for (band = 0; band < QMAJIK_INTELLIGENCE_BAND_COUNT; ++band) {
            if (creature->quarry->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] - step * band >=
                    creature->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] &&
                creature->quarry->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] -
                        (band + 1) * step <=
                    creature->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX])
                return band;
        }
    }
    return 0;
}
