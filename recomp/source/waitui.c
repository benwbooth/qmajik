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
