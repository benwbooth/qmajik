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
/* Square pixel steps from the presentation context (0x522CB/0x522E3). */
#define input_step_across \
    (*(int far *)((unsigned char far *)&video_class + 26U))
#define input_step_down \
    (*(int far *)((unsigned char far *)&video_class + 50U))
/* Cursor-blink spin counts in the display setup block (0x51950/0x51952). */
#define first_cursor_delay \
    (*(int far *)((unsigned char far *)&video_class - 2401U))
#define second_cursor_delay \
    (*(int far *)((unsigned char far *)&video_class - 2399U))

extern int random_below(int limit);
extern int pace_after_effects();     /* the creature's pace/speed */
extern int write_message_line(char far *message);
extern unsigned read_key_code(void);
extern void clear_message_area(void);
extern void draw_six_line_panel(void);
extern void draw_time(void);
#ifdef QMAJIK_VIEW_TRANSLATION_UNIT
/* actor_is_animating really asks whether the hero is on screen. */
#define actor_is_animating(actor)                                      \
    record_is_in_view((struct view_record far *)(actor))
#define animate_targeting adjust_scrolling_view
#else
extern int actor_is_animating(char far *actor);
extern void animate_targeting(int row, int column, int key, int mode, byte style);
#endif
extern void refresh_actor_view_edges();
extern unsigned bioskey(int mode);
extern int prepare_direction(char far *actor, int scrambled);
#ifdef QMAJIK_VIEW_TRANSLATION_UNIT
/* leaves.c's clamp_panel_column caps a view row at 76 and
   clamp_panel_row a view column at 34 (the names there are swapped). */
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
extern int yell_at_tamed_monster(char far *actor);
extern void update_actor_directed_walk(char far *actor, long action);
extern int choose_actor_direction(char far *actor);
#ifndef QMAJIK_VIEW_TRANSLATION_UNIT
extern void help_screen(void);
#endif

#ifdef QMAJIK_NATIVE_DATA_C041
#define input_wipe_offset (*(int near *)QMAJIK_ND000_ADDRESS(272))
#define input_wipe_segment (*(int near *)QMAJIK_ND000_ADDRESS(274))
#define input_view_top (*(int near *)QMAJIK_ND000_ADDRESS(276))
#define input_view_left (*(int near *)QMAJIK_ND000_ADDRESS(278))
#define input_scroll_margin (*(int near *)QMAJIK_ND000_ADDRESS(284))
#define map_cells (*(char far * near *)QMAJIK_ND000_ADDRESS(315))
#define input_glyph_char (*(char near *)QMAJIK_ND000_ADDRESS(96))
#define quit_question ((char near *)QMAJIK_ND000_ADDRESS(1063))
#define broken_stairs_message ((char near *)QMAJIK_ND000_ADDRESS(1085))
#define run_prompt ((char near *)QMAJIK_ND000_ADDRESS(1081))
#define overspeed_message ((char near *)QMAJIK_ND000_ADDRESS(1000))
#define die_or_wait_question ((char near *)QMAJIK_ND000_ADDRESS(1024))
#define help_hint_message ((char near *)QMAJIK_ND000_ADDRESS(1110))
#else
int input_wipe_offset;      /* 0x40680: the wipe-image far pointer, */
int input_wipe_segment;     /*   pushed word-wise as putimage's image */
int input_view_top;         /* 0x40684: first map row the view shows */
int input_view_left;        /* 0x40686: first map column shown */
int input_scroll_margin;    /* 0x4068C: view edge margin */
char far *map_cells;        /* 0x406AB: the glyph/flags terrain grid */
char input_glyph_char;      /* 0x405D0: one-character glyph draw string */

char quit_question[] = "Really Quit?(y/n)";
char broken_stairs_message[] = "these stairs are broken!";
char run_prompt[] = "run";
char overspeed_message[] = "your speed is over 27!!";
char die_or_wait_question[] = "die or wait out infinity?...die? (y/n)";
char help_hint_message[] = "? for help";
#endif

/* The player's turn (MAJIK+0x5E06): warns and offers death past speed
   27, blinks the hero's cursor between keys, then dispatches one
   command. Arrow keys step (keypad directions; scrambled to a random
   step by a kind-0x89 effect on the hero's chain); digits pan the view;
   Ins recentres on the hero; Del and '.' rest; 'r' starts a directed
   run (a kind-0x1a, tag-0x414 effect). Loops until a command spends the
   turn. */
int player_input_loop(char far *actor)
{
    long run_effect;
    int key;
    int run_direction;
    int movement_scrambled;
    int scratch;
    register int turn_spent;
    register int acted;

    movement_scrambled = 0;
    acted = 0;
    if (random_below(0x14) < 8 &&
        (scratch = pace_after_effects(actor)) > 0x1b) {
        scratch = 0;
        while (scratch != 'y' && scratch != 'n') {
            write_message_line(overspeed_message);
            write_message_line(die_or_wait_question);
            scratch = read_key_code();
        }
        if (scratch == 'y')
            draw_six_line_panel();
    }

    draw_time();
    /* A kind-0x89 effect on the hero's own chain (+0x08) scrambles
       every directed step. */
    if (find_record_by_kind(*(long far *)((char far *)actor + 8), 0x89) != 0)
        movement_scrambled = 1;
    if (actor_is_animating(actor) == 0)
        animate_targeting(BYTE_AT(actor, 0x2b), BYTE_AT(actor, 0x2c),
                          0, input_scroll_margin, BYTE_AT(actor, 0x2e));
    refresh_actor_view_edges(actor);
    moveto(
        (BYTE_AT(actor, 0x2b) - input_view_top + 1) * input_step_across,
        (BYTE_AT(actor, 0x2c) - input_view_left + 1) * input_step_down);

    do {
        turn_spent = 0;
        if (actor_is_animating(actor) != 0) {
            /* Blink the hero while no key is waiting: wipe the square,
               spin, redraw its glyph, spin again. */
            while (bioskey(1) == 0) {
                moveto(
                    (BYTE_AT(actor, 0x2b) - input_view_top + 1) * input_step_across,
                    (BYTE_AT(actor, 0x2c) - input_view_left + 1) * input_step_down);
                putimage(
                    (BYTE_AT(actor, 0x2b) - input_view_top + 1) * input_step_across,
                    (BYTE_AT(actor, 0x2c) - input_view_left + 1) * input_step_down,
                    input_wipe_offset, input_wipe_segment, 0);
                for (scratch = 0; scratch < first_cursor_delay; ++scratch)
                    ;
                moveto(
                    (BYTE_AT(actor, 0x2b) - input_view_top + 1) * input_step_across,
                    (BYTE_AT(actor, 0x2c) - input_view_left + 1) * input_step_down);
                if ((input_glyph_char = *(char far *)(
                         map_cells + (unsigned)BYTE_AT(actor, 0x2b) * 100U +
                         (unsigned)BYTE_AT(actor, 0x2c) * 2U)) != ' ')
                    draw_game_text(0, &input_glyph_char);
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
            turn_spent = 0;
            goto command_done;
        case 'n': turn_spent = action_n(actor); goto command_done;
        case 'p': turn_spent = action_p(actor); goto interacted;
        case 't': turn_spent = action_t(actor); goto interacted;
        case 'R': turn_spent = action_r_upper(actor); goto interacted;
        case 'E': turn_spent = action_e_upper(actor); goto interacted;
        case 'B': turn_spent = action_b(actor); goto interacted;
        case 'k': turn_spent = action_k(actor); goto interacted;
        case 'j': turn_spent = action_j(actor); goto interacted;
        case 'I': turn_spent = action_i_upper(actor); goto interacted;
        case 'w': turn_spent = action_w(actor); goto interacted;
        case 'W': turn_spent = action_w_upper(actor); goto command_done;
        case 'T': turn_spent = action_t_upper(actor); goto interacted;
        case 'Y': turn_spent = yell_at_tamed_monster(actor); goto command_done;
        case 'z': turn_spent = action_z(actor); goto interacted;
        case 'o': turn_spent = action_o(actor); goto interacted;
        case 'q': turn_spent = action_q(actor); goto interacted;
        case 'i': action_i(actor); goto command_done;
        case 'P': turn_spent = action_p_upper(actor); goto command_done;
        case 'r':
            write_message_line(run_prompt);
            run_direction = choose_actor_direction(actor);
            if (run_direction == 0)
                goto command_done;
            run_effect = prepend_effect_record(actor, 0x1a, 0, run_direction, 0x414, 0x69);
            update_actor_directed_walk(actor, run_effect);
            goto action_completed;
        case 'c': turn_spent = action_c(actor); goto interacted;
        case 'C': turn_spent = action_c_upper(actor); goto interacted;
        case 's': turn_spent = action_s(actor); goto interacted;
        case 'x': turn_spent = action_x(actor); goto command_done;
        case 'S': action_s_upper(actor); goto command_done;
        case 'O': action_o_upper(); goto command_done;
        case 'g': turn_spent = action_g(actor); goto interacted;
        case 'e': action_e(actor); goto command_done;
        case 'd': turn_spent = action_d(actor); goto interacted;
        case 'D': turn_spent = action_d_upper(actor); goto interacted;
interacted:
            acted = 1;
            goto command_done;
        case 'H': turn_spent = action_h(actor); goto command_done;
        /* Arrow/keypad steps: Home, End, PgUp, PgDn, Left, Right, Up,
           Down onto keypad directions 7/1/9/3/4/6/8/2. */
        case 0x147: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, 7); goto action_completed;
        case 0x14f: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, 1); goto action_completed;
        case 0x149: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, 9); goto action_completed;
        case 0x151: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, 3); goto action_completed;
        case 0x14b: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, 4); goto action_completed;
        case 0x14d: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, 6); goto action_completed;
        case 0x148: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, 8); goto action_completed;
        case 0x150: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, 2); goto action_completed;
        /* Digits pan the view (rows by ten, columns by five) without
           spending the turn. */
        case '7':
            input_view_top = input_view_top + -10;
            goto pan_up;
        case '1':
            input_view_top = input_view_top + -10;
            goto pan_down;
        case '9':
            input_view_top = input_view_top + 10;
pan_up:
            input_view_top = clamp_view_x(input_view_top);
        case '8':
            input_view_left = input_view_left + -5;
            goto clamp_y;
        case '3':
            input_view_top = input_view_top + 10;
pan_down:
            input_view_top = clamp_view_x(input_view_top);
        case '2':
            input_view_left = input_view_left + 5;
            goto clamp_y;
        case '4':
            input_view_top = input_view_top + -10;
            goto clamp_x;
        case '6':
            input_view_top = input_view_top + 10;
clamp_x:
            input_view_top = clamp_view_x(input_view_top);
            goto redraw;
        case 0x2e:   /* '.' rest */
            update_actor_rest(actor);
            acted = 1;
            goto action_completed;
        case '<':
            turn_spent = 0;
            write_message_line(broken_stairs_message);
            goto command_done;
        case '>':
            write_message_line(broken_stairs_message);
            turn_spent = 0;
            goto command_done;
        case 0x153:  /* Del: rest */
            update_actor_rest(actor);
action_completed:
            turn_spent = 1;
            goto command_done;
        case 0x152:  /* Ins: recentre the view on the hero */
            input_view_top = BYTE_AT(actor, 0x2b) - 12;
            input_view_top = clamp_view_x(input_view_top);
            input_view_left = BYTE_AT(actor, 0x2c) - 8;
clamp_y:
            input_view_left = clamp_view_y(input_view_left);
redraw:
            redraw_view(input_view_top, input_view_left, 0);
            goto command_done;
        case '?':
            help_screen();
            goto command_done;
        case 0x1b:
            break;
        default:
            write_message_line(help_hint_message);
            break;
        }
        goto command_done;

command_done:
        if (acted)
            refresh_creature_panel(actor);
        if (key == 0x147 || key == 0x14f || key == 0x149 || key == 0x151 ||
            key == 0x14b || key == 0x14d || key == 0x148 || key == 0x150 ||
            key == 0x14 || key == 0x2e)
            animate_targeting(BYTE_AT(actor, 0x2b), BYTE_AT(actor, 0x2c),
                              key, input_scroll_margin, BYTE_AT(actor, 0x2e));
    } while (turn_spent != 1);
    return 0;
}
