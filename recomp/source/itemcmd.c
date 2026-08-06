#define QMAJIK_TURBO_CALL_HEADER "itccall.h"
#include "qconst.h"
/* Item-selection, movement, and invocation commands (segment C1BBC). */

#define QMAJIK_FAR_STRING_IMPLEMENTATION 1
/* ===== Begin inlined source: ITCMDATA.C ===== */
/* Item-command menu and message data recovered from MAJIK.EXE. */
/* This is serialized data, so byte-image literals stay hexadecimal;
   pointer slots remain real linker fixups and carry stable ordinals. */
#include "itcdata.h"
item_command_data_layout item_command_data = {
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    },
    (void far *)itcmd_text_strength,
    {
        0x00, 0x00,
    },
    (void far *)itcmd_text_dexterity,
    {
        0x00, 0x00,
    },
    (void far *)itcmd_text_intelligence,
    {
        0x00, 0x00,
    },
    (void far *)itcmd_text_wisdom,
    {
        0x00, 0x00,
    },
    (void far *)itcmd_text_constitution,
    {
        0x00, 0x00,
    },
    (void far *)itcmd_text_charisma,
    {
        0x00, 0x00,
    },
};

char itcmd_no_applicable_objects[] = "no applicable objects";
char itcmd_applicable_object_prompt[] = "Which one: ";
char itcmd_menu_line_format[] = "%s%s";
char itcmd_menu_prompt_separator[] = " [";
char itcmd_menu_range_separator[] = " - ";
char itcmd_menu_more_marker[] = ", <SPACE> next page, - previous page,";
char itcmd_menu_prompt_suffix[] = " <ESC> ] ";
char itcmd_target_prompt[] = "arrows to pick, Enter to select or <esc>";
char itcmd_target_cursor_text[] = "+";
char itcmd_player_less_hungry[] = "you are less hungry";
char itcmd_actor_less_hungry[] = "it is less hungry";
char itcmd_player_chokes[] = "you choke over your food";
char itcmd_actor_chokes[] = "it chokes over its food";
char itcmd_heimlich_message[] = "Who's Heimlich...?";
char itcmd_player_coughs[] = "you cough up the food";
char itcmd_actor_coughs[] = "it coughs up the food";
char itcmd_player_bloated[] = "you are bloated from self-indulgence";
char itcmd_actor_bloated[] = "it is bloated";
char itcmd_player_stuffed[] = "you are stuffed";
char itcmd_actor_stuffed[] = "it is stuffed";
char itcmd_food_effect_message[] = "the effects of food abuse wear off";
char itcmd_fungus_dead_player[] = "you starve to death";
char itcmd_fungus_dead_owner[] = "your tame monster starves to death";
char itcmd_fungus_low_player[] = "you are starving to death";
char itcmd_fungus_low_owner[] = "your tame monster is starving to death";
char itcmd_fungus_growing_player[] = "you are famished";
char itcmd_fungus_growing_owner[] = "your tame monster is famished";
char itcmd_fungus_spreading_player[] = "you are weak from hunger";
char itcmd_fungus_spreading_owner[] = "your tame monster is weak from hunger";
char itcmd_fungus_high_player[] = "you are very hungry";
char itcmd_fungus_high_owner[] = "your tame monster is very hungry";
char itcmd_fungus_final_player[] = "you are hungry";
char itcmd_fungus_final_owner[] = "your tame monster is hungry";
char itcmd_pool_out_of_memory[] = "out of memory";
char itcmd_action_wu_no_monster[] = "can't see a monster there!";
char itcmd_action_wu_weight[] = "he weighs %d lbs";
char itcmd_action_wu_capacity[] = "he can carry %d lbs";
char itcmd_text_strength[] = "strength";
char itcmd_text_dexterity[] = "dexterity";
char itcmd_text_intelligence[] = "intelligence";
char itcmd_text_wisdom[] = "wisdom";
char itcmd_text_constitution[] = "constitution";
char itcmd_text_charisma[] = "charisma";
char itcmd_quaff_confused[] = "too confused to quaff!";
char itcmd_quaff_fountain_prompt[] = "drink from fountain? (y/n)";
char itcmd_quaff_prefix[] = "You drink the";
char itcmd_quaff_twitch[] = "your hands twitch";
char itcmd_quaff_nothing[] = "Nothing quaffed";
char itcmd_quaff_no_hands[] = "You have no hands!";
char itcmd_invoke_confused[] = "too confused to invoke!";
char itcmd_innate_none_available[] = "nothing to invoke";
char itcmd_invoke_select_prompt[] = "Invoke what? ";
char itcmd_innate_none_selected[] = "Nothing invoked";
char itcmd_innate_not_enough_mana[] = "not enuff mana!";
char itcmd_innate_missing_handler[] = "inv1";
char itcmd_invoke_prompt[] = "Invoke (i)tem or (a)bility or <ESC>? ";
char itcmd_invoke_ability_suffix[] = "intrinsic ability";
char itcmd_invoke_nothing_available[] = "nothing to invoke!";
char itcmd_invoke_nothing_selected[] = "nothing invoked";
char itcmd_invoke_missing_handler[] = "inv9";
/* ===== End inlined source: ITCMDATA.C ===== */

/* ===== Begin inlined source: objsel.c ===== */
#include "qapi.h"
#include "itcdata.h"
#include "actors.h"
#include "menus.h"
/* Applicable carried-object selector recovered from MAJIK.EXE. */

extern int menu_list_count;
extern char far *right_hand_name;
extern char far *left_hand_name;
extern unsigned char far menu_display_data;
#define menu_list_count \
    QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
#define right_hand_name \
    (*(char far * far *) \
         (&menu_display_data + QMAJIK_MENU_RIGHT_HAND_LABEL_OFFSET))
#define left_hand_name \
    (*(char far * far *) \
         (&menu_display_data + QMAJIK_MENU_LEFT_HAND_LABEL_OFFSET))


/* List what the actor could apply -- the wielded items first, then
   every pack item not buried in a pile -- and put the choice to the
   menu ("Which one: "). A single candidate is returned without asking;
   none at all reports "no applicable objects". The kind argument is
   never read. */
qmajik_item far *select_applicable_object(
    qmajik_actor far *actor, int selection_kind)
{
    qmajik_item far *item;
    qmajik_item far *choice;

    clear_screen_entries();
    if (actor->equipment_slots != 0) {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != 0) {
            add_text_list_entry(
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT],
                right_hand_name);
            choice = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != 0 &&
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] !=
                actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT] &&
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] !=
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]) {
            add_text_list_entry(
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT],
                left_hand_name);
            choice = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
        }
    }

    if (actor->inventory != 0) {
        item = actor->inventory;
        while (item != 0) {
            if ((item->flags & QMAJIK_ITEM_IN_PILE) == 0)
                add_text_list_entry(item, 0);
            choice = item;
            /* Step past items fastened onto this one. */
            while (item->next != 0 &&
                   (item->flags & QMAJIK_ITEM_CHAINED) != 0)
                item = item->next;
            if (item != 0)
                item = item->next;
        }
    }

    if (menu_list_count == 0) {
        write_message_line(itcmd_no_applicable_objects);
        return 0;
    }
    if (menu_list_count == 1)
        return choice;
    item = pick_menu_object(itcmd_applicable_object_prompt);
    return item;
}

#undef menu_list_count
#undef right_hand_name
#undef left_hand_name
/* ===== End inlined source: objsel.c ===== */
/* ===== Begin inlined source: menupick.c ===== */
#include "qapi.h"
#include "itcdata.h"
#include "menus.h"
/* Paginated keyed-object menu recovered from MAJIK.EXE. */

enum object_menu_rule {
    OBJECT_MENU_PAGE_ENTRIES = 14,
    OBJECT_MENU_FIRST_ROW = 1,
    OBJECT_MENU_CHARACTER_HEIGHT_DIVISOR = 2,
    OBJECT_MENU_ROW_PADDING = 5,
    OBJECT_MENU_ESCAPE_KEY = 27,
    OBJECT_MENU_NEXT_PAGE_KEY = ' ',
    OBJECT_MENU_PREVIOUS_PAGE_KEY = '-'
};

extern qmajik_menu_entry menu_entries[];
extern int menu_entry_count;
extern char far *menu_boundary_names[];
extern unsigned char video_class;
extern char far shared_message_buffer[];
#define menu_display                                          \
    (*(qmajik_display_runtime far *)                          \
          ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define menu_text_buffer shared_message_buffer
extern unsigned char far menu_display_data;
#define menu_entries \
    ((qmajik_menu_entry far *) \
         (&menu_display_data + QMAJIK_MENU_ENTRY_DATA_OFFSET))
#define menu_entry_count \
    QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
#define menu_boundary_names \
    ((char far * far *) \
         (&menu_display_data + QMAJIK_MENU_LABEL_DATA_OFFSET))


/* The linked prompt pieces read, in the original data: "%s%s", " [",
   " - ", ", <SPACE> next page, - previous page,", and " <ESC> ] ". */

/* Draw the collected menu entries a page at a time (entries first
   through last, paged by fourteen with SPACE and '-'), prompt with the
   page's first and last selection letters, and return the record whose
   letter was pressed -- null when none matches or ESC backed out. */
void far *pick_menu_object(char far *prompt)
{
    int search_index;
    int entry_index;
    int row_number;
    void far *selection;
    unsigned char key;
    register int first_entry;
    register int last_entry;

    if (menu_entry_count == 0)
        return 0;

    key = 0;
    first_entry = 0;
    last_entry = menu_entry_count > OBJECT_MENU_PAGE_ENTRIES
        ? OBJECT_MENU_PAGE_ENTRIES : menu_entry_count - 1;

    while (key != OBJECT_MENU_ESCAPE_KEY) {
        cleardevice();
        draw_layered_viewport_border();
        row_number = OBJECT_MENU_FIRST_ROW;
        entry_index = first_entry;
        while (entry_index < last_entry + 1) {
            if (menu_entries[entry_index].target.record != 0) {
                /* The label (starting at its selection letter), then
                   the record's display name. */
                sprintf(menu_text_buffer, itcmd_menu_line_format,
                        (char far *)&menu_entries[entry_index],
                        format_item_display_name(
                            menu_entries[entry_index].target.record));
                /* Successive lines sit half a character height plus
                   five pixels apart, one square step down the page. */
                draw_game_text_at(menu_display.text_colour,
                                  menu_display.cell_width,
                                  (menu_display.character_height /
                                       OBJECT_MENU_CHARACTER_HEIGHT_DIVISOR +
                                   OBJECT_MENU_ROW_PADDING) *
                                      row_number++ + menu_display.cell_height,
                                  menu_text_buffer);
            }
            entry_index++;
        }

        strcpy(menu_text_buffer, prompt);
        strcat(menu_text_buffer, itcmd_menu_prompt_separator);
        strcat(menu_text_buffer, menu_boundary_names[first_entry]);
        strcat(menu_text_buffer, itcmd_menu_range_separator);
        strcat(menu_text_buffer, menu_boundary_names[last_entry]);
        if (menu_entry_count > OBJECT_MENU_PAGE_ENTRIES)
            strcat(menu_text_buffer, itcmd_menu_more_marker);
        strcat(menu_text_buffer, itcmd_menu_prompt_suffix);
        write_message_line(menu_text_buffer);
        key = read_and_echo_key();
        if (key == OBJECT_MENU_ESCAPE_KEY)
            break;
        if (key == OBJECT_MENU_NEXT_PAGE_KEY &&
            menu_entry_count > OBJECT_MENU_PAGE_ENTRIES) {
            if (last_entry + OBJECT_MENU_PAGE_ENTRIES <=
                menu_entry_count - 1) {
                last_entry += OBJECT_MENU_PAGE_ENTRIES;
                first_entry += OBJECT_MENU_PAGE_ENTRIES;
            }
            else {
                last_entry = menu_entry_count - 1;
                first_entry = last_entry - OBJECT_MENU_PAGE_ENTRIES;
            }
        }
        else if (key == OBJECT_MENU_PREVIOUS_PAGE_KEY &&
                 menu_entry_count > OBJECT_MENU_PAGE_ENTRIES) {
            if (first_entry - OBJECT_MENU_PAGE_ENTRIES >= 0) {
                first_entry -= OBJECT_MENU_PAGE_ENTRIES;
                last_entry -= OBJECT_MENU_PAGE_ENTRIES;
            }
            else {
                first_entry = 0;
                last_entry = first_entry + OBJECT_MENU_PAGE_ENTRIES;
            }
        }
        else
            break;
    }

    selection = 0;
    search_index = 0;
    while (search_index < menu_entry_count) {
        if (menu_entries[search_index].text[0] == key) {
            selection = menu_entries[search_index].target.record;
            break;
        }
        search_index++;
    }
    return selection;
}

#undef menu_entries
#undef menu_entry_count
#undef menu_boundary_names
/* ===== End inlined source: menupick.c ===== */
/* ===== Begin inlined source: movall.c ===== */
/* Original targeting, movement, food, and quaff translation unit. */

#define QMAJIK_FAR_STRING_IMPLEMENTATION 1

/* ===== Begin inlined source: targpick.c ===== */
#include "qapi.h"
#include "itcdata.h"
#include "gstate.h"
/* Interactive map-target cursor recovered from MAJIK.EXE. */

enum target_picker_layout {
    TARGET_PICKER_STATE_PREFIX_BYTES = 12,
    TARGET_PICKER_DIRECTION_TABLE_BYTES = 80,
    TARGET_PICKER_DRAW_STATE_BYTES = 175,
    TARGET_PICKER_POINTER_WORDS = 2,
    TARGET_PICKER_CLOCK_EVENT_BYTES = 35,
    TARGET_PICKER_DISPLAY_PREFIX_BYTES = 16,
    TARGET_PICKER_PACE_REMAP_BYTES = 2423,
    TARGET_PICKER_TEXT_METRIC_BYTES = 22,
    TARGET_PICKER_PROMPT_DATA_OFFSET = 136,
    TARGET_PICKER_CURSOR_DATA_OFFSET = 177
};

#define TARGET_PICKER_STEP_ACROSS_OFFSET 26U
#define TARGET_PICKER_STEP_DOWN_OFFSET 50U

enum target_picker_rule {
    TARGET_PICKER_VIEW_BORDER_CELLS = 1,
    TARGET_PICKER_COPY_IMAGE_MODE = 0,
    TARGET_PICKER_CURSOR_COLOUR = 0,
    TARGET_PICKER_KEY_READY_QUERY = 1,
    TARGET_PICKER_ACCEPTED = 1,
    TARGET_PICKER_CANCELLED = 0,
    TARGET_PICKER_REDRAW_MODE = 0
};

/* Creature record (catalog 3): the picker seeds its cursor on the
   creature's square. */
typedef qmajik_actor target_actor;

/* Game-state view (catalog 11). */

/* Unreferenced recovered view of the display setup block (0x5_1940,
   catalog 12), showing where the cursor spin counts and glyph steps
   the macros below read actually live. */
struct display_setup_layout {
    char setup_head[TARGET_PICKER_DISPLAY_PREFIX_BYTES];
                                    /* driver path and panel metrics */
    unsigned int flash_spins;       /* +0x10 spins while the '+' cursor shows (option_flash_rate) */
    unsigned int dwell_spins;       /* +0x12 spins while the square's glyph shows (option_dwell_rate) */
    char pace_and_remap[TARGET_PICKER_PACE_REMAP_BYTES];
                                    /* +0x14 pace through view frame */
    unsigned int step_across;       /* +0x98b square's pixel step across (0x5_22CB) */
    char text_metrics[TARGET_PICKER_TEXT_METRIC_BYTES];
                                    /* +0x98d message and character metrics */
    unsigned int step_down;         /* +0x9a3 square's pixel step down (0x5_22E3) */
};

extern unsigned char video_class;
extern unsigned int option_flash_rate;
extern int option_dwell_rate;

#define view_width shared_game_state.view_columns
#define view_height shared_game_state.view_rows
#define picker_wipe_words \
    QMAJIK_FAR_POINTER_WORDS(shared_game_state.view_wipe_image)
#define wipe_image_low picker_wipe_words.offset
#define wipe_image_high picker_wipe_words.segment
#define view_row shared_game_state.view_top
#define view_column shared_game_state.view_left
#define display_grid \
    ((unsigned char (far *)[QMAJIK_TERRAIN_ROW_BYTES]) \
        shared_game_state.screen_cells)
#define parked_glyph shared_game_state.glyph_echo.bytes[0]
#define cursor_flash_delay option_flash_rate
#define cursor_glyph_delay option_dwell_rate
#define step_across \
    (*(unsigned int far *)(&video_class + TARGET_PICKER_STEP_ACROSS_OFFSET))
#define step_down \
    (*(unsigned int far *)(&video_class + TARGET_PICKER_STEP_DOWN_OFFSET))



/* Flash a '+' cursor over the map and let the player steer it with the
   arrow and diagonal keys, scrolling the view when the cursor pushes
   its corner; the picked square comes back through the row/column out
   parameters. Enter, '.', or Del accepts (returns 1); ESC puts the
   cursor back on the creature's own square and refuses (returns 0).
   The map's row axis runs along the pixel step across, its column axis
   along the step down. */
int pick_map_target(target_actor far *actor,
                    int far *row, int far *column)
{
    int saved_view_row;
    int saved_view_column;
    register unsigned int delay;
    register int key;

    *row = actor->row;
    *column = actor->column;
    write_message_line(itcmd_target_prompt);

    for (;;) {
        if (position_is_in_view(*row, *column) != 0) {
            /* Blank the square with the wipe image, show the '+'
               cursor for the flash spins, then blank again and show
               the square's own glyph for the dwell spins. The +1 skips
               the view border. */
            putimage(
                (*row - view_row + TARGET_PICKER_VIEW_BORDER_CELLS) *
                    step_across,
                (*column - view_column + TARGET_PICKER_VIEW_BORDER_CELLS) *
                    step_down,
                *((long far *)&wipe_image_low),
                TARGET_PICKER_COPY_IMAGE_MODE);
            draw_game_text_at(
                TARGET_PICKER_CURSOR_COLOUR,
                (*row - view_row + TARGET_PICKER_VIEW_BORDER_CELLS) *
                    step_across,
                (*column - view_column + TARGET_PICKER_VIEW_BORDER_CELLS) *
                    step_down,
                itcmd_target_cursor_text);

            for (delay = 0; delay < cursor_flash_delay; ++delay)
                ;

            putimage(
                (*row - view_row + TARGET_PICKER_VIEW_BORDER_CELLS) *
                    step_across,
                (*column - view_column + TARGET_PICKER_VIEW_BORDER_CELLS) *
                    step_down,
                *((long far *)&wipe_image_low),
                TARGET_PICKER_COPY_IMAGE_MODE);

            if ((parked_glyph =
                    display_grid[*row][
                        *column * QMAJIK_TERRAIN_CELL_BYTES]) != ' ') {
                moveto(
                    (*row - view_row + TARGET_PICKER_VIEW_BORDER_CELLS) *
                        step_across,
                    (*column - view_column +
                     TARGET_PICKER_VIEW_BORDER_CELLS) * step_down);
                draw_game_text(TARGET_PICKER_CURSOR_COLOUR,
                               &parked_glyph);
            }

            for (delay = 0; delay < cursor_glyph_delay; ++delay)
                ;
        }

        if (bioskey(TARGET_PICKER_KEY_READY_QUERY) == 0)
            continue;

        key = read_key_code();
        saved_view_row = view_row;
        saved_view_column = view_column;

        switch (key) {
        case QMAJIK_KEY_ENTER:
        case QMAJIK_KEY_PERIOD:
        case QMAJIK_KEY_DELETE:
            return TARGET_PICKER_ACCEPTED;

        case QMAJIK_KEY_ESCAPE:
            *row = actor->row;
            *column = actor->column;
            return TARGET_PICKER_CANCELLED;

        case QMAJIK_KEY_HOME: /* row and column both back */
            if (*row > view_row) {
                --*row;
            } else {
                --*row;
                *row = *row < 0 ? 0 : *row;
                --view_row;
                view_row = clamp_map_row(view_row);
            }
            if (*column > view_column) {
                --*column;
            } else {
                --*column;
                *column = *column < 0 ? 0 : *column;
                --view_column;
                view_column =
                    clamp_map_column(view_column);
            }
            break;

        case QMAJIK_KEY_END: /* row back, column on */
            if (*row > view_row) {
                --*row;
            } else {
                --*row;
                *row = *row < 0 ? 0 : *row;
                --view_row;
                view_row = clamp_map_row(view_row);
            }
            if (*column < view_column + view_width - 1) {
                ++*column;
                *column = clamp_map_column(*column);
            } else {
                ++*column;
                *column = clamp_map_column(*column);
                ++view_column;
                view_column = clamp_panel_row(view_column);
            }
            break;

        case QMAJIK_KEY_PAGE_UP: /* row on, column back */
            if (*row < view_row + view_height - 1) {
                ++*row;
                *row = clamp_map_row(*row);
            } else {
                ++*row;
                *row = clamp_map_row(*row);
                ++view_row;
                view_row = clamp_panel_column(view_row);
            }
            if (*column > view_column) {
                --*column;
            } else {
                --*column;
                *column = clamp_map_column(*column);
                --view_column;
                view_column = clamp_panel_row(view_column);
            }
            break;

        case QMAJIK_KEY_PAGE_DOWN: /* row and column both on */
            if (*row < view_row + view_height - 1) {
                ++*row;
                *row = clamp_map_row(*row);
            } else {
                ++*row;
                *row = clamp_map_row(*row);
                ++view_row;
                view_row = clamp_panel_column(view_row);
            }
            if (*column < view_column + view_width - 1) {
                ++*column;
                *column = clamp_map_column(*column);
            } else {
                ++*column;
                *column = clamp_map_column(*column);
                ++view_column;
                view_column = clamp_panel_row(view_column);
            }
            break;

        case QMAJIK_KEY_LEFT: /* row back */
            if (*row > view_row) {
                --*row;
            } else {
                --*row;
                *row = clamp_map_row(*row);
                --view_row;
                view_row = clamp_panel_column(view_row);
            }
            break;

        case QMAJIK_KEY_RIGHT: /* row on */
            if (*row < view_row + view_height - 1) {
                ++*row;
                *row = clamp_map_row(*row);
            } else {
                ++*row;
                *row = clamp_map_row(*row);
                ++view_row;
                view_row = clamp_panel_column(view_row);
            }
            break;

        case QMAJIK_KEY_UP: /* column back */
            if (*column > view_column) {
                --*column;
            } else {
                --*column;
                *column = clamp_map_column(*column);
                --view_column;
                view_column = clamp_panel_row(view_column);
            }
            break;

        case QMAJIK_KEY_DOWN: /* column on */
            if (*column < view_column + view_width - 1) {
                ++*column;
                *column = clamp_map_column(*column);
            } else {
                ++*column;
                *column = clamp_map_column(*column);
                ++view_column;
                view_column = clamp_panel_row(view_column);
            }
            break;
        }

        if (view_row != saved_view_row ||
            view_column != saved_view_column)
            redraw_map_viewport(view_row, view_column,
                                TARGET_PICKER_REDRAW_MODE);

        /* Unreached: the switch already returned for these three; any
           other key just keeps the cursor alive. */
        if (key == QMAJIK_KEY_ENTER ||
            key == QMAJIK_KEY_ESCAPE ||
            key == QMAJIK_KEY_PERIOD)
            return TARGET_PICKER_CANCELLED;
    }
}
/* ===== End inlined source: targpick.c ===== */

/* ===== Begin inlined source: alplace.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Current-actor linked-target routines recovered from MAJIK.EXE. */

/* When the actor is the hero, pick the first (else second/third)
   equipment-slot item whose fastened-item check comes back clear,
   empty the slot, stamp the item with the hero's square, run its
   departure action, and drop it onto the square's floor
   chain. */
int place_current_linked_target(qmajik_actor far *actor)
{
    qmajik_item far *target;

    if (shared_game_state.hero == actor) {
        target = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
        if (target != 0) {
            if (run_tag_items(target, QMAJIK_TAG_FASTENED_ITEM) == 0) {
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
                if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == target)
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
            } else {
                target = 0;
            }
        }
        if (target == 0) {
            target = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
            if (run_tag_items(target, QMAJIK_TAG_FASTENED_ITEM) != 0)
                return 0;
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] ==
                actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT]) {
                if (run_tag_items(target, QMAJIK_TAG_ON_TAKE_OFF) != 0)
                    return 0;
                actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT] = 0;
            }
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        }
        if (target != 0) {
            target->row = actor->row;
            target->column = actor->column;
            run_tag_items(target, QMAJIK_TAG_DEPARTURE);
            add_object_chain_to_cell(actor->row, actor->column, target);
        }
    }
    return 0;
}
/* ===== End inlined source: alplace.c ===== */

/* ===== Begin inlined source: feed.c ===== */
#include "qapi.h"
#include "itcdata.h"
#include "gstate.h"
/* Food consumption and hunger-state update recovered from MAJIK.EXE. */

typedef qmajik_item feeding_item;

/* 33-byte variant descriptor (catalog 7): for food, the word at +0x04
   is the nutrition added to the eater's hunger record. */
struct feeding_descriptor {
    char descriptor_head[4];        /* +0x00 purpose not recovered */
    int nutrition;                  /* +0x04 */
    char descriptor_tail[27];       /* +0x06 dice, rank, pointers, flags (catalog 7) */
};

typedef qmajik_actor feeding_actor;

/* Contextual name for the canonical hunger effect. */
typedef qmajik_effect_record feeding_record;

#define feeding_map ((qmajik_index_row far *)shared_game_state.grid)

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
/* The creature lists at 0x4_0ACE. */
#define feeding_creature_lists \
    (*(feeding_actor far * far * far *)(&floor_list_table + 4U))
/* Per-class kind-table pointers (the class-table region at 0x4_4C67). */
#define feeding_class_tables \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))


/* Handler: digest a bite. The food descriptor's nutrition raises the
   fullness of the eater's hunger record. Past 600 the eater
   chokes -- fatal on four rolls in ten (returning 1), coughed up
   otherwise; past 500 it is bloated, gaining the bloated marker
   if absent and a magnitude-1 pace effect; past 400 it is merely
   stuffed. */
int feed_actor(feeding_item far *item)
{
    feeding_actor far *actor;
    feeding_record far *hunger;
    struct feeding_descriptor far *food;

    actor = feeding_creature_lists[
        feeding_map[item->row][item->column].creature];
    hunger = find_record_by_kind(actor->effects, QMAJIK_EFFECT_HUNGER);
    food = (struct feeding_descriptor far *)
        feeding_class_tables[item->item_class][item->kind].variants;
    food = food + item->variant;
    hunger->magnitude += food->nutrition;

    if (shared_game_state.hero == actor)
        write_message_line(itcmd_player_less_hungry);
    else
        write_message_line(itcmd_actor_less_hungry);

    if (hunger->magnitude > 600) {
        play_sound_effect(QMAJIK_SOUND_PULSES_THREE);
        if (shared_game_state.hero == actor)
            write_message_line(itcmd_player_chokes);
        else
            write_message_line(itcmd_actor_chokes);

        if (random_below(10) < 4) {
            write_message_line(itcmd_heimlich_message);
            destroy_actor(actor);
            return 1;
        }
        if (shared_game_state.hero == actor)
            write_message_line(itcmd_player_coughs);
        else
            write_message_line(itcmd_actor_coughs);
    } else if (hunger->magnitude > 500) {
        if (shared_game_state.hero == actor)
            write_message_line(itcmd_player_bloated);
        else
            write_message_line(itcmd_actor_bloated);

        if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_BLOATED) == 0)
            prepend_effect_record(
                actor, QMAJIK_EFFECT_BLOATED, 0, 1,
                QMAJIK_TAG_PRE_ACTION_PHASE, QMAJIK_HANDLER_BLOATED);
        prepend_effect_record(
            actor, QMAJIK_EFFECT_BLOATED, 0, 1, QMAJIK_TAG_PACE, 0);
    } else if (hunger->magnitude > 400) {
        if (shared_game_state.hero == actor)
            write_message_line(itcmd_player_stuffed);
        else
            write_message_line(itcmd_actor_stuffed);
    }
    return 0;
}
/* ===== End inlined source: feed.c ===== */
/* ===== Begin inlined source: foodfx.c ===== */
#include "qapi.h"
#include "itcdata.h"
#include "gstate.h"
/* Food-abuse effect cleanup recovered from MAJIK.EXE. */

enum qmajik_food_abuse_rule {
    QMAJIK_FOOD_ABUSE_EFFECT = 129,
    QMAJIK_MINIMUM_NORMAL_FULLNESS = 40,
    QMAJIK_MAXIMUM_NORMAL_FULLNESS = 450
};


/* Handler: once the hunger record's fullness is back inside the normal range,
   strip every food-abuse effect, telling the hero
   when he is the owner (the original tests the hero twice). */
int clear_food_abuse(qmajik_actor far *owner)
{
    qmajik_effect_record far *food;
    qmajik_effect_record far *effect;

    food = find_record_by_kind(owner->effects, QMAJIK_EFFECT_HUNGER);
    if (food->magnitude >= QMAJIK_MINIMUM_NORMAL_FULLNESS &&
        food->magnitude <= QMAJIK_MAXIMUM_NORMAL_FULLNESS) {
        effect = find_record_by_kind(owner->effects,
                                     QMAJIK_FOOD_ABUSE_EFFECT);
        if (shared_game_state.hero == owner && effect != 0 &&
            shared_game_state.hero == owner)
            write_message_line(itcmd_food_effect_message);
        while (effect != 0) {
            detach_and_free_effect(owner, effect);
            effect = find_record_by_kind(owner->effects,
                                         QMAJIK_FOOD_ABUSE_EFFECT);
        }
    }
    return 0;
}
/* ===== End inlined source: foodfx.c ===== */
/* ===== Begin inlined source: fungus.c ===== */
#include "qapi.h"
#include "itcdata.h"
#include "gstate.h"
/* Hunger-state progression recovered from MAJIK.EXE. */

enum hunger_rule {
    HUNGER_TICK_ROLL_FACES = 20,
    HUNGER_TICK_ROLL_UNDER = 9,
    HUNGER_STARVING_THRESHOLD = 10,
    HUNGER_FAMISHED_THRESHOLD = 40,
    HUNGER_VERY_HUNGRY_THRESHOLD = 60,
    HUNGER_HUNGRY_THRESHOLD = 100,
    HUNGER_FAMISHED_MESSAGE_ROLL_UNDER = 11,
    HUNGER_WEAK_MESSAGE_ROLL_UNDER = 16,
    HUNGER_MILD_MESSAGE_ROLL_AT_LEAST = 17,
    HUNGER_BOND_ESCAPE_ROLL_UNDER = 2,
    HUNGER_STARVATION_DAMAGE = 1,
    HUNGER_ABUSE_EFFECT_HANDLER = 134
};

/* The hero far pointer at DGROUP+0x143 (0x4_06B3). */
#define fungus_hero shared_game_state.hero

/* Hunger messages for the player and for a tame monster; the fungus_
   prefix is historical (see hunger_progression_turn). */

/* Handler: hunger progression for one creature turn (the public keeps
   its historical yellow-fungus name; every path is about starvation).
   Positive fullness ticks down on nine rolls in twenty, else nothing
   happens. Under 10 the creature starves: hit points drain, and death
   destroys it (returning 1); a starving tame monster may also shed its
   kind-0x58 bond (one roll in ten). Under 40 it is famished, then weak
   -- gaining the kind-0x81 abuse marker if absent and a magnitude -1
   tag-0x406 strength effect; under 60 very hungry; under 100 merely
   hungry. A suffering tame monster's square blinks its glyph ('+' when
   starving). */
int hunger_progression_turn(qmajik_actor far *actor,
                            qmajik_pool_record far *hunger)
{
    qmajik_pool_record far *record;

    if (hunger != 0 && hunger->magnitude > 0) {
        if (random_below(HUNGER_TICK_ROLL_FACES) >= HUNGER_TICK_ROLL_UNDER)
            return 0;
        --hunger->magnitude;
    }

    if (hunger->magnitude < HUNGER_STARVING_THRESHOLD) {
        actor->stats->hit_points =
            actor->stats->hit_points - HUNGER_STARVATION_DAMAGE;
        if (actor->stats->hit_points < 0) {
            if (fungus_hero == actor) {
                write_message_line(itcmd_fungus_dead_player);
            } else if (actor->leader != 0 &&
                       actor->leader == fungus_hero) {
                write_message_line(itcmd_fungus_dead_owner);
            }
            destroy_actor(actor);
            return 1;
        }

        if (fungus_hero == actor) {
            write_message_line(itcmd_fungus_low_player);
            return 0;
        }
        if (actor->leader == 0 || actor->leader != fungus_hero)
            return 0;
        write_message_line(itcmd_fungus_low_owner);
        blink_map_position('+', actor->row, actor->column);
        if (random_below(HUNGER_TICK_ROLL_FACES) >=
            HUNGER_BOND_ESCAPE_ROLL_UNDER)
            return 0;
        record = find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_FOLLOWER_POSITION);
        release_bound_actor(actor, record);
    } else if (hunger->magnitude < HUNGER_FAMISHED_THRESHOLD) {
        if (random_below(HUNGER_TICK_ROLL_FACES) <
            HUNGER_FAMISHED_MESSAGE_ROLL_UNDER)
            return 0;
        if (fungus_hero == actor) {
            write_message_line(itcmd_fungus_growing_player);
        } else if (actor->leader != 0 &&
                   actor->leader == fungus_hero) {
            write_message_line(itcmd_fungus_growing_owner);
            blink_map_position(actor->glyph, actor->row, actor->column);
        }

        if (random_below(HUNGER_TICK_ROLL_FACES) <
            HUNGER_WEAK_MESSAGE_ROLL_UNDER)
            return 0;
        if (fungus_hero == actor) {
            write_message_line(itcmd_fungus_spreading_player);
        }
        if (actor->leader != 0 &&
            actor->leader == fungus_hero) {
            write_message_line(itcmd_fungus_spreading_owner);
            blink_map_position(actor->glyph, actor->row, actor->column);
        }

        if ((record = find_record_by_kind(
                 actor->effects, QMAJIK_EFFECT_FOLLOWER_BOND)) == 0)
            record = prepend_effect_record(
                actor, QMAJIK_EFFECT_FOLLOWER_BOND, 0, 1,
                QMAJIK_TAG_PRE_ACTION_PHASE, HUNGER_ABUSE_EFFECT_HANDLER);
        record = prepend_effect_record(
            actor, QMAJIK_EFFECT_FOLLOWER_BOND, 0, -1,
            QMAJIK_TAG_STRENGTH, 0);
    } else if (hunger->magnitude < HUNGER_VERY_HUNGRY_THRESHOLD) {
        if (random_below(HUNGER_TICK_ROLL_FACES) >=
            HUNGER_MILD_MESSAGE_ROLL_AT_LEAST) {
            if (fungus_hero == actor) {
                write_message_line(itcmd_fungus_high_player);
            } else if (actor->leader != 0 &&
                       actor->leader == fungus_hero) {
                write_message_line(itcmd_fungus_high_owner);
                blink_map_position(actor->glyph, actor->row,
                                   actor->column);
            }
        }
    } else if (hunger->magnitude < HUNGER_HUNGRY_THRESHOLD &&
               random_below(HUNGER_TICK_ROLL_FACES) >=
                   HUNGER_MILD_MESSAGE_ROLL_AT_LEAST) {
        if (fungus_hero == actor) {
            write_message_line(itcmd_fungus_final_player);
        } else if (actor->leader != 0 &&
                   actor->leader == fungus_hero) {
            write_message_line(itcmd_fungus_final_owner);
            blink_map_position(actor->glyph, actor->row, actor->column);
        }
    }
    return 0;
}
/* ===== End inlined source: fungus.c ===== */
/* ===== Begin inlined source: pool.c ===== */
#include "qapi.h"
#include "itcdata.h"
/* Even-aligned 4 KiB pool allocator recovered from MAJIK.EXE. */


enum pool_allocation_rule {
    POOL_ALLOCATION_BLOCK_BYTES = 4096
};

#define POOL_ODD_BYTE_MASK 0x0001U

/* The arena head opens this unit's data block (image 0x4_C590,
   catalog 15): the bump pointer at +0, the bytes left at +4. */
#define pool_next \
    (*(char far * near *)((unsigned char near *)&item_command_data + 0))
#define pool_remaining \
    (*(unsigned near *)((unsigned char near *)&item_command_data + 4))

/* Hand out the bytes (rounded up to even) from the current block,
   fetching a fresh 4 KiB block from farmalloc when the remainder runs
   short; a failed fetch reports "out of memory" as fatal text. */
void far *allocate_from_pool(unsigned bytes)
{
    register unsigned size;
    void far *allocated_block;

    size = bytes;
    if ((size & POOL_ODD_BYTE_MASK) != 0)
        ++size;
    if (size > pool_remaining) {
        pool_next = farmalloc((unsigned long)POOL_ALLOCATION_BLOCK_BYTES);
        if (pool_next == 0)
            report_cell_group_failure(itcmd_pool_out_of_memory);
        pool_remaining = POOL_ALLOCATION_BLOCK_BYTES;
    }
    allocated_block = pool_next;
    pool_next += size;
    pool_remaining -= size;
    return allocated_block;
}
/* ===== End inlined source: pool.c ===== */

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_ITEM_COMMANDS
/* ===== Begin inlined source: coreutil.c ===== */
#if !defined(QMAJIK_SEGMENT) || \
        QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
#define QMAJIK_FAR_STRING_IMPLEMENTATION 1
#endif
#include "qapi.h"
#include "gstate.h"
#include "records.h"
/* Small game-owned leaf routines recovered directly from MAJIK.EXE. */

#include "coredef.h"

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Clamp a panel coordinate to the 0..34 band (shims: 0x56B0). */
int clamp_panel_row(int panel_row)
{
    panel_row = panel_row < 0 ? 0 : panel_row;
    panel_row = panel_row > CORE_PANEL_ROW_MAXIMUM
        ? CORE_PANEL_ROW_MAXIMUM
        : panel_row;
    return panel_row;
}

/* Clamp a panel coordinate to the 0..76 band (shims: 0x56DD). */
int clamp_panel_column(int panel_column)
{
    panel_column = panel_column < 0 ? 0 : panel_column;
    panel_column = panel_column > CORE_PANEL_COLUMN_MAXIMUM
        ? CORE_PANEL_COLUMN_MAXIMUM
        : panel_column;
    return panel_column;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* The item factory's byte clear (image 0xD5D1; catalog 17). */
int clear_bytes(char far *where, int count)
{
    int index;

    for (index = 0; index < count; ++index) {
        *where = 0;
        ++where;
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
/* Clamp a map row to the 0..99 grid. */
int clamp_map_row(int map_row)
{
    map_row = map_row < 0 ? 0 : map_row;
    map_row = map_row > QMAJIK_LAST_MAP_ROW ? QMAJIK_LAST_MAP_ROW : map_row;
    return map_row;
}

/* Clamp a map column to the 0..49 grid. */
int clamp_map_column(int map_column)
{
    map_column = map_column < 0 ? 0 : map_column;
    map_column = map_column > QMAJIK_LAST_MAP_COLUMN
                     ? QMAJIK_LAST_MAP_COLUMN : map_column;
    return map_column;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
/* The runtime's own far string copy (image 0x1D058; catalog COPY_TO). */
int strcpy(char far *destination, char far *source)
{
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}

/* Far string append (image 0x1D08A; catalog APPEND_TO). */
int strcat(char far *destination, char far *source)
{
    while (*destination != 0)
        ++destination;
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Effect-total callback (image 0x21C84): add the record's magnitude to
   the running total.  The candidate the total is being computed for
   arrives as a far-pointer word pair and is not read. */
int record_value_plus(int candidate_offset, int candidate_segment,
                      qmajik_pool_record far *record, int amount)
{
    return record->magnitude + amount;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
/* Far string length (image 0x1D0CA; catalog MEASURE_STRING). */
int strlen(char far *text)
{
    int length;

    length = 0;
    while (*text != 0) {
        ++length;
        ++text;
    }
    return length;
}

/* Far string comparison: zero when equal, one otherwise. */
int text_different(char far *left, char far *right)
{
    while (*left != 0) {
        if (*left != *right)
            goto different;
        ++left;
        ++right;
    }
    if (*right == 0)
        return 0;
different:
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MAP_GENERATION
/* True inside the playable map area, rows 1..98 and columns 1..48
   (image 0x9854; catalog IN_BOUNDS). */
int position_in_bounds(int row, int column)
{
    return column <= CORE_INTERIOR_COLUMN_MAXIMUM && column >= 1 &&
           row <= CORE_INTERIOR_ROW_MAXIMUM && row >= 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_CELL_LISTS
#define core_map_grid \
    (*(qmajik_map_grid_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

/* Set a square's kind word to 2 (image 0xB980; catalog MARK_SQUARE).  Every
   recovered caller also supplies a level/context word, which this operation
   does not need. */
int mark_square(int row, int column, int ignored_level)
{
    core_map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_OCCUPIED;
    return 0;
}

#undef core_map_grid
#endif

/* Creature-record view (catalog 3). */
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Clear mode bits on a creature, unless it is no longer there. */
int clear_other_flags(qmajik_actor far *record, unsigned char mask)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) == 0)
        record->modes &= ~mask;
    return 1;
}
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Roll `rolls` dice of `sides` faces onto a base (image 0x5923;
   catalog ROLL_DICE_POOL); zero faces returns the base alone. */
int roll_dice_total(int base, int rolls, int sides)
{
    int index;
    int total;

    total = 0;
    if (sides == 0)
        return base;
    for (index = 0; index < rolls; ++index)
        total += random_below(sides);
    return base + total;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_DISPLAY
/* Sweep the speaker from one frequency toward another in fixed steps. */
int play_tone_sweep(qmajik_speaker_frequency frequency,
                    qmajik_speaker_frequency end,
                    qmajik_tone_delay duration, int step)
{
    for (; frequency < end; frequency = frequency + step) {
        sound(frequency);
        delay(duration);
    }
    nosound();
    return 0;
}

/* Alternate two speaker tones a fixed number of times. */
int play_alternating_tones(qmajik_speaker_frequency first_frequency,
                           qmajik_speaker_frequency second_frequency,
                           qmajik_tone_delay duration, int repeats)
{
    int index;

    for (index = 0; index < repeats; ++index) {
        sound(first_frequency);
        delay(duration);
        sound(second_frequency);
        delay(duration);
    }
    nosound();
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Replace every character of a string with a random one from the
   58-character run starting at '@' (image 0xDECF). */
int randomize_text(char far *text)
{
    int index;

    for (index = 0; text[index] != 0; ++index) {
        text[index] = (char)random_below(CORE_RANDOM_TEXT_CHARACTER_COUNT) +
            '@';
    }
    return 0;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Decay a record's magnitude by a tenth each tick; unlink and recycle
   it from its square once the magnitude runs out. */
int decay_record(qmajik_pool_record far *owner,
                 qmajik_pool_record far *record)
{
    record->magnitude -= record->magnitude / CORE_RECORD_DECAY_DIVISOR;
    if (record->magnitude <= 0)
        unlink_and_recycle_record(owner);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* A record holding three far pointers and a trailing word from +0x0e
   on; not matched to a catalog family, so it remains private here. */
struct pointer_flags {
    char before_pointers[CORE_POINTER_RECORD_PREFIX_BYTES];
    void far *large;           /* +0x0e */
    void far *medium;          /* +0x12 */
    void far *small;           /* +0x16 */
    int extra;                 /* +0x1a */
};

/* Build a nibble-spaced mask of which of the record's three pointers
   and trailing word are set. */
unsigned pointer_flag_mask(struct pointer_flags far *record)
{
    unsigned pointer_mask;

    pointer_mask = 0;
    if (record->small != 0)
        pointer_mask |= CORE_POINTER_SMALL_PRESENT;
    if (record->medium != 0)
        pointer_mask |= CORE_POINTER_MEDIUM_PRESENT;
    if (record->large != 0)
        pointer_mask |= CORE_POINTER_LARGE_PRESENT;
    if (record->extra != 0)
        pointer_mask |= CORE_POINTER_EXTRA_PRESENT;
    return pointer_mask;
}
#endif
#endif
/* ===== End inlined source: coreutil.c ===== */
#undef QMAJIK_SEGMENT

/* ===== Begin inlined source: actorval.c ===== */
#include "qapi.h"
#include "itcdata.h"
#include "gstate.h"
/* Actor-appraisal command. Recovered from MAJIK.EXE. */
/* Uppercase-W actor appraisal action recovered from MAJIK.EXE. */

#define action_wu_map ((qmajik_index_row far *)shared_game_state.grid)

extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define sight_actor_lists \
    (*(qmajik_actor far * far * far *) \
          (&floor_list_table + 4U))
#define hero shared_game_state.hero
#define message_buffer shared_message_buffer



/* The W command: pick a square with the map cursor and appraise the
   creature standing there. Nothing there, or no line of sight from the
   hero, complains; otherwise its weight is reported, then a carrying
   capacity of ten pounds per point of strength (tag-0x406 effects over
   the first base stat) plus fifty. Never costs a turn. */
int appraise_actor(qmajik_actor far *actor)
{
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    unsigned int row;
    unsigned int column;
    qmajik_actor far *target;
    register int displayed_measurement;

    row_pointer = &row;
    column_pointer = &column;
    row = actor->row;
    column = actor->column;
    if (pick_map_target(actor, row_pointer, column_pointer) != 0) {
        target = sight_actor_lists[
            action_wu_map[*row_pointer][*column_pointer].creature];
        if (target == 0 ||
            find_visible_actor(hero->row, hero->column,
                               target->row, target->column) == 0) {
            write_message_line(itcmd_action_wu_no_monster);
        } else {
            displayed_measurement = actor_weight(target);
            sprintf(message_buffer, itcmd_action_wu_weight, displayed_measurement);
            write_message_line(message_buffer);
            displayed_measurement = total_actor_effect(target, QMAJIK_TAG_STRENGTH,
                                       target->stats->base_stats[
                                           QMAJIK_STRENGTH_BASE_STAT_INDEX]) *
                                    10 + 50;
            sprintf(message_buffer, itcmd_action_wu_capacity, displayed_measurement);
            write_message_line(message_buffer);
        }
    }
    return 0;
}

#undef message_buffer
#undef hero
#undef sight_actor_lists
#undef action_wu_map
/* ===== End inlined source: actorval.c ===== */

/* ===== Begin inlined source: wandmove.c ===== */
#include "qapi.h"
#include "wanddef.h"

/* Wander tick: an asleep/banked creature with no leader rolls its
   awareness and drops the wander effect once it notices something.
   Otherwise it keeps walking the direction stored in the effect's
   magnitude word, re-rolling a non-5 direction when the stored one is
   out of range, banking a move on a blocked step, and -- one time in
   five after a successful step -- looking for an open-floor (kind 2)
   neighbour to turn toward, or dropping the effect when it has a
   leader or has noticed something. */
int update_actor_wandering(qmajik_actor far *actor,
                           qmajik_pool_record far *action)
{
    register int attempt;
    register int direction;

    if ((actor->state_flags & 2) != 0) {
        if (actor->leader == 0) {
            attempt = update_actor_awareness(actor);
            if (attempt != 0)
                detach_and_free_effect(actor, action);
        }
        update_actor_rest(actor);
    } else {
        if (action->magnitude == 0)
            goto choose_direction;
        if (action->magnitude < QMAJIK_DIRECTION_SOUTHWEST)
            goto choose_direction;
        if (action->magnitude > QMAJIK_DIRECTION_NORTHEAST)
            goto choose_direction;
        if (action->magnitude != QMAJIK_DIRECTION_CENTER)
            goto direction_ready;
choose_direction:
        while ((action->magnitude =
                    random_below(WANDERING_DIRECTION_ROLL_FACES)) ==
               QMAJIK_DIRECTION_CENTER)
            ;
direction_ready:

        attempt = object_attempt_step(actor, action->magnitude);
        if (attempt == 0)
            ++actor->stored_moves;
        if (attempt != 0) {
            if (random_below(WANDERING_TURN_ROLL_FACES) >=
                WANDERING_TURN_ROLL_MINIMUM)
                return 1;
        }

        if (actor->leader != 0)
            goto remove_action;
        if (actor->quarry == 0)
            attempt = update_actor_awareness(actor);
        if (attempt != 0)
            goto remove_action;
        if (actor->quarry == 0)
            goto search_directions;

remove_action:
        detach_and_free_effect(actor, action);
        goto finished;

search_directions:
        for (attempt = 1; attempt < WANDERING_DIRECTION_ATTEMPT_LIMIT;
             ++attempt) {
            direction = random_below(WANDERING_DIRECTION_ROLL_FACES);
            if (direction == QMAJIK_DIRECTION_CENTER)
                ++direction;
            if (wandering_grid[(unsigned)actor->row +
                               direction_row_delta[direction]]
                    .cells[(unsigned)actor->column +
                           direction_column_delta[direction]]
                    .terrain == QMAJIK_TERRAIN_OCCUPIED) {
                action->magnitude = direction;
                return 1;
            }
        }
finished:
        ;
    }
    return 1;
}

#undef wandering_grid
/* ===== End inlined source: wandmove.c ===== */

/* ===== Begin inlined source: linkmove.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Chase step toward the quarry recovered from MAJIK.EXE. */

enum linked_chase_rule {
    LINKED_CHASE_ROLL_FACES = 100,
    LINKED_CHASE_EXPIRE_COUNT = 34,
    LINKED_CHASE_RIGHT_FIRST_COUNT = 51,
    LINKED_CHASE_DIRECTION_FACES = 9
};
#define update_linked_actor_wandering(actor, action)                    \
    update_actor_wandering(                                             \
        (struct wandering_actor_record far *)(actor),                   \
        (struct wandering_action_record far *)(action))

/* Handler: one chase step toward the quarry. Already adjacent: the
   record is spent and a turn credit banked. Otherwise (the record is
   dropped on 34 rolls in 100 so a chase can lapse) try the direct
   direction, then the neighbour directions in a random order, then the
   second-order neighbours the same way; if every step is refused,
   attach a wandering action with a random direction and run it once.
   Always reports a turn taken. */
int move_toward_linked_actor(qmajik_actor far *actor,
                             qmajik_pool_record far *action)
{
    int choose_right;
    int delta_row;
    int delta_column;
    int next_direction;
    register int direction;
    register int step_result;

    delta_row = actor->quarry->row - actor->row;
    delta_column = actor->quarry->column - actor->column;
    if (__abs__(delta_row) <= 1 && __abs__(delta_column) <= 1) {
        detach_and_free_effect(actor, action);
        actor->stored_moves++;
        goto movement_finished;
    }

    if (random_below(LINKED_CHASE_ROLL_FACES) < LINKED_CHASE_EXPIRE_COUNT)
        detach_and_free_effect(actor, action);

    direction = direction_from_delta(delta_row, delta_column);
    step_result = object_attempt_step(actor, direction);
    if (step_result != 0)
        goto movement_finished;

    /* A 51:49 coin picks which side to sidestep toward first. */
    if (random_below(LINKED_CHASE_ROLL_FACES) <
        LINKED_CHASE_RIGHT_FIRST_COUNT)
        choose_right = 1;
    else
        choose_right = 0;

    if (choose_right)
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[direction].right_turn);
    else
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[direction].left_turn);
    if (step_result != 0)
        goto movement_finished;

    if (!choose_right)
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[direction].right_turn);
    else
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[direction].left_turn);
    if (step_result != 0)
        goto movement_finished;

    if (choose_right) {
        next_direction = shared_game_state.direction_turns[direction].right_turn;
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[next_direction].right_turn);
    } else {
        next_direction = shared_game_state.direction_turns[direction].left_turn;
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[next_direction].left_turn);
    }
    if (step_result != 0)
        goto movement_finished;

    if (!choose_right) {
        next_direction = shared_game_state.direction_turns[direction].right_turn;
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[next_direction].right_turn);
    } else {
        next_direction = shared_game_state.direction_turns[direction].left_turn;
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[next_direction].left_turn);
    }

    if (step_result == 0) {
        action = prepend_effect_record(
            actor, QMAJIK_EFFECT_WANDERING, 0,
            random_below(LINKED_CHASE_DIRECTION_FACES),
            QMAJIK_TAG_ACTION_PHASE, QMAJIK_HANDLER_WANDERING);
        update_linked_actor_wandering(actor, action);
    }

movement_finished:
    return 1;
}
/* ===== End inlined source: linkmove.c ===== */
/* ===== Begin inlined source: reccount.c ===== */
#include "qapi.h"
/* Count the records in a far linked list. */

/*
 * Partial view of a pool record (see recomp/NAMING.md): the next
 * pointer sits first, so walking the chain is a plain dereference.
 */
typedef struct counted_record {
    struct counted_record far *next;
} counted_record;

/* Return how many records hang on the chain. No caller survives in the
   recovered source; the walk is kept because the original binary
   carries it. */
int count_record_chain(counted_record far *record)
{
    counted_record far *cursor;
    int count;

    count = 0;
    cursor = record;
    while (cursor != 0) {
        ++count;
        cursor = cursor->next;
    }
    return count;
}
/* ===== End inlined source: reccount.c ===== */

/* quaff.c's text helpers are the unit's own strcpy/strcat. */
#define copy_text strcpy
#define append_text strcat
/* ===== Begin inlined source: quaff.c ===== */
#include "qapi.h"
#include "itcdata.h"
#include "gstate.h"
#include "menus.h"
/* Potion and fountain quaff command. Recovered from MAJIK.EXE. */
/* Q quaff action recovered from MAJIK.EXE. */

/* Effect record (recomp/NAMING.md): searched by its kind word; the
   kind-10 quantity record keeps its count in the magnitude word. */
/* 11-byte kind entry within a class table (catalog 7). */
extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
/* The floor lists at 0x4_0ACA. */
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
/* Per-class kind-table pointers (the class-table region at 0x4_4C67). */
#define quaff_class_tables \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* The fountain's kind entry: the item on the square is a fountain when
   its class and kind resolve here. */
#define fountain_kind_entry \
    (*(qmajik_item_kind far *)(&item_definition_data + 16193U))
extern int menu_list_count;
extern char far *action_blocked_message;
extern unsigned char far menu_display_data;
#define menu_list_count QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
#define action_blocked_message QMAJIK_MENU_ACTION_BLOCKED_FAR(menu_display_data)
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer


/* The q command: quaff. A shop-restricted hero is scolded; a
   confused one cannot pour. A fountain on the
   square offers a drink first ('y' runs the fountain's special
   action). Otherwise the quaffable carried items (mask 0x2000) are
   listed and the chosen potion's tag-0x41c records -- the drink's
   effects -- are run. A potion drunk from the pack risks a fumble
   (effect 0x41e over the second base stat, times six, against a d100:
   a twitch drops what the hero holds) and is unlinked from the pack;
   the record is freed when its kind-10 quantity runs out, else one
   dose is decremented. Success costs a turn of action credit. */
int quaff_item(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_pool_record far *record;

    if (shared_game_state.hero == actor &&
        (actor->modes & QMAJIK_CREATURE_SHOP_RESTRICTED) != 0) {
        write_message_line(action_blocked_message);
    } else if (find_record_by_kind(
                   actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(itcmd_quaff_confused);
    } else {
        item = special_object_lists[
            shared_game_state.grid[actor->row][actor->column].floor_list];
        while (item != 0) {
            if (quaff_class_tables[item->item_class] + item->kind ==
                &fountain_kind_entry) {
                write_message_line(itcmd_quaff_fountain_prompt);
                if (read_key_code() == 'y') {
                    activate_special_object(actor);
                    goto quaff_succeeded;
                }
            }
            item = item->next;
        }

        if (actor->equipment_slots != 0) {
            clear_screen_entries();
            item = notify_matching_items(actor, QMAJIK_CATEGORY_QUAFFABLE, 0);
            if (menu_list_count != 0) {
                if (item != 0) {
                    copy_text(message_buffer, itcmd_quaff_prefix);
                    append_text(message_buffer,
                                format_item_display_name(item));
                    write_message_line(message_buffer);
                    record = find_record_by_kind(
                        item->effects, QMAJIK_EFFECT_QUANTITY);
                    item->row = actor->row;
                    item->column = actor->column;
                    if (record == 0 || record->magnitude == 1) {
                        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
                            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != item) {
                            if (random_below(100) >
                                total_actor_effect(
                                    actor, QMAJIK_TAG_DEXTERITY,
                                    actor->stats->base_stats[QMAJIK_FUMBLE_BASE_STAT_INDEX]) * 6) {
                                write_message_line(itcmd_quaff_twitch);
                                place_current_linked_target(actor);
                            }
                            unlink_actor_node(actor, item);
                        }
                        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item)
                            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
                        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
                        run_tag_items(item, QMAJIK_TAG_ITEM_SHATTER);
                        release_item_chain(item);
                    } else {
                        --record->magnitude;
                        run_tag_items(item, QMAJIK_TAG_ITEM_SHATTER);
                    }
quaff_succeeded:
                    actor->stored_moves += pace_after_effects(actor);
                    return 1;
                }
                write_message_line(itcmd_quaff_nothing);
            }
        } else {
            write_message_line(itcmd_quaff_no_hands);
        }
    }
    return 0;
}

#undef action_blocked_message
#undef menu_list_count
#undef message_buffer
#undef fountain_kind_entry
#undef quaff_class_tables
#undef special_object_lists
#undef special_shared
/* ===== End inlined source: quaff.c ===== */
#undef append_text
#undef copy_text

/* ===== End inlined source: movall.c ===== */

/* ===== Begin inlined source: invokall.c ===== */
#include "invoke.h"
/* Innate and commanded invocation translation unit. */

/* The hero far pointer at DGROUP+0x143 (0x4_06B3). */
#define current_actor shared_game_state.hero
/* ===== Begin inlined source: invoke.c ===== */
#include "qapi.h"
#include "itcdata.h"
#include "invoke.h"
/* Equipped-item invocation helper recovered from MAJIK.EXE. */

extern char far *action_blocked_message;
extern int menu_list_count;
extern unsigned char far menu_display_data;
#define action_blocked_message \
    QMAJIK_MENU_ACTION_BLOCKED_FAR(menu_display_data)
#define menu_list_count \
    QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
extern unsigned char master_variant_table_end;
/* The master variant table lies 4257 bytes before the type-data tail
   anchor; 5841 bytes past the table sits the handler table (0x4_E121,
   catalog 8). */
#define master_variants \
    ((qmajik_action_definition far *) \
        (&master_variant_table_end - \
         QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define invoke_handlers \
    ((qmajik_invoke_handler far *) \
        ((&master_variant_table_end - \
          QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET) + \
         QMAJIK_TYPE_HANDLER_TABLE_OFFSET))



/* Invoke a carried item. A watched hero is scolded (modes bit 0x4), a
   confused one (kind-0x89 effect) refused. Every item in the sixteen
   equipment slots carrying a tag-0x417 invocation effect is listed;
   the chosen item's chain of them runs in order: each effect's kind
   indexes the master variant table for the name announced and the mana
   cost -- too little mana stops the chain, and the cost is deducted
   after the handler runs (0 prints the inv1 diagnostic). A handler
   that destroys the invoker (state flag 0x80) ends the turn at once.
   Costs half the actor's minimum action value plus one. */
int invoke_equipped_abilities(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_item far * far *slot;
    qmajik_pool_record far *effect;
    register int index;

    if (actor == current_actor &&
        (actor->modes & QMAJIK_CREATURE_ACTION_BLOCKED) != 0) {
        write_message_line(action_blocked_message);
        return 0;
    }
    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(itcmd_invoke_confused);
        return 0;
    }
    if (actor->equipment_slots == 0)
        return 0;

    clear_screen_entries();
    slot = actor->equipment_slots;
    for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
        item = *slot;
        while (item != 0) {
            if (find_record_by_tag(item->effects, QMAJIK_TAG_TAUGHT_SPELL) != 0)
                add_text_list_entry(item, 0);
            item = item->next;
        }
        ++slot;
    }
    if (menu_list_count == 0) {
        write_message_line(itcmd_innate_none_available);
        return 0;
    }
    item = select_menu_list_record(itcmd_invoke_select_prompt, 1);
    if (item == 0) {
        write_message_line(itcmd_innate_none_selected);
        return 0;
    }

    effect = find_record_by_tag(item->effects, QMAJIK_TAG_TAUGHT_SPELL);
    while (effect != 0) {
        index = effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
        write_message_line(master_variants[index].name);
        if (actor->stats->mana <
            master_variants[index].definition_parameters[
                QMAJIK_ACTION_MANA_COST_PARAMETER_INDEX]) {
            write_message_line(itcmd_innate_not_enough_mana);
            goto done;
        }
        play_sound_effect(QMAJIK_SOUND_SWEEP_DOUBLE);
        if (effect->handler != 0)
            invoke_handlers[effect->handler](actor, effect);
        else
            write_message_line(itcmd_innate_missing_handler);
        if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
            return 1;
        actor->stats->mana -=
            master_variants[index].definition_parameters[
                QMAJIK_ACTION_MANA_COST_PARAMETER_INDEX];
        effect = find_record_by_tag(effect->next, QMAJIK_TAG_TAUGHT_SPELL);
    }

done:
    actor->stored_moves +=
        pace_after_effects(actor) / QMAJIK_INVOCATION_PACE_DIVISOR +
        QMAJIK_INVOCATION_PACE_BASE;
    return 1;
}

#undef menu_list_count
#undef action_blocked_message
#undef master_variants
/* ===== End inlined source: invoke.c ===== */
/* ===== Begin inlined source: invkcmd.c ===== */
#include "qapi.h"
#include "itcdata.h"
#include "invoke.h"
/* Item or innate-ability invocation command. Recovered from MAJIK.EXE. */

extern char far *action_blocked_message;
extern int menu_list_count;
extern unsigned char far menu_display_data;
#define action_blocked_message \
    QMAJIK_MENU_ACTION_BLOCKED_FAR(menu_display_data)
#define menu_list_count \
    QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)


/* The I command: invoke an (i)tem or an intrinsic (a)bility. A watched
   hero is scolded (modes bit 0x4); ESC backs out; 'i' defers to
   invoke_equipped_abilities. 'a' lists the creature's own effect records
   whose kind carries the master-variant bit (0x8000) and runs the
   chosen ability's handler (0 prints the inv9 diagnostic). Costs half
   the actor's minimum action value plus one. */
int invoke_item_or_ability(qmajik_actor far *actor)
{
    qmajik_pool_record far *ability;
    register int key;
    register int invocation_result;

    if (actor == current_actor &&
        (actor->modes & QMAJIK_CREATURE_ACTION_BLOCKED) != 0) {
        write_message_line(action_blocked_message);
        return 0;
    }
    key = 0;
    while (key != 'i' && key != 'a' && key != QMAJIK_KEY_ESCAPE) {
        write_message_line(itcmd_invoke_prompt);
        key = read_key_code();
    }
    if (key == QMAJIK_KEY_ESCAPE)
        return 0;
    if (key == 'i') {
        invocation_result = invoke_equipped_abilities(actor);
        return invocation_result;
    }

    clear_screen_entries();
    ability = actor->effects;
    while (ability != 0) {
        invocation_result = ability->kind;
        if ((invocation_result & QMAJIK_MASTER_VARIANT_MARK) != 0)
            add_text_list_entry(ability, itcmd_invoke_ability_suffix);
        /* Step past records marked skipped-in-scan (flag 0x1). */
        while ((ability->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
            ability = ability->next;
        if (ability != 0)
            ability = ability->next;
    }
    if (menu_list_count == 0) {
        write_message_line(itcmd_invoke_nothing_available);
        return 0;
    }
    ability = select_ability_from_menu(itcmd_invoke_select_prompt, 0);
    if (ability == 0) {
        write_message_line(itcmd_invoke_nothing_selected);
        return 0;
    }
    play_sound_effect(QMAJIK_SOUND_SWEEP_DOUBLE);
    if (ability->handler != 0)
        invoke_handlers[ability->handler](actor, ability);
    else
        write_message_line(itcmd_invoke_missing_handler);
    actor->stored_moves +=
        pace_after_effects(actor) / QMAJIK_INVOCATION_PACE_DIVISOR +
        QMAJIK_INVOCATION_PACE_BASE;
    return 1;
}

#undef menu_list_count
#undef action_blocked_message
/* ===== End inlined source: invkcmd.c ===== */
#undef invoke_handlers
#undef current_actor
/* ===== End inlined source: invokall.c ===== */
