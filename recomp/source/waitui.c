/* Modal wait loop recovered from MAJIK.EXE. */

extern void cleardevice(void);
extern int play_sound_effect(int mode);
#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
#define set_modal_state show_splash_art
#else
extern void set_modal_state(int state);
#endif
extern int bioskey(int mode);
extern unsigned int read_key_code(void);

/*
 * The title wait: clear the screen, play sound effect 13, redraw
 * splash picture 0 (the title art; set_modal_state is show_splash_art
 * in the umbrella TU), then replay effect 18 until a key arrives and
 * consume that key.
 */
int run_modal_wait(void)
{
    cleardevice();
    play_sound_effect(0x0d);
    set_modal_state(0);
    while (bioskey(1) == 0)
        play_sound_effect(0x12);
    read_key_code();
    return 0;
}
