#include "qconst.h"
/* Modal wait loop recovered from MAJIK.EXE. */

extern void cleardevice(void);
extern int play_sound_effect(qmajik_sound_effect mode);
#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
#else
extern void show_splash_art(int state);
#endif
extern int bioskey(int mode);
extern unsigned int read_key_code(void);

/*
 * The title wait: clear the screen, play sound effect 13, redraw
 * splash picture 0 (the title art; show_splash_art is show_splash_art
 * in the umbrella TU), then replay effect 18 until a key arrives and
 * consume that key.
 */
int run_modal_wait(void)
{
    cleardevice();
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    show_splash_art(0);
    while (bioskey(1) == 0)
        play_sound_effect(QMAJIK_SOUND_PATTERN_NOISE);
    read_key_code();
    return 0;
}
