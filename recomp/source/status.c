#include "qapi.h"
#include "statusui.h"
/* Full-screen monster status display and condition listing. */

/* Display setup block view (video_class - 0x971 = 0x5_1940, catalog 12). */
struct status_layout {
    char setup_head[QMAJIK_DISPLAY_SETUP_PREFIX_BYTES];
    int video_class;            /* +0x971 (0x5_22B1): 0 CGA mono, 1 EGA/VGA, 2 CGA colour */
    char line_and_colour_words[STATUS_LAYOUT_LINE_AND_COLOUR_BYTES];
    int column_step;            /* +0x993 (0x5_22D3): pixel step per text column
                                   (the shims read this word as MESSAGE_X) */
    char character_metrics[STATUS_LAYOUT_CHARACTER_METRIC_BYTES];
    int text_colour;            /* +0x99d (0x5_22DD) */
    char colour_words[STATUS_LAYOUT_COLOUR_WORD_BYTES];
    int step_down;              /* +0x9a3 (0x5_22E3): square's pixel step down */
    char run_words[STATUS_LAYOUT_RUN_WORD_BYTES];
    int char_height;            /* +0x9a9 (0x5_22E9) */
};

/* Fifty-byte variant template (catalog 5); the name opens it. */
struct status_class {
    char far *name;
    char template_body[STATUS_TEMPLATE_BODY_BYTES];
};

/* Twelve-byte species entry (bestiary_data+0x313e): name, then the far pointer
   to the kind's variant templates. */
struct status_species_group {
    char far *species_name;
    int variant_count;          /* +0x04 */
    struct status_class far *templates; /* +0x06 */
    int group_metadata;         /* +0x0a: remaining species-group metadata */
};

/* Master variant table entry (stride 33); the name at +0x1b is the
   state's display text ("you are no longer as %s" uses the same slot). */
struct status_descriptor {
    char before_name[STATUS_DESCRIPTOR_NAME_OFFSET];
    char far *name;             /* +0x1b */
    char entry_tail[STATUS_DESCRIPTOR_TAIL_BYTES]; /* +0x1f */
};

extern unsigned char video_class;
extern unsigned char bestiary_data;
#define species_group_table_base \
    ((unsigned char far *)&bestiary_data + STATUS_SPECIES_GROUP_TABLE_OFFSET)
extern unsigned char master_variant_table_end;
extern char far shared_message_buffer[];
#define status_layout                                          \
    (*(struct status_layout far *)                             \
          ((unsigned char far *)&video_class - \
           QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define status_species_groups \
    ((struct status_species_group far *)species_group_table_base)
#define status_descriptors \
    ((struct status_descriptor far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define status_message_buffer shared_message_buffer

#ifndef __clang__
extern void cleardevice(void);
#endif
#ifndef __clang__
extern void draw_layered_viewport_border(void);
#endif
#ifndef __clang__
extern void setcolor(int parameter);
#endif
#ifndef __clang__
extern void setfillstyle(int color, int parameter);
#endif
#ifndef __clang__
extern void rectangle(int first_x, int first_y,
                      int second_x, int second_y);
#endif
#ifndef __clang__
extern void moveto(int column, int row);
#endif
#ifndef __clang__
extern void draw_game_text(int parameter, char far *text);
#endif
#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern unsigned int strlen(char far *text);
#endif
#ifndef __clang__
extern void sprintf(char far *destination,
                    char far *format, ...);
#endif
#ifndef __clang__
extern void strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern void strcat(char far *destination, char far *source);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern void detach_and_free_effect(qmajik_actor far *actor,
                                   qmajik_effect_record far *record);
#endif
#ifndef __clang__
extern char far *choose_related_record(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int read_and_echo_key(void);
#endif

/* Draw the full-screen MONSTER STATUS sheet: the twelve stat rows as
   "cur/max" pairs, the species/type names (masked as Human townsperson
   while a creature-disguise effect holds and the hero lacks true sight
   counter, which instead strips the disguise and restores the glyph),
   level, alignment, and the CONDITION line assembled from the flag
   masks and effect kinds, wrapping at the panel edge; a hunger effect
   below the satiated threshold appends "hungry".  Waits for a key and
   clears the screen again.  maximum_or_condition_written and
   current_or_condition_row are reused scratch: the stat pair while
   listing stats, then a wrote-a-condition flag and the wrap row while
   listing conditions. */
int draw_monster_status_screen(qmajik_actor far *subject)
{
    unsigned char far *stat_bytes;
    int maximum_or_condition_written;
    int current_or_condition_row;
    unsigned int label_padding;
    int species_known;
    int flag_value;
    struct status_class far *template;
    qmajik_effect_record far *condition_effect;
    char formatted_detail[STATUS_SCRATCH_BUFFER_BYTES];
    register unsigned int stat_index;
    register int line_pad;

    cleardevice();
    draw_layered_viewport_border();
    setcolor(status_layout.text_colour);
    setfillstyle(STATUS_SOLID_FILL_PATTERN, status_layout.text_colour);

    if (status_layout.video_class == QMAJIK_EGA_VGA_VIDEO_CLASS)
        line_pad = STATUS_EGA_LINE_PADDING;
    else
        line_pad = STATUS_OTHER_LINE_PADDING;

    rectangle(
        status_layout.column_step * STATUS_TITLE_BOX_LEFT_COLUMN,
        status_layout.step_down / 2,
        status_layout.column_step * STATUS_TITLE_BOX_RIGHT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_STATS_BOX_TOP_ROW);
    rectangle(
        status_layout.column_step * STATUS_STATS_BOX_LEFT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_STATS_BOX_TOP_ROW,
        status_layout.column_step * STATUS_STATS_BOX_RIGHT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_STATS_BOX_BOTTOM_ROW);
    rectangle(
        status_layout.column_step * STATUS_DETAILS_BOX_LEFT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_DETAILS_BOX_TOP_ROW,
        status_layout.column_step * STATUS_DETAILS_BOX_RIGHT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_DETAILS_BOX_BOTTOM_ROW);
    rectangle(
        status_layout.column_step * STATUS_PROMPT_BOX_LEFT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_PROMPT_BOX_TOP_ROW,
        status_layout.column_step * STATUS_PROMPT_BOX_RIGHT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_PROMPT_BOX_BOTTOM_ROW);

    moveto(status_layout.column_step * STATUS_TITLE_COLUMN,
           status_layout.step_down / 2 + line_pad);
    draw_game_text(status_layout.text_colour, status_title);
    moveto(status_layout.column_step * STATUS_STAT_HEADING_COLUMN,
           (status_layout.char_height / 2 + line_pad) *
               STATUS_STAT_HEADING_ROW);
    draw_game_text(status_layout.text_colour, status_current_maximum);
    moveto(status_layout.column_step * STATUS_CONTINUE_COLUMN,
           (status_layout.char_height / 2 + line_pad) *
               STATUS_CONTINUE_ROW);
    draw_game_text(status_layout.text_colour, status_continue);

    stat_bytes = (unsigned char far *)subject->stats;
    for (stat_index = 0;
         stat_index < QMAJIK_BASE_STAT_COUNT;
         ++stat_index) {
        maximum_or_condition_written = total_actor_effect(
            subject, status_attribute_keys[stat_index],
            stat_bytes[QMAJIK_BASE_STAT_COUNT]);
        for (label_padding = 0;
             label_padding < STATUS_STAT_LABEL_WIDTH - strlen(
                                status_stat_names[stat_index]);
             ++label_padding)
            formatted_detail[label_padding] = ' ';
        formatted_detail[label_padding] = 0;
        sprintf(
            status_message_buffer, status_row_format,
            status_stat_names[stat_index], formatted_detail,
            maximum_or_condition_written, *stat_bytes);
        moveto(
            status_layout.column_step * STATUS_STAT_COLUMN,
            (status_layout.char_height / 2 + line_pad) * stat_index +
                (status_layout.char_height / 2 + line_pad) *
                    STATUS_FIRST_STAT_ROW);
        draw_game_text(status_layout.text_colour, status_message_buffer);
        ++stat_bytes;
    }

    while (stat_index < STATUS_STAT_ROW_COUNT) {
        switch (stat_index) {
        case STATUS_ROW_TO_HIT:
            maximum_or_condition_written = subject->stats->to_hit;
            goto summed_secondary_stat;
        case STATUS_ROW_DAMAGE:
            maximum_or_condition_written = subject->stats->damage;
summed_secondary_stat:
            current_or_condition_row = total_actor_effect(
                subject, status_attribute_keys[stat_index],
                maximum_or_condition_written);
            break;
        case STATUS_ROW_HIT_POINTS:
            maximum_or_condition_written = subject->stats->maximum_hit_points;
            current_or_condition_row = subject->stats->hit_points;
            break;
        case STATUS_ROW_MANA:
            maximum_or_condition_written = subject->stats->maximum_mana;
            current_or_condition_row = subject->stats->mana;
            break;
        case STATUS_ROW_SPEED:
            maximum_or_condition_written = subject->stats->working_pace;
            current_or_condition_row = pace_after_effects(subject);
            break;
        case STATUS_ROW_SEEING:
            maximum_or_condition_written = subject->stats->stealth;
            current_or_condition_row = total_actor_effect(
                subject, QMAJIK_TAG_SEEING,
                maximum_or_condition_written);
            break;
        }

        for (label_padding = 0;
             label_padding < STATUS_STAT_LABEL_WIDTH - strlen(
                                status_stat_names[stat_index]);
             ++label_padding)
            formatted_detail[label_padding] = ' ';
        formatted_detail[label_padding] = 0;
        sprintf(
            status_message_buffer, status_row_format,
            status_stat_names[stat_index], formatted_detail,
            current_or_condition_row, maximum_or_condition_written);
        moveto(
            status_layout.column_step * STATUS_STAT_COLUMN,
            (status_layout.char_height / 2 + line_pad) * stat_index +
                (status_layout.char_height / 2 + line_pad) *
                    STATUS_FIRST_STAT_ROW);
        draw_game_text(status_layout.text_colour, status_message_buffer);
        ++stat_index;
    }

    moveto(status_layout.column_step * STATUS_DETAIL_COLUMN,
           (status_layout.char_height / 2 + line_pad) *
               STATUS_SPECIES_ROW);
    template = status_species_groups[subject->kind_index].templates;
    template += subject->variant;

species_retry:
    species_known = 1;
    if ((condition_effect = find_record_by_kind(
             subject->effects, QMAJIK_EFFECT_CREATURE_DISGUISE)) != 0) {
        if (find_record_by_kind(shared_game_state.hero->effects,
                                QMAJIK_EFFECT_TRUE_SIGHT) != 0) {
            detach_and_free_effect(subject, condition_effect);
            if (subject->kind_index == STATUS_DISGUISED_KIND_7)
                subject->glyph = STATUS_KIND_7_RESTORED_GLYPH;
            else if (subject->kind_index == STATUS_DISGUISED_KIND_8)
                subject->glyph = STATUS_KIND_8_RESTORED_GLYPH;
            goto species_retry;
        }
        species_known = 0;
        sprintf(status_message_buffer,
                status_species_format,
                status_disguise_species);
        draw_game_text(status_layout.text_colour, status_message_buffer);
        moveto(
            status_layout.column_step * STATUS_DETAIL_COLUMN,
            (status_layout.char_height / 2 + line_pad) *
                STATUS_TYPE_ROW);
        sprintf(status_message_buffer,
                status_type_format,
                status_disguise_type);
    } else {
        sprintf(
            status_message_buffer, status_species_format,
            status_species_groups[subject->kind_index].species_name);
        draw_game_text(status_layout.text_colour, status_message_buffer);
        moveto(
            status_layout.column_step * STATUS_DETAIL_COLUMN,
            (status_layout.char_height / 2 + line_pad) *
                STATUS_TYPE_ROW);
        sprintf(status_message_buffer,
                status_type_format, template->name);
    }
    draw_game_text(status_layout.text_colour, status_message_buffer);

    moveto(status_layout.column_step * STATUS_DETAIL_COLUMN,
           (status_layout.char_height / 2 + line_pad) * STATUS_LEVEL_ROW);
    sprintf(status_message_buffer,
            status_level_format, subject->level);
    draw_game_text(status_layout.text_colour, status_message_buffer);

    moveto(status_layout.column_step * STATUS_DETAIL_COLUMN,
           (status_layout.char_height / 2 + line_pad) *
               STATUS_ALIGNMENT_ROW);
    sprintf(status_message_buffer, status_alignment_format,
            choose_related_record(subject));
    draw_game_text(status_layout.text_colour, status_message_buffer);

    moveto(status_layout.column_step * STATUS_DETAIL_COLUMN,
           (status_layout.char_height / 2 + line_pad) *
               STATUS_CONDITION_ROW);
    sprintf(status_message_buffer, status_condition_label);
    if (species_known == 0)
        goto render_conditions;

    maximum_or_condition_written = 0;
    current_or_condition_row = STATUS_CONDITION_FIRST_ROW;
    for (stat_index = 0;
         stat_index < STATUS_FLAG_CONDITION_COUNT;
         ++stat_index) {
        if (stat_index < STATUS_STATE_FLAG_CONDITION_COUNT)
            flag_value = subject->state_flags &
                         status_flag_conditions[stat_index].mask;
        else
            flag_value = subject->modes &
                         status_flag_conditions[stat_index].mask;
        if (flag_value == 0)
            continue;
        strcpy(
            formatted_detail,
            status_descriptors[
                status_flag_conditions[stat_index].descriptor &
                    QMAJIK_MASTER_VARIANT_INDEX_MASK].name);
        if (strlen(status_message_buffer) +
                strlen(formatted_detail) > STATUS_CONDITION_TEXT_COLUMNS) {
            draw_game_text(status_layout.text_colour,
                           status_message_buffer);
            moveto(
                status_layout.column_step * STATUS_CONDITION_WRAP_COLUMN,
                (status_layout.char_height / 2 + line_pad) *
                    current_or_condition_row);
            ++current_or_condition_row;
            sprintf(status_message_buffer,
                    status_wrapped_format, formatted_detail);
        } else {
            strcat(status_message_buffer, formatted_detail);
            strcat(status_message_buffer, status_comma);
        }
        maximum_or_condition_written = 1;
    }

    for (stat_index = 0;
         stat_index < STATUS_EFFECT_CONDITION_COUNT;
         ++stat_index) {
        if (status_effect_keys[stat_index] == 0)
            continue;
        if ((condition_effect = find_record_by_kind(
                 subject->effects, status_effect_keys[stat_index])) == 0)
            continue;
        if (condition_effect->magnitude == 0)
            continue;
        strcpy(
            formatted_detail,
            status_descriptors[
                status_effect_descriptors[stat_index]].name);
        if (strlen(status_message_buffer) +
                strlen(formatted_detail) > STATUS_CONDITION_TEXT_COLUMNS) {
            draw_game_text(status_layout.text_colour,
                           status_message_buffer);
            moveto(
                status_layout.column_step * STATUS_CONDITION_WRAP_COLUMN,
                (status_layout.char_height / 2 + line_pad) *
                    current_or_condition_row);
            ++current_or_condition_row;
            sprintf(status_message_buffer,
                    status_wrapped_format, formatted_detail);
        } else {
            strcat(status_message_buffer, formatted_detail);
            strcat(status_message_buffer, status_comma);
        }
        maximum_or_condition_written = 1;
    }

    if ((condition_effect = find_record_by_kind(
             subject->effects, QMAJIK_EFFECT_HUNGER)) != 0 &&
        condition_effect->magnitude < STATUS_FULLNESS_HUNGRY_BELOW) {
        if (strlen(status_message_buffer) +
                strlen(status_hungry) > STATUS_CONDITION_TEXT_COLUMNS) {
            draw_game_text(status_layout.text_colour,
                           status_message_buffer);
            moveto(
                status_layout.column_step * STATUS_CONDITION_WRAP_COLUMN,
                (status_layout.char_height / 2 + line_pad) *
                    current_or_condition_row);
            ++current_or_condition_row;
            draw_game_text(status_layout.text_colour, status_hungry);
        } else {
            strcat(status_message_buffer, status_hungry);
            draw_game_text(status_layout.text_colour,
                           status_message_buffer);
        }
        maximum_or_condition_written = 0;
        goto wait_for_key;
    }

    if (maximum_or_condition_written == 0)
        goto wait_for_key;
    status_message_buffer[
        strlen(status_message_buffer) - 1] = 0;

render_conditions:
    draw_game_text(status_layout.text_colour, status_message_buffer);

wait_for_key:
    read_and_echo_key();
    cleardevice();
    draw_layered_viewport_border();
    return 0;
}
