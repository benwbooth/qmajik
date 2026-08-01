typedef unsigned char byte;
typedef unsigned int word;

/*
 * Names for data and routines recovered from MAJIK.EXE.  Storage definitions
 * will move into the reconstructed data modules as their layouts are
 * recovered; game functions should refer to these symbols, not original load
 * segments.
 */
struct creature {
    byte before_flags[0x2d];
    byte flags;
    byte before_other_flags[2];
    byte other_flags;
};

extern struct creature far *hero;
extern byte far *terrain_table;
extern int view_top;
extern int view_left;
extern int step_across;
extern int step_down;
extern void far *wipe_image;
extern char parked_glyph;

int hero_stealth(struct creature far *who);
int noticing_roll(int row, int column);
int glyph_at(int row, int column);
int within_view(int row, int column);
void draw_clipped_image(int x, int y, void far *image, int operation);
void draw_map_square_at(int colour, int x, int y, char far *text);
int sight_blocked_at(int row, int column);
