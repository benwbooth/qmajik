typedef unsigned char byte;
typedef unsigned int word;

/*
 * Names for data and routines recovered from MAJIK.EXE.  Storage definitions
 * will move into the reconstructed data modules as their layouts are
 * recovered; game functions should refer to these symbols, not original load
 * segments.
 */

/* The 49-byte creature record (recomp/NAMING.md, catalog 3).  The
   `flags` and `other_flags` names are read by sight.c and are kept. */
struct creature {
    struct creature far *next;     /* +0x00 chain link (list head at 0x406AF) */
    struct creature far *previous; /* +0x04 backward link */
    void far *effects;             /* +0x08 the creature's effect chain */
    void far *leader;              /* +0x0c band leader, when following one */
    void far *quarry;              /* +0x10 what it has fixed on; null until it notices */
    void far *stats;               /* +0x14 28-byte stats/kind block */
    void far *inventory;           /* +0x18 pack chain */
    void far *slots;               /* +0x1c sixteen equipment-slot pointers */
    word spare_words[2];           /* +0x20 cleared on reuse; no reader recovered */
    word stored_moves;             /* +0x24 turn credit banked instead of acting */
    byte variant;                  /* +0x26 variant template it was made from */
    byte kind_index;               /* +0x27 creature-kind index */
    byte level;                    /* +0x28 level; half-plus-ten is its hearing radius */
    byte armour;                   /* +0x29 armour byte */
    byte shield;                   /* +0x2a shield byte */
    byte row;                      /* +0x2b the square it stands on */
    byte column;                   /* +0x2c */
    byte flags;                    /* +0x2d state bits: 0x01 hunting, 0x02 asleep,
                                      0x08 sees through walls, 0x10 confused,
                                      0x20 hidden, 0x40 sees hidden,
                                      0x80 no longer there */
    byte glyph;                    /* +0x2e display code (remap table at 0x51964) */
    byte temperament;              /* +0x2f chase-ladder rank (0 timid .. 6 wary) */
    byte other_flags;              /* +0x30 modes: 0x01 never notices,
                                      0x10 treads softly, 0x80 cannot see */
};

extern struct creature far *hero;        /* the hero pointer (0x406B3) */
extern byte far *terrain_table;          /* drawn character grid (0x406AB) */
extern int view_top;                     /* first map row shown (0x40684) */
extern int view_left;                    /* first map column shown (0x40686) */
extern int step_across;                  /* a square's pixel step across */
extern int step_down;                    /* a square's pixel step down */
extern void far *wipe_image;             /* image drawn to blank a square */
extern char parked_glyph;                /* one-character glyph string (0x405D0) */

int hero_stealth(struct creature far *who);
int noticing_roll(int row, int column);
int glyph_at(int row, int column);
int within_view(int row, int column);
void draw_clipped_image(int x, int y, void far *image, int operation);
void draw_map_square_at(int colour, int x, int y, char far *text);
int sight_blocked_at(int row, int column);
