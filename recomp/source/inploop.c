/*
 * Byte-exact Turbo C recovery of MAJIK+0x05E06 (0C2D:1C36).
 *
 * Runs the player's keyboard-driven action loop and dispatches the original
 * sparse command table without assembly escape hatches.
 */

typedef unsigned char byte;

#define BYTE_AT(pointer, offset) \
    (*(byte far *)((char far *)(pointer) + (offset)))
#define WORD_AT(pointer, offset) \
    (*(int far *)((char far *)(pointer) + (offset)))
#define input_cell_width \
    (*(int far *)((unsigned char far *)&display_mode + 26U))
#define input_cell_height \
    (*(int far *)((unsigned char far *)&display_mode + 50U))
#define first_cursor_delay \
    (*(int far *)((unsigned char far *)&display_mode - 2401U))
#define second_cursor_delay \
    (*(int far *)((unsigned char far *)&display_mode - 2399U))

extern int random_below(int limit);
extern int actor_minimum_value();
extern int write_message_line(char far *message);
extern unsigned read_key_code(void);
extern void clear_message_area(void);
extern void draw_six_line_panel(void);
extern void draw_time(void);
#ifdef QMAJIK_VIEW_TRANSLATION_UNIT
#define actor_is_animating(actor)                                      \
    record_is_in_view((struct view_record far *)(actor))
#define animate_targeting adjust_scrolling_view
#else
extern int actor_is_animating(char far *actor);
extern void animate_targeting(int row, int column, int key, int mode, byte style);
#endif
extern void refresh_actor_view_edges();
extern unsigned bioskey(int mode);
extern int prepare_direction(char far *actor, int record_present);
#ifdef QMAJIK_VIEW_TRANSLATION_UNIT
#define clamp_view_x clamp_panel_column
#define clamp_view_y clamp_panel_row
#define redraw_view redraw_map_viewport
#else
extern int clamp_view_x(int value);
extern int clamp_view_y(int value);
extern void redraw_view(int x, int y, int mode);
#endif
extern void update_actor_rest(char far *actor);

extern int action_b(char far *actor);
extern int action_c(char far *actor);
extern int action_d(char far *actor);
extern int action_e(char far *actor);
extern int action_g(char far *actor);
extern int action_h(char far *actor);
extern int action_i(char far *actor);
extern int action_j(char far *actor);
extern int action_k(char far *actor);
extern int action_n(char far *actor);
extern int action_o(char far *actor);
extern int action_p(char far *actor);
extern int action_p_upper(char far *actor);
extern int action_q(char far *actor);
extern int action_r(char far *actor);
extern int action_s(char far *actor);
extern int action_t(char far *actor);
extern int action_w(char far *actor);
extern int action_x(char far *actor);
extern int action_y(char far *actor);
extern int action_z(char far *actor);
extern int action_c_upper(char far *actor);
extern int action_d_upper(char far *actor);
extern int action_e_upper(char far *actor);
extern int action_i_upper(char far *actor);
extern int action_o_upper(void);
extern int action_r_upper(char far *actor);
extern int action_s_upper(char far *actor);
extern int action_t_upper(char far *actor);
extern int action_w_upper(char far *actor);
extern int action_y_upper(char far *actor);
extern void update_actor_directed_walk(char far *actor, long action);
extern int choose_actor_direction(char far *actor);
#ifndef QMAJIK_VIEW_TRANSLATION_UNIT
extern void help_screen(void);
#endif

#ifdef QMAJIK_NATIVE_DATA_C041
#define cursor_width (*(int near *)QMAJIK_ND000_ADDRESS(272))
#define cursor_height (*(int near *)QMAJIK_ND000_ADDRESS(274))
#define current_view_x (*(int near *)QMAJIK_ND000_ADDRESS(276))
#define current_view_y (*(int near *)QMAJIK_ND000_ADDRESS(278))
#define cursor_style (*(int near *)QMAJIK_ND000_ADDRESS(284))
#define map_cells (*(char far * near *)QMAJIK_ND000_ADDRESS(315))
#define current_cell_text (*(char near *)QMAJIK_ND000_ADDRESS(96))
#define quit_question ((char near *)QMAJIK_ND000_ADDRESS(1063))
#define invalid_command ((char near *)QMAJIK_ND000_ADDRESS(1085))
#define item_prompt ((char near *)QMAJIK_ND000_ADDRESS(1081))
#define confirm_message_a ((char near *)QMAJIK_ND000_ADDRESS(1000))
#define confirm_message_b ((char near *)QMAJIK_ND000_ADDRESS(1024))
#define unknown_command ((char near *)QMAJIK_ND000_ADDRESS(1110))
#else
int cursor_width;
int cursor_height;
int current_view_x;
int current_view_y;
int cursor_style;
char far *map_cells;
char current_cell_text;

char quit_question[] = "Really Quit?(y/n)";
char invalid_command[] = "these stairs are broken!";
char item_prompt[] = "run";
char confirm_message_a[] = "your speed is over 27!!";
char confirm_message_b[] = "die or wait out infinity?...die? (y/n)";
char unknown_command[] = "? for help";
#endif

int player_input_loop(char far *actor)
{
    long action;
    int key;
    int selected;
    int record_present;
    int scratch;
    register int completed;
    register int acted;

    record_present = 0;
    acted = 0;
    if (random_below(0x14) < 8 &&
        (scratch = actor_minimum_value(actor)) > 0x1b) {
        scratch = 0;
        while (scratch != 'y' && scratch != 'n') {
            write_message_line(confirm_message_a);
            write_message_line(confirm_message_b);
            scratch = read_key_code();
        }
        if (scratch == 'y')
            draw_six_line_panel();
    }

    draw_time();
    if (find_record_by_key_8(*(long far *)((char far *)actor + 8), 0x89) != 0)
        record_present = 1;
    if (actor_is_animating(actor) == 0)
        animate_targeting(BYTE_AT(actor, 0x2b), BYTE_AT(actor, 0x2c),
                          0, cursor_style, BYTE_AT(actor, 0x2e));
    refresh_actor_view_edges(actor);
    moveto(
        (BYTE_AT(actor, 0x2b) - current_view_x + 1) * input_cell_width,
        (BYTE_AT(actor, 0x2c) - current_view_y + 1) * input_cell_height);

    do {
        completed = 0;
        if (actor_is_animating(actor) != 0) {
            while (bioskey(1) == 0) {
                moveto(
                    (BYTE_AT(actor, 0x2b) - current_view_x + 1) * input_cell_width,
                    (BYTE_AT(actor, 0x2c) - current_view_y + 1) * input_cell_height);
                putimage(
                    (BYTE_AT(actor, 0x2b) - current_view_x + 1) * input_cell_width,
                    (BYTE_AT(actor, 0x2c) - current_view_y + 1) * input_cell_height,
                    cursor_width, cursor_height, 0);
                for (scratch = 0; scratch < first_cursor_delay; ++scratch)
                    ;
                moveto(
                    (BYTE_AT(actor, 0x2b) - current_view_x + 1) * input_cell_width,
                    (BYTE_AT(actor, 0x2c) - current_view_y + 1) * input_cell_height);
                if ((current_cell_text = *(char far *)(
                         map_cells + (unsigned)BYTE_AT(actor, 0x2b) * 100U +
                         (unsigned)BYTE_AT(actor, 0x2c) * 2U)) != ' ')
                    draw_game_text(0, &current_cell_text);
                for (scratch = 0; scratch < second_cursor_delay; ++scratch)
                    ;
            }
        }

        key = read_key_code();
        switch (key) {
        case 'Q':
            clear_message_area();
            while (key != 'y' && key != 'n') {
                write_message_line(quit_question);
                key = read_key_code();
            }
            if (key == 'y')
                draw_six_line_panel();
            completed = 0;
            goto command_done;
        case 'n': completed = action_n(actor); goto command_done;
        case 'p': completed = action_p(actor); goto interacted;
        case 't': completed = action_t(actor); goto interacted;
        case 'R': completed = action_r_upper(actor); goto interacted;
        case 'E': completed = action_e_upper(actor); goto interacted;
        case 'B': completed = action_b(actor); goto interacted;
        case 'k': completed = action_k(actor); goto interacted;
        case 'j': completed = action_j(actor); goto interacted;
        case 'I': completed = action_i_upper(actor); goto interacted;
        case 'w': completed = action_w(actor); goto interacted;
        case 'W': completed = action_w_upper(actor); goto command_done;
        case 'T': completed = action_t_upper(actor); goto interacted;
        case 'Y': completed = action_y_upper(actor); goto command_done;
        case 'z': completed = action_z(actor); goto interacted;
        case 'o': completed = action_o(actor); goto interacted;
        case 'q': completed = action_q(actor); goto interacted;
        case 'i': action_i(actor); goto command_done;
        case 'P': completed = action_p_upper(actor); goto command_done;
        case 'r':
            write_message_line(item_prompt);
            selected = choose_actor_direction(actor);
            if (selected == 0)
                goto command_done;
            action = create_at_head_8(actor, 0x1a, 0, selected, 0x414, 0x69);
            update_actor_directed_walk(actor, action);
            goto action_completed;
        case 'c': completed = action_c(actor); goto interacted;
        case 'C': completed = action_c_upper(actor); goto interacted;
        case 's': completed = action_s(actor); goto interacted;
        case 'x': completed = action_x(actor); goto command_done;
        case 'S': action_s_upper(actor); goto command_done;
        case 'O': action_o_upper(); goto command_done;
        case 'g': completed = action_g(actor); goto interacted;
        case 'e': action_e(actor); goto command_done;
        case 'd': completed = action_d(actor); goto interacted;
        case 'D': completed = action_d_upper(actor); goto interacted;
interacted:
            acted = 1;
            goto command_done;
        case 'H': completed = action_h(actor); goto command_done;
        case 0x147: if (prepare_direction(actor, record_present)) goto action_completed;
                    object_attempt_step(actor, 7); goto action_completed;
        case 0x14f: if (prepare_direction(actor, record_present)) goto action_completed;
                    object_attempt_step(actor, 1); goto action_completed;
        case 0x149: if (prepare_direction(actor, record_present)) goto action_completed;
                    object_attempt_step(actor, 9); goto action_completed;
        case 0x151: if (prepare_direction(actor, record_present)) goto action_completed;
                    object_attempt_step(actor, 3); goto action_completed;
        case 0x14b: if (prepare_direction(actor, record_present)) goto action_completed;
                    object_attempt_step(actor, 4); goto action_completed;
        case 0x14d: if (prepare_direction(actor, record_present)) goto action_completed;
                    object_attempt_step(actor, 6); goto action_completed;
        case 0x148: if (prepare_direction(actor, record_present)) goto action_completed;
                    object_attempt_step(actor, 8); goto action_completed;
        case 0x150: if (prepare_direction(actor, record_present)) goto action_completed;
                    object_attempt_step(actor, 2); goto action_completed;
        case '7':
            current_view_x = current_view_x + -10;
            goto pan_up;
        case '1':
            current_view_x = current_view_x + -10;
            goto pan_down;
        case '9':
            current_view_x = current_view_x + 10;
pan_up:
            current_view_x = clamp_view_x(current_view_x);
        case '8':
            current_view_y = current_view_y + -5;
            goto clamp_y;
        case '3':
            current_view_x = current_view_x + 10;
pan_down:
            current_view_x = clamp_view_x(current_view_x);
        case '2':
            current_view_y = current_view_y + 5;
            goto clamp_y;
        case '4':
            current_view_x = current_view_x + -10;
            goto clamp_x;
        case '6':
            current_view_x = current_view_x + 10;
clamp_x:
            current_view_x = clamp_view_x(current_view_x);
            goto redraw;
        case 0x2e:
            update_actor_rest(actor);
            acted = 1;
            goto action_completed;
        case '<':
            completed = 0;
            write_message_line(invalid_command);
            goto command_done;
        case '>':
            write_message_line(invalid_command);
            completed = 0;
            goto command_done;
        case 0x153:
            update_actor_rest(actor);
action_completed:
            completed = 1;
            goto command_done;
        case 0x152:
            current_view_x = BYTE_AT(actor, 0x2b) - 12;
            current_view_x = clamp_view_x(current_view_x);
            current_view_y = BYTE_AT(actor, 0x2c) - 8;
clamp_y:
            current_view_y = clamp_view_y(current_view_y);
redraw:
            redraw_view(current_view_x, current_view_y, 0);
            goto command_done;
        case '?':
            help_screen();
            goto command_done;
        case 0x1b:
            break;
        default:
            write_message_line(unknown_command);
            break;
        }
        goto command_done;

command_done:
        if (acted)
            process_all_stages(actor);
        if (key == 0x147 || key == 0x14f || key == 0x149 || key == 0x151 ||
            key == 0x14b || key == 0x14d || key == 0x148 || key == 0x150 ||
            key == 0x14 || key == 0x2e)
            animate_targeting(BYTE_AT(actor, 0x2b), BYTE_AT(actor, 0x2c),
                              key, cursor_style, BYTE_AT(actor, 0x2e));
    } while (completed != 1);
    return 0;
}
