/* Modal wait loop recovered from MAJIK.EXE. */

extern void initialize_modal_wait(void);
extern void select_record_mode(int mode);
extern void set_modal_state(int state);
extern int poll_modal_input(int mode);
extern void finish_modal_wait(void);

int run_modal_wait(void)
{
    initialize_modal_wait();
    select_record_mode(0x0d);
    set_modal_state(0);
    while (poll_modal_input(1) == 0)
        select_record_mode(0x12);
    finish_modal_wait();
    return 0;
}
