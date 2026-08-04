/* Five-band creature-versus-quarry stat comparison recovered from MAJIK.EXE. */

/* Partial view of the 28-byte creature stats block (recomp/NAMING.md),
   down to the compared byte at +0x09: the fourth base stat, which the
   advancement messages identify as intelligence. */
struct unnamed_value_record {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char base_strength;        /* +0x06 */
    unsigned char base_agility;         /* +0x07 */
    unsigned char base_constitution;    /* +0x08 */
    unsigned char base_intelligence;    /* +0x09: the compared stat */
};

/* Partial creature-record view: the quarry link and the stats pointer. */
struct unnamed_value_owner {
    struct unnamed_value_owner far *next;     /* +0x00 */
    struct unnamed_value_owner far *previous; /* +0x04 */
    void far *effects;                        /* +0x08: the creature's own effect chain */
    void far *leader;                         /* +0x0c: who it follows */
    struct unnamed_value_owner far *quarry;   /* +0x10: what it has fixed on */
    struct unnamed_value_record far *stats;   /* +0x14: the stats block above */
};

/* Splits how far the creature's base intelligence falls below its
   quarry's into five bands of a fifth of the quarry's score each: band
   0 is the closest fifth, band 4 the farthest.  Answers 0 when the
   creature is not the weaker one (or no band brackets the shortfall). */
int intelligence_shortfall_band(struct unnamed_value_owner far *owner)
{
    register int band;
    register int step;

    if (owner->stats->base_intelligence <
            owner->quarry->stats->base_intelligence) {
        step = owner->quarry->stats->base_intelligence / 5;
        for (band = 0; band < 5; ++band) {
            if (owner->quarry->stats->base_intelligence - step * band >=
                    owner->stats->base_intelligence &&
                owner->quarry->stats->base_intelligence -
                        (band + 1) * step <=
                    owner->stats->base_intelligence)
                return band;
        }
    }
    return 0;
}
