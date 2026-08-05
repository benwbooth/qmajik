#include "qapi.h"
#include "qconst.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x05E06 (0C2D:1C36).
 *
 * Runs the player's keyboard-driven action loop and dispatches the original
 * sparse command table without assembly escape hatches.
 */

enum input_actor_layout {
    INPUT_ACTOR_EFFECTS_OFFSET = 8,
    INPUT_ACTOR_ROW_OFFSET = 43,
    INPUT_ACTOR_COLUMN_OFFSET = 44,
    INPUT_ACTOR_GLYPH_OFFSET = 46
};

enum input_key_code {
    INPUT_KEY_CTRL_T = 20,
    INPUT_KEY_ESCAPE = 27,
    INPUT_KEY_HOME = 327,
    INPUT_KEY_UP = 328,
    INPUT_KEY_PAGE_UP = 329,
    INPUT_KEY_LEFT = 331,
    INPUT_KEY_RIGHT = 333,
    INPUT_KEY_END = 335,
    INPUT_KEY_DOWN = 336,
    INPUT_KEY_PAGE_DOWN = 337,
    INPUT_KEY_INSERT = 338,
    INPUT_KEY_DELETE = 339
};

enum input_rule {
    INPUT_OVERSPEED_WARNING_ROLL = 20,
    INPUT_OVERSPEED_WARNING_LIMIT = 8,
    INPUT_OVERSPEED_PACE = 27,
    INPUT_VIEW_ROW_PAN = 10,
    INPUT_VIEW_COLUMN_PAN = 5,
    INPUT_VIEW_HERO_ROW_OFFSET = 12,
    INPUT_VIEW_HERO_COLUMN_OFFSET = 8,
    INPUT_BIOS_KEY_READY = 1,
    INPUT_RUN_DIRECTION_EFFECT = 26,
    INPUT_RUN_DIRECTION_HANDLER = 105
};

enum input_game_data_offset {
    INPUT_GLYPH_TEXT_OFFSET = 96,
    INPUT_WIPE_POINTER_OFFSET = 272,
    INPUT_WIPE_SEGMENT_OFFSET = 274,
    INPUT_VIEW_TOP_OFFSET = 276,
    INPUT_VIEW_LEFT_OFFSET = 278,
    INPUT_SCROLL_MARGIN_OFFSET = 284,
    INPUT_MAP_CELLS_OFFSET = 315,
    INPUT_OVERSPEED_MESSAGE_OFFSET = 1000,
    INPUT_DIE_OR_WAIT_QUESTION_OFFSET = 1024,
    INPUT_QUIT_QUESTION_OFFSET = 1063,
    INPUT_RUN_PROMPT_OFFSET = 1081,
    INPUT_BROKEN_STAIRS_MESSAGE_OFFSET = 1085,
    INPUT_HELP_HINT_MESSAGE_OFFSET = 1110
};

/* These pointer offsets retain their original unsigned type because Turbo C
   uses 16-bit int arithmetic. */
#define INPUT_STEP_ACROSS_OFFSET 26U
#define INPUT_STEP_DOWN_OFFSET 50U
#define INPUT_FIRST_CURSOR_DELAY_BACK_OFFSET 2401U
#define INPUT_SECOND_CURSOR_DELAY_BACK_OFFSET 2399U

/* Square pixel steps from the presentation context (0x522CB/0x522E3). */
#define input_step_across \
    (*(int far *)((unsigned char far *)&video_class + INPUT_STEP_ACROSS_OFFSET))
#define input_step_down \
    (*(int far *)((unsigned char far *)&video_class + INPUT_STEP_DOWN_OFFSET))
/* Cursor-blink spin counts in the display setup block (0x51950/0x51952). */
#define first_cursor_delay \
    (*(int far *)((unsigned char far *)&video_class - INPUT_FIRST_CURSOR_DELAY_BACK_OFFSET))
#define second_cursor_delay \
    (*(int far *)((unsigned char far *)&video_class - INPUT_SECOND_CURSOR_DELAY_BACK_OFFSET))

/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int pace_after_effects();     /* the creature's pace/speed */
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern unsigned read_key_code(void);
#endif
#ifndef __clang__
extern void clear_message_area(void);
#endif
#ifndef __clang__
extern void draw_six_line_panel(void);
#endif
#ifndef __clang__
extern void draw_time(void);
#endif
#ifdef QMAJIK_VIEW_TRANSLATION_UNIT
/* actor_is_animating really asks whether the hero is on screen. */
#define actor_is_animating(actor)                                      \
    record_is_in_view((qmajik_actor far *)(actor))
#define animate_targeting adjust_scrolling_view
#else
#ifndef __clang__
extern int actor_is_animating(char far *actor);
#endif
#ifndef __clang__
extern void animate_targeting(int row, int column, int key, int mode,
                              unsigned char style);
#endif
#endif
#ifndef __clang__
extern void refresh_actor_view_edges();
#endif
#ifndef __clang__
extern unsigned bioskey(int mode);
#endif
#ifndef __clang__
extern int prepare_direction(char far *actor, int scrambled);
#endif
#ifdef QMAJIK_VIEW_TRANSLATION_UNIT
/* coreutil.c's clamp_panel_column caps a view row at 76 and
   clamp_panel_row a view column at 34 (the names there are swapped). */
#define clamp_view_x clamp_panel_column
#define clamp_view_y clamp_panel_row
#define redraw_view redraw_map_viewport
#else
#ifndef __clang__
extern int clamp_view_x(int map_row);
#endif
#ifndef __clang__
extern int clamp_view_y(int map_column);
#endif
#ifndef __clang__
extern void redraw_view(int x, int y, int mode);
#endif
#endif
#ifndef __clang__
extern void update_actor_rest(char far *actor);
#endif

#ifndef __clang__
extern int bash_direction(char far *actor);
#endif
#ifndef __clang__
extern int cast_spell(char far *actor);
#endif
#ifndef __clang__
extern int drop_item(char far *actor);
#endif
#ifndef __clang__
extern int list_equipment(char far *actor);
#endif
#ifndef __clang__
extern int get_item_from_pack(char far *actor);
#endif
#ifndef __clang__
extern int parley_with_monster(char far *actor);
#endif
#ifndef __clang__
extern int list_pack(char far *actor);
#endif
#ifndef __clang__
extern int jump_actor(char far *actor);
#endif
#ifndef __clang__
extern int kick_direction(char far *actor);
#endif
#ifndef __clang__
extern int name_target(char far *actor);
#endif
#ifndef __clang__
extern int operate_adjacent_object(char far *actor);
#endif
#ifndef __clang__
extern int pick_up_item(char far *actor);
#endif
#ifndef __clang__
extern int stow_held_item(char far *actor);
#endif
#ifndef __clang__
extern int quaff_item(char far *actor);
#endif
#ifndef __clang__
extern int action_r(char far *actor);
#endif
#ifndef __clang__
extern int search_surroundings(char far *actor);
#endif
#ifndef __clang__
extern int throw_item(char far *actor);
#endif
#ifndef __clang__
extern int wear_item(char far *actor);
#endif
#ifndef __clang__
extern int examine_map_cell(char far *actor);
#endif
#ifndef __clang__
extern int action_y(char far *actor);
#endif
#ifndef __clang__
extern int zap_held_wand(char far *actor);
#endif
#ifndef __clang__
extern int pray_or_sacrifice(char far *actor);
#endif
#ifndef __clang__
extern int disarm_trap(char far *actor);
#endif
#ifndef __clang__
extern int eat_item(char far *actor);
#endif
#ifndef __clang__
extern int invoke_item_or_ability(char far *actor);
#endif
#ifndef __clang__
extern int open_options_menu(void);
#endif
#ifndef __clang__
extern int read_scroll(char far *actor);
#endif
#ifndef __clang__
extern int show_monster_status(char far *actor);
#endif
#ifndef __clang__
extern int take_off_item(char far *actor);
#endif
#ifndef __clang__
extern int appraise_actor(char far *actor);
#endif
#ifndef __clang__
extern int yell_at_tamed_monster(char far *actor);
#endif
#ifndef __clang__
extern void update_actor_directed_walk(char far *actor, long action);
#endif
#ifndef __clang__
extern int choose_actor_direction(char far *actor);
#endif
#ifndef QMAJIK_VIEW_TRANSLATION_UNIT
#ifndef __clang__
extern void help_screen(void);
#endif
#endif

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define input_wipe_offset (*(int near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_WIPE_POINTER_OFFSET))
#define input_wipe_segment (*(int near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_WIPE_SEGMENT_OFFSET))
#define input_view_top (*(int near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_VIEW_TOP_OFFSET))
#define input_view_left (*(int near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_VIEW_LEFT_OFFSET))
#define input_scroll_margin (*(int near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_SCROLL_MARGIN_OFFSET))
#define map_cells (*(char far * near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_MAP_CELLS_OFFSET))
#define input_glyph_char (*(char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_GLYPH_TEXT_OFFSET))
#define quit_question ((char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_QUIT_QUESTION_OFFSET))
#define broken_stairs_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_BROKEN_STAIRS_MESSAGE_OFFSET))
#define run_prompt ((char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_RUN_PROMPT_OFFSET))
#define overspeed_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_OVERSPEED_MESSAGE_OFFSET))
#define die_or_wait_question ((char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_DIE_OR_WAIT_QUESTION_OFFSET))
#define help_hint_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_HELP_HINT_MESSAGE_OFFSET))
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
    int pace_or_response;
    register int turn_spent;
    register int acted;

    movement_scrambled = 0;
    acted = 0;
    if (random_below(INPUT_OVERSPEED_WARNING_ROLL) <
            INPUT_OVERSPEED_WARNING_LIMIT &&
        (pace_or_response = pace_after_effects(actor)) >
            INPUT_OVERSPEED_PACE) {
        pace_or_response = 0;
        while (pace_or_response != 'y' && pace_or_response != 'n') {
            write_message_line(overspeed_message);
            write_message_line(die_or_wait_question);
            pace_or_response = read_key_code();
        }
        if (pace_or_response == 'y')
            draw_six_line_panel();
    }

    draw_time();
    /* A kind-0x89 effect on the hero's own chain (+0x08) scrambles
       every directed step. */
    if (find_record_by_kind(
            *(long far *)((char far *)actor + INPUT_ACTOR_EFFECTS_OFFSET),
            QMAJIK_EFFECT_CONFUSION) != 0)
        movement_scrambled = 1;
    if (actor_is_animating(actor) == 0)
        animate_targeting(QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET),
                          QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET), 0,
                          input_scroll_margin,
                          QMAJIK_BYTE_AT(actor, INPUT_ACTOR_GLYPH_OFFSET));
    refresh_actor_view_edges(actor);
    moveto(
        (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET) - input_view_top + 1) *
            input_step_across,
        (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET) - input_view_left + 1) *
            input_step_down);

    do {
        turn_spent = 0;
        if (actor_is_animating(actor) != 0) {
            /* Blink the hero while no key is waiting: wipe the square,
               spin, redraw its glyph, spin again. */
            while (bioskey(INPUT_BIOS_KEY_READY) == 0) {
                moveto(
                    (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET) -
                         input_view_top + 1) * input_step_across,
                    (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET) -
                         input_view_left + 1) * input_step_down);
                putimage(
                    (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET) -
                         input_view_top + 1) * input_step_across,
                    (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET) -
                         input_view_left + 1) * input_step_down,
                    input_wipe_offset, input_wipe_segment, 0);
                for (pace_or_response = 0; pace_or_response < first_cursor_delay; ++pace_or_response)
                    ;
                moveto(
                    (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET) -
                         input_view_top + 1) * input_step_across,
                    (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET) -
                         input_view_left + 1) * input_step_down);
                if ((input_glyph_char = *(char far *)(
                         map_cells +
                         (unsigned)QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET) *
                             QMAJIK_TERRAIN_ROW_BYTES +
                         (unsigned)QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET) *
                             QMAJIK_TERRAIN_CELL_BYTES)) != ' ')
                    draw_game_text(0, &input_glyph_char);
                for (pace_or_response = 0; pace_or_response < second_cursor_delay; ++pace_or_response)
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
        case 'n': turn_spent = name_target(actor); goto command_done;
        case 'p': turn_spent = pick_up_item(actor); goto interacted;
        case 't': turn_spent = throw_item(actor); goto interacted;
        case 'R': turn_spent = read_scroll(actor); goto interacted;
        case 'E': turn_spent = eat_item(actor); goto interacted;
        case 'B': turn_spent = bash_direction(actor); goto interacted;
        case 'k': turn_spent = kick_direction(actor); goto interacted;
        case 'j': turn_spent = jump_actor(actor); goto interacted;
        case 'I': turn_spent = invoke_item_or_ability(actor); goto interacted;
        case 'w': turn_spent = wear_item(actor); goto interacted;
        case 'W': turn_spent = appraise_actor(actor); goto command_done;
        case 'T': turn_spent = take_off_item(actor); goto interacted;
        case 'Y': turn_spent = yell_at_tamed_monster(actor); goto command_done;
        case 'z': turn_spent = zap_held_wand(actor); goto interacted;
        case 'o': turn_spent = operate_adjacent_object(actor); goto interacted;
        case 'q': turn_spent = quaff_item(actor); goto interacted;
        case 'i': list_pack(actor); goto command_done;
        case 'P': turn_spent = stow_held_item(actor); goto command_done;
        case 'r':
            write_message_line(run_prompt);
            run_direction = choose_actor_direction(actor);
            if (run_direction == 0)
                goto command_done;
            run_effect = prepend_effect_record(
                actor, INPUT_RUN_DIRECTION_EFFECT, 0, run_direction,
                QMAJIK_TAG_ACTION_PHASE, INPUT_RUN_DIRECTION_HANDLER);
            update_actor_directed_walk(actor, run_effect);
            goto action_completed;
        case 'c': turn_spent = cast_spell(actor); goto interacted;
        case 'C': turn_spent = pray_or_sacrifice(actor); goto interacted;
        case 's': turn_spent = search_surroundings(actor); goto interacted;
        case 'x': turn_spent = examine_map_cell(actor); goto command_done;
        case 'S': show_monster_status(actor); goto command_done;
        case 'O': open_options_menu(); goto command_done;
        case 'g': turn_spent = get_item_from_pack(actor); goto interacted;
        case 'e': list_equipment(actor); goto command_done;
        case 'd': turn_spent = drop_item(actor); goto interacted;
        case 'D': turn_spent = disarm_trap(actor); goto interacted;
interacted:
            acted = 1;
            goto command_done;
        case 'H': turn_spent = parley_with_monster(actor); goto command_done;
        /* Arrow/keypad steps: Home, End, PgUp, PgDn, Left, Right, Up,
           Down onto keypad directions 7/1/9/3/4/6/8/2. */
        case INPUT_KEY_HOME: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_NORTHWEST); goto action_completed;
        case INPUT_KEY_END: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_SOUTHWEST); goto action_completed;
        case INPUT_KEY_PAGE_UP: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_NORTHEAST); goto action_completed;
        case INPUT_KEY_PAGE_DOWN: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_SOUTHEAST); goto action_completed;
        case INPUT_KEY_LEFT: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_WEST); goto action_completed;
        case INPUT_KEY_RIGHT: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_EAST); goto action_completed;
        case INPUT_KEY_UP: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_NORTH); goto action_completed;
        case INPUT_KEY_DOWN: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_SOUTH); goto action_completed;
        /* Digits pan the view (rows by ten, columns by five) without
           spending the turn. */
        case '7':
            input_view_top = input_view_top + -INPUT_VIEW_ROW_PAN;
            goto pan_up;
        case '1':
            input_view_top = input_view_top + -INPUT_VIEW_ROW_PAN;
            goto pan_down;
        case '9':
            input_view_top = input_view_top + INPUT_VIEW_ROW_PAN;
pan_up:
            input_view_top = clamp_view_x(input_view_top);
        case '8':
            input_view_left = input_view_left + -INPUT_VIEW_COLUMN_PAN;
            goto clamp_y;
        case '3':
            input_view_top = input_view_top + INPUT_VIEW_ROW_PAN;
pan_down:
            input_view_top = clamp_view_x(input_view_top);
        case '2':
            input_view_left = input_view_left + INPUT_VIEW_COLUMN_PAN;
            goto clamp_y;
        case '4':
            input_view_top = input_view_top + -INPUT_VIEW_ROW_PAN;
            goto clamp_x;
        case '6':
            input_view_top = input_view_top + INPUT_VIEW_ROW_PAN;
clamp_x:
            input_view_top = clamp_view_x(input_view_top);
            goto redraw;
        case '.':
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
        case INPUT_KEY_DELETE:
            update_actor_rest(actor);
action_completed:
            turn_spent = 1;
            goto command_done;
        case INPUT_KEY_INSERT:
            input_view_top = QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET) -
                INPUT_VIEW_HERO_ROW_OFFSET;
            input_view_top = clamp_view_x(input_view_top);
            input_view_left = QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET) -
                INPUT_VIEW_HERO_COLUMN_OFFSET;
clamp_y:
            input_view_left = clamp_view_y(input_view_left);
redraw:
            redraw_view(input_view_top, input_view_left, 0);
            goto command_done;
        case '?':
            help_screen();
            goto command_done;
        case INPUT_KEY_ESCAPE:
            break;
        default:
            write_message_line(help_hint_message);
            break;
        }
        goto command_done;

command_done:
        if (acted)
            refresh_creature_panel(actor);
        if (key == INPUT_KEY_HOME || key == INPUT_KEY_END ||
            key == INPUT_KEY_PAGE_UP || key == INPUT_KEY_PAGE_DOWN ||
            key == INPUT_KEY_LEFT || key == INPUT_KEY_RIGHT ||
            key == INPUT_KEY_UP || key == INPUT_KEY_DOWN ||
            key == INPUT_KEY_CTRL_T || key == '.')
            animate_targeting(QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET),
                              QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET),
                              key, input_scroll_margin,
                              QMAJIK_BYTE_AT(actor, INPUT_ACTOR_GLYPH_OFFSET));
    } while (turn_spent != 1);
    return 0;
}
