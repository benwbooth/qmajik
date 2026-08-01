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

extern int random_below(int limit);
extern int actor_turn_cost(char far *actor);
extern void display_message(char far *message);
extern int read_key(void);
extern void quit_prompt(void);
extern void quit_game(void);
extern void refresh_status(void);
extern long find_record(long key, int kind);
extern int actor_is_animating(char far *actor);
extern void animate_targeting(int row, int column, int key, int mode, byte style);
extern void update_actor_view(char far *actor);
extern void set_cursor_position(int x, int y);
extern void draw_cursor_block(int x, int y, int width, int height, int mode);
extern int poll_input(int mode);
extern void draw_cell_text(int channel, char far *text);
extern void post_actor_action(char far *actor);
extern int prepare_direction(char far *actor, int record_present);
extern void move_direction(char far *actor, int direction);
extern int clamp_view_x(int value);
extern int clamp_view_y(int value);
extern void redraw_view(int x, int y, int mode);
extern void center_actor_view(char far *actor);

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
extern long choose_item_action(char far *actor, int kind, int zero,
                               int selected, int prompt, int mode);
extern void apply_item_action(char far *actor, long action);
extern int select_item(char far *actor);
extern void help_screen(void);

extern int cell_width;
extern int cell_height;
extern int delay_on;
extern int delay_off;

int cursor_width;
int cursor_height;
int current_view_x;
int current_view_y;
int cursor_style;
char far *map_cells;
char current_cell_text;

char quit_question[] = "";
char invalid_command[] = "";
char item_prompt[] = "";
char confirm_message_a[] = "";
char confirm_message_b[] = "";
char unknown_command[] = "";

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
        (scratch = actor_turn_cost(actor)) > 0x1b) {
        scratch = 0;
        while (scratch != 'y' && scratch != 'n') {
            display_message(confirm_message_a);
            display_message(confirm_message_b);
            scratch = read_key();
        }
        if (scratch == 'y')
            quit_game();
    }

    refresh_status();
    if (find_record(*(long far *)((char far *)actor + 8), 0x89) != 0)
        record_present = 1;
    if (actor_is_animating(actor) == 0)
        animate_targeting(BYTE_AT(actor, 0x2b), BYTE_AT(actor, 0x2c),
                          0, cursor_style, BYTE_AT(actor, 0x2e));
    update_actor_view(actor);
    set_cursor_position(
        (BYTE_AT(actor, 0x2b) - current_view_x + 1) * cell_width,
        (BYTE_AT(actor, 0x2c) - current_view_y + 1) * cell_height);

    do {
        completed = 0;
        if (actor_is_animating(actor) != 0) {
            while (poll_input(1) == 0) {
                set_cursor_position(
                    (BYTE_AT(actor, 0x2b) - current_view_x + 1) * cell_width,
                    (BYTE_AT(actor, 0x2c) - current_view_y + 1) * cell_height);
                draw_cursor_block(
                    (BYTE_AT(actor, 0x2b) - current_view_x + 1) * cell_width,
                    (BYTE_AT(actor, 0x2c) - current_view_y + 1) * cell_height,
                    cursor_width, cursor_height, 0);
                for (scratch = 0; scratch < delay_on; ++scratch)
                    ;
                set_cursor_position(
                    (BYTE_AT(actor, 0x2b) - current_view_x + 1) * cell_width,
                    (BYTE_AT(actor, 0x2c) - current_view_y + 1) * cell_height);
                if ((current_cell_text = *(char far *)(
                         map_cells + (unsigned)BYTE_AT(actor, 0x2b) * 100U +
                         (unsigned)BYTE_AT(actor, 0x2c) * 2U)) != ' ')
                    draw_cell_text(0, &current_cell_text);
                for (scratch = 0; scratch < delay_off; ++scratch)
                    ;
            }
        }

        key = read_key();
        switch (key) {
        case 'Q':
            quit_prompt();
            while (key != 'y' && key != 'n') {
                display_message(quit_question);
                key = read_key();
            }
            if (key == 'y')
                quit_game();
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
            display_message(item_prompt);
            selected = select_item(actor);
            if (selected == 0)
                goto command_done;
            action = choose_item_action(actor, 0x1a, 0, selected, 0x414, 0x69);
            apply_item_action(actor, action);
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
                    move_direction(actor, 7); goto action_completed;
        case 0x14f: if (prepare_direction(actor, record_present)) goto action_completed;
                    move_direction(actor, 1); goto action_completed;
        case 0x149: if (prepare_direction(actor, record_present)) goto action_completed;
                    move_direction(actor, 9); goto action_completed;
        case 0x151: if (prepare_direction(actor, record_present)) goto action_completed;
                    move_direction(actor, 3); goto action_completed;
        case 0x14b: if (prepare_direction(actor, record_present)) goto action_completed;
                    move_direction(actor, 4); goto action_completed;
        case 0x14d: if (prepare_direction(actor, record_present)) goto action_completed;
                    move_direction(actor, 6); goto action_completed;
        case 0x148: if (prepare_direction(actor, record_present)) goto action_completed;
                    move_direction(actor, 8); goto action_completed;
        case 0x150: if (prepare_direction(actor, record_present)) goto action_completed;
                    move_direction(actor, 2); goto action_completed;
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
            center_actor_view(actor);
            acted = 1;
            goto action_completed;
        case '<':
            completed = 0;
            display_message(invalid_command);
            goto command_done;
        case '>':
            display_message(invalid_command);
            completed = 0;
            goto command_done;
        case 0x153:
            center_actor_view(actor);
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
            display_message(unknown_command);
            break;
        }
        goto command_done;

command_done:
        if (acted)
            post_actor_action(actor);
        if (key == 0x147 || key == 0x14f || key == 0x149 || key == 0x151 ||
            key == 0x14b || key == 0x14d || key == 0x148 || key == 0x150 ||
            key == 0x14 || key == 0x2e)
            animate_targeting(BYTE_AT(actor, 0x2b), BYTE_AT(actor, 0x2c),
                              key, cursor_style, BYTE_AT(actor, 0x2e));
    } while (completed != 1);
    return 0;
}
