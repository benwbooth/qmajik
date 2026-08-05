#include "qapi.h"
#include "gstate.h"
/* Impact damage with a glyph flash on the struck square recovered from MAJIK.EXE. */

/*
 * Partial item-family view of the struck thing: quality at +0x0a, the
 * square it lies on at +0x0d/+0x0e, flags word at +0x10 (0x80 = freed).
 */
typedef qmajik_item impact_source;

/* Contextual name for the canonical striking effect. */
typedef qmajik_effect_record impact_effect;

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The draw-through glyph byte, the
 * wipe image, the view corner and the hero pointer are read here.
 */

#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int position_is_in_view();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int can_see_coordinate();
#endif
#ifndef __clang__
extern int putimage();
#endif
#ifndef __clang__
extern int moveto();
#endif
#ifndef __clang__
extern int map_cell_glyph();
#endif
#ifndef __clang__
extern int draw_game_text();
#endif
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern void destroy_impacted_source(impact_source far *source,
                                    impact_effect far *effect);
#endif
#endif

extern unsigned char video_class;
/* video_class is the video-class byte at flat 0x522B1; the words 26 and
   50 bytes past it are the square's pixel steps across (0x522CB) and down
   (0x522E3) -- catalog section 12. */
#define impact_step_across \
    (*(unsigned int far *)(&video_class + 26U))
#define impact_step_down \
    (*(unsigned int far *)(&video_class + 50U))

static char restored_character[] = "~";

/* An impact reaches a lying thing: a third of the force plus one may come
   off its quality, and when the square is on view with the hero holding
   line of sight, the square's glyph is flashed (wipe image, true glyph,
   spin, wipe image, tilde).  At quality zero the thing is destroyed
   (record destruction in this unit); quality's unsigned byte wraps past
   zero rather than going negative (as recovered).  Answers 0 only while
   the thing still stands. */
int apply_visible_impact(impact_source far *source,
                         impact_effect far *effect)
{
    register int delay;
    int damage;
    int character;

    if (source->flags != QMAJIK_RECORD_FREED && effect->flags != QMAJIK_RECORD_FREED) {
        damage = effect->magnitude / 3 + 1;
        if (random_below(10) < 4 &&
            position_is_in_view(source->row, source->column) != 0) {
            play_sound_effect(QMAJIK_SOUND_HISS_CONTINUOUS);
            if (can_see_coordinate(shared_game_state.hero,
                                        source->row, source->column) != 0) {
                /* rows step across the screen, columns step down */
                putimage(
                    (source->row - shared_game_state.view_top + 1) *
                        impact_step_across,
                    (source->column - shared_game_state.view_left + 1) *
                        impact_step_down,
                    shared_game_state.view_wipe_image, 0);
                moveto(
                    (source->row - shared_game_state.view_top + 1) *
                        impact_step_across,
                    (source->column - shared_game_state.view_left + 1) *
                        impact_step_down);
                character = map_cell_glyph(source->row,
                                                  source->column);
                shared_game_state.glyph_echo.bytes[0] =
                    (unsigned char)character;
                draw_game_text(
                    0, shared_game_state.glyph_echo.bytes);
                /* raw spin: the flash's duration */
                for (delay = 0; delay <= 5000; delay++)
                    ;
                putimage(
                    (source->row - shared_game_state.view_top + 1) *
                        impact_step_across,
                    (source->column - shared_game_state.view_left + 1) *
                        impact_step_down,
                    shared_game_state.view_wipe_image, 0);
                moveto(
                    (source->row - shared_game_state.view_top + 1) *
                        impact_step_across,
                    (source->column - shared_game_state.view_left + 1) *
                        impact_step_down);
                draw_game_text(0, restored_character);
                for (delay = 0; delay <= 10000; delay++)
                    ;
            }
        }
        if (random_below(10) < 4)
            source->quality -= (unsigned char)damage;
        if (source->quality > 0)
            goto still_active;
        destroy_impacted_source(source, effect);
    }
    return 1;

still_active:
    return 0;
}
