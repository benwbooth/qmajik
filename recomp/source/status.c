#include "gstate.h"
/* Full-screen monster status display and condition listing. */

/* Effect record view; kind at +0x08, magnitude at +0x12. */
struct status_record {
    struct status_record far *next;
    char previous_link[4];      /* +0x04 */
    int kind;                   /* +0x08 */
    char handler_to_strength[8];        /* +0x0a..+0x11 */
    int magnitude;              /* +0x12 */
};

/* 28-byte stats block (catalog 4).  The panel prints the +0x00 copies
   in its MAX column and totals effects over the +0x06 bases for CUR. */
struct status_statistics {
    unsigned char stat_copy[6];         /* +0x00: working copies */
    unsigned char stat_base[6];         /* +0x06: the six base stats */
    unsigned char to_hit;               /* +0x0c */
    unsigned char damage;               /* +0x0d */
    int maximum_health;                 /* +0x0e */
    int health;                         /* +0x10 */
    unsigned char maximum_mana;         /* +0x12: the shims read this byte as morale */
    unsigned char mana;                 /* +0x13 */
    unsigned long experience;           /* +0x14 */
    unsigned char speed;                /* +0x18: working pace */
    unsigned char pace;                 /* +0x19: pace trait */
    unsigned char seeing;               /* +0x1a: the "seeing" row (the shims call it stealth) */
};

/* Creature record (recomp/NAMING.md). */
struct status_actor {
    struct status_actor far *next;      /* +0x00 */
    struct status_actor far *previous;  /* +0x04 */
    struct status_record far *effects;  /* +0x08: the creature's effect chain */
    void far *owner;                    /* +0x0c */
    void far *quarry;                   /* +0x10 */
    struct status_statistics far *statistics;   /* +0x14 */
    void far *pack;                     /* +0x18 */
    void far *slots;                    /* +0x1c */
    char spare_bytes[4];                /* +0x20 */
    int stored_moves;                   /* +0x24 */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27: indexes the species table */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: the first four condition masks */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: the last three condition masks */
};

/* Display setup block view (video_class - 0x971 = 0x5_1940, catalog 12). */
struct status_layout {
    char setup_head[0x971];
    int video_class;            /* +0x971 (0x5_22B1): 0 CGA mono, 1 EGA/VGA, 2 CGA colour */
    char line_and_colour_words[0x20];
    int column_step;            /* +0x993 (0x5_22D3): pixel step per text column
                                   (the shims read this word as MESSAGE_X) */
    char char_metrics[8];
    int text_color;             /* +0x99d (0x5_22DD) */
    char colour_words[4];
    int step_down;              /* +0x9a3 (0x5_22E3): square's pixel step down */
    char run_words[4];
    int char_height;            /* +0x9a9 (0x5_22E9) */
};

/* Game-state view; only the hero pointer at +0x143 is read. */
struct status_shared_state {
    char before_hero[0x143];
    struct status_actor far *hero;
};

/* Fifty-byte variant template (catalog 5); the name opens it. */
struct status_class {
    char far *name;
    char template_body[0x2e];
};

/* Twelve-byte species entry (nd004+0x313e): name, then the far pointer
   to the kind's variant templates. */
struct status_species_group {
    char far *species_name;
    char undecoded[2];
    struct status_class far *templates; /* +0x06 */
    char undecoded_tail[2];
};

/* Master variant table entry (stride 33); the name at +0x1b is the
   state's display text ("you are no longer as %s" uses the same slot). */
struct status_descriptor {
    char before_name[0x1b];
    char far *name;             /* +0x1b */
    char undecoded_tail[2];
};

#ifndef QMAJIK_STATUS_FLAG_CONDITION_DEFINED
struct status_flag_condition {
    unsigned int mask;
    unsigned int descriptor;
};
#endif

extern unsigned char video_class;
extern unsigned char nd004;
#define species_group_table_base ((unsigned char far *)&nd004 + 0x313e)
extern unsigned char master_variant_table_end;
extern char far shared_message_buffer[];
#define status_layout                                          \
    (*(struct status_layout far *)                             \
          ((unsigned char far *)&video_class - 2417U))
#define status_shared \
    (*(struct status_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define status_species_groups \
    ((struct status_species_group far *)species_group_table_base)
#define status_descriptors \
    ((struct status_descriptor far *)(&master_variant_table_end - 4257U))
#define status_message_buffer shared_message_buffer

#ifndef QMAJIK_C38740_DATA_OWNER
char status_title[] = "MONSTER STATUS";
char status_current_maximum[] = "CUR/MAX";
char status_continue[] = "  any key to continue";
char status_row_format[] = "%s:%s %d/%d";
char status_species_format[] = "SPECIE:    %s";
char status_disguise_species[] = "Human";
char status_type_format[] = "TYPE:      %s";
char status_disguise_type[] = "townsperson";
char status_level_format[] = "LEVEL:     %d";
char status_alignment_format[] = "ALIGNMENT: %s";
char status_condition_label[] = "CONDITION: ";
char status_wrapped_format[] = "%s,";
char status_comma[] = ",";
char status_hungry[] = "hungry";

char status_name_strength[] = "strength";
char status_name_dexterity[] = "dexterity";
char status_name_constitution[] = "constitution";
char status_name_intelligence[] = "intelligence";
char status_name_wisdom[] = "wisdom";
char status_name_charisma[] = "charisma";
char status_name_to_hit[] = "to hit";
char status_name_to_damage[] = "to damage";
char status_name_hit_points[] = "hit points";
char status_name_mana[] = "mana";
char status_name_speed[] = "speed";
char status_name_seeing[] = "seeing";

char far *status_stat_names[12] = {
    status_name_strength,
    status_name_dexterity,
    status_name_constitution,
    status_name_intelligence,
    status_name_wisdom,
    status_name_charisma,
    status_name_to_hit,
    status_name_to_damage,
    status_name_hit_points,
    status_name_mana,
    status_name_speed,
    status_name_seeing
};

unsigned int status_attribute_keys[8] = {
    0x406, 0x41e, 0x461, 0x41b, 0x460, 0x462, 0x408, 0x409
};

unsigned int status_effect_keys[30] = {
    0x000, 0x030, 0x038, 0x04a, 0x04b, 0x04c, 0x000, 0x000,
    0x089, 0x07f, 0x080, 0x000, 0x086, 0x000, 0x087, 0x08f,
    0x000, 0x000, 0x097, 0x8014, 0x009, 0x01d, 0x02a, 0x032,
    0x041, 0x050, 0x05e, 0x07e, 0x05d, 0x0a8
};

struct status_flag_condition status_flag_conditions[7] = {
    {0x0008, 0x8082},
    {0x0010, 0x809c},
    {0x0020, 0x8041},
    {0x0040, 0x8042},
    {0x0010, 0x8055},
    {0x0020, 0x8057},
    {0x0080, 0x808a}
};

unsigned int status_effect_descriptors[30] = {
    138, 11, 71, 31, 70, 29, 65, 66, 139, 6,
    7, 130, 131, 85, 132, 24, 87, 156, 113, 20,
    99, 23, 102, 30, 100, 101, 127, 128, 162, 170
};
#endif

extern void cleardevice(void);
extern void draw_layered_viewport_border(void);
extern void setcolor(int parameter);
extern void setfillstyle(int color, int parameter);
extern void rectangle(int first_x, int first_y,
                      int second_x, int second_y);
extern void moveto(int column, int row);
extern void draw_game_text(int parameter, char far *text);
extern int total_actor_effect();
extern int pace_after_effects();
extern unsigned int strlen(char far *text);
extern void sprintf(char far *destination,
                    char far *format, ...);
extern void strcpy(char far *destination, char far *source);
extern void strcat(char far *destination, char far *source);
extern void far *find_record_by_kind();
extern void detach_and_free_effect(struct status_actor far *actor,
                                      struct status_record far *record);
extern char far *choose_related_record(struct status_actor far *actor);
extern int read_and_echo_key(void);

/* Draw the full-screen MONSTER STATUS sheet: the twelve stat rows as
   "cur/max" pairs, the species/type names (masked as Human townsperson
   while a kind-0x43d disguise holds and the hero lacks the kind-0x39
   counter, which instead strips the disguise and restores the glyph),
   level, alignment, and the CONDITION line assembled from the flag
   masks and effect kinds, wrapping every 35 characters; a kind-0x59
   food effect under 100 appends "hungry".  Waits for a key and clears
   the screen again.  shown_value and current_value are reused scratch:
   the stat pair while listing stats, then a wrote-a-condition flag and
   the wrap row while listing conditions. */
int draw_monster_status_screen(struct status_actor far *subject)
{
    unsigned char far *stat_bytes;
    int shown_value;
    int current_value;
    unsigned int padding;
    int species_known;
    int flag_value;
    struct status_class far *template;
    struct status_record far *found;
    char scratch[36];
    register unsigned int stat_index;
    register int line_pad;

    cleardevice();
    draw_layered_viewport_border();
    setcolor(status_layout.text_color);
    setfillstyle(1, status_layout.text_color);

    if (status_layout.video_class == 1)
        line_pad = 3;
    else
        line_pad = 5;

    rectangle(
        status_layout.column_step * 0x17,
        status_layout.step_down / 2,
        status_layout.column_step * 0x24,
        (status_layout.char_height / 2 + line_pad) * 2);
    rectangle(
        status_layout.column_step * 4,
        (status_layout.char_height / 2 + line_pad) * 2,
        status_layout.column_step * 0x18,
        (status_layout.char_height / 2 + line_pad) * 0x13);
    rectangle(
        status_layout.column_step * 0x1d,
        (status_layout.char_height / 2 + line_pad) * 4,
        status_layout.column_step * 0x3e,
        (status_layout.char_height / 2 + line_pad) * 0x14);
    rectangle(
        status_layout.column_step * 0x13,
        (status_layout.char_height / 2 + line_pad) * 0x14,
        status_layout.column_step * 0x27,
        (status_layout.char_height / 2 + line_pad) * 0x16);

    moveto(status_layout.column_step * 0x18,
           status_layout.step_down / 2 + line_pad);
    draw_game_text(status_layout.text_color, status_title);
    moveto(status_layout.column_step * 0x10,
           (status_layout.char_height / 2 + line_pad) * 3);
    draw_game_text(status_layout.text_color, status_current_maximum);
    moveto(status_layout.column_step * 0x14,
           (status_layout.char_height / 2 + line_pad) * 0x15);
    draw_game_text(status_layout.text_color, status_continue);

    stat_bytes = (unsigned char far *)subject->statistics;
    for (stat_index = 0; stat_index < 6; ++stat_index) {
        shown_value = total_actor_effect(
            subject, status_attribute_keys[stat_index], stat_bytes[6]);
        for (padding = 0;
             padding < 12 - strlen(
                                status_stat_names[stat_index]);
             ++padding)
            scratch[padding] = ' ';
        scratch[padding] = 0;
        sprintf(
            status_message_buffer, status_row_format,
            status_stat_names[stat_index], scratch,
            shown_value, *stat_bytes);
        moveto(
            status_layout.column_step * 5,
            (status_layout.char_height / 2 + line_pad) * stat_index +
                (status_layout.char_height / 2 + line_pad) * 5);
        draw_game_text(status_layout.text_color, status_message_buffer);
        ++stat_bytes;
    }

    while (stat_index < 12) {
        switch (stat_index) {
        case 6:
            shown_value = subject->statistics->to_hit;
            goto summed_secondary_stat;
        case 7:
            shown_value = subject->statistics->damage;
summed_secondary_stat:
            current_value = total_actor_effect(
                subject, status_attribute_keys[stat_index], shown_value);
            break;
        case 8:
            shown_value = subject->statistics->maximum_health;
            current_value = subject->statistics->health;
            break;
        case 9:
            shown_value = subject->statistics->maximum_mana;
            current_value = subject->statistics->mana;
            break;
        case 10:
            shown_value = subject->statistics->speed;
            current_value = pace_after_effects(subject);
            break;
        case 11:
            shown_value = subject->statistics->seeing;
            current_value = total_actor_effect(subject, 0x410, shown_value);
            break;
        }

        for (padding = 0;
             padding < 12 - strlen(
                                status_stat_names[stat_index]);
             ++padding)
            scratch[padding] = ' ';
        scratch[padding] = 0;
        sprintf(
            status_message_buffer, status_row_format,
            status_stat_names[stat_index], scratch,
            current_value, shown_value);
        moveto(
            status_layout.column_step * 5,
            (status_layout.char_height / 2 + line_pad) * stat_index +
                (status_layout.char_height / 2 + line_pad) * 5);
        draw_game_text(status_layout.text_color, status_message_buffer);
        ++stat_index;
    }

    moveto(status_layout.column_step * 0x1e,
           (status_layout.char_height / 2 + line_pad) * 5);
    template = status_species_groups[subject->kind_index].templates;
    template += subject->variant;

species_retry:
    species_known = 1;
    if ((found = find_record_by_kind(subject->effects, 0x43d)) != 0) {
        if (find_record_by_kind(status_shared.hero->effects, 0x39) != 0) {
            detach_and_free_effect(subject, found);
            if (subject->kind_index == 7)
                subject->glyph = 0xa8;
            else if (subject->kind_index == 8)
                subject->glyph = 0xeb;
            goto species_retry;
        }
        species_known = 0;
        sprintf(status_message_buffer,
                status_species_format,
                status_disguise_species);
        draw_game_text(status_layout.text_color, status_message_buffer);
        moveto(
            status_layout.column_step * 0x1e,
            (status_layout.char_height / 2 + line_pad) * 6);
        sprintf(status_message_buffer,
                status_type_format,
                status_disguise_type);
    } else {
        sprintf(
            status_message_buffer, status_species_format,
            status_species_groups[subject->kind_index].species_name);
        draw_game_text(status_layout.text_color, status_message_buffer);
        moveto(
            status_layout.column_step * 0x1e,
            (status_layout.char_height / 2 + line_pad) * 6);
        sprintf(status_message_buffer,
                status_type_format, template->name);
    }
    draw_game_text(status_layout.text_color, status_message_buffer);

    moveto(status_layout.column_step * 0x1e,
           (status_layout.char_height / 2 + line_pad) * 7);
    sprintf(status_message_buffer,
            status_level_format, subject->level);
    draw_game_text(status_layout.text_color, status_message_buffer);

    moveto(status_layout.column_step * 0x1e,
           (status_layout.char_height / 2 + line_pad) * 8);
    sprintf(status_message_buffer, status_alignment_format,
            choose_related_record(subject));
    draw_game_text(status_layout.text_color, status_message_buffer);

    moveto(status_layout.column_step * 0x1e,
           (status_layout.char_height / 2 + line_pad) * 9);
    sprintf(status_message_buffer, status_condition_label);
    if (species_known == 0)
        goto render_conditions;

    shown_value = 0;
    current_value = 10;
    for (stat_index = 0; stat_index < 7; ++stat_index) {
        if (stat_index < 4)
            flag_value = subject->state_flags &
                         status_flag_conditions[stat_index].mask;
        else
            flag_value = subject->modes &
                         status_flag_conditions[stat_index].mask;
        if (flag_value == 0)
            continue;
        strcpy(
            scratch,
            status_descriptors[
                status_flag_conditions[stat_index].descriptor & 0x7fff].name);
        if (strlen(status_message_buffer) +
                strlen(scratch) > 0x23) {
            draw_game_text(status_layout.text_color,
                           status_message_buffer);
            moveto(
                status_layout.column_step * 0x20,
                (status_layout.char_height / 2 + line_pad) * current_value);
            ++current_value;
            sprintf(status_message_buffer,
                    status_wrapped_format, scratch);
        } else {
            strcat(status_message_buffer, scratch);
            strcat(status_message_buffer, status_comma);
        }
        shown_value = 1;
    }

    for (stat_index = 0; stat_index < 30; ++stat_index) {
        if (status_effect_keys[stat_index] == 0)
            continue;
        if ((found = find_record_by_kind(
                 subject->effects, status_effect_keys[stat_index])) == 0)
            continue;
        if (found->magnitude == 0)
            continue;
        strcpy(
            scratch,
            status_descriptors[
                status_effect_descriptors[stat_index]].name);
        if (strlen(status_message_buffer) +
                strlen(scratch) > 0x23) {
            draw_game_text(status_layout.text_color,
                           status_message_buffer);
            moveto(
                status_layout.column_step * 0x20,
                (status_layout.char_height / 2 + line_pad) * current_value);
            ++current_value;
            sprintf(status_message_buffer,
                    status_wrapped_format, scratch);
        } else {
            strcat(status_message_buffer, scratch);
            strcat(status_message_buffer, status_comma);
        }
        shown_value = 1;
    }

    if ((found = find_record_by_kind(subject->effects, 0x59)) != 0 &&
        found->magnitude < 100) {
        if (strlen(status_message_buffer) +
                strlen(status_hungry) > 0x23) {
            draw_game_text(status_layout.text_color,
                           status_message_buffer);
            moveto(
                status_layout.column_step * 0x20,
                (status_layout.char_height / 2 + line_pad) * current_value);
            ++current_value;
            draw_game_text(status_layout.text_color, status_hungry);
        } else {
            strcat(status_message_buffer, status_hungry);
            draw_game_text(status_layout.text_color,
                           status_message_buffer);
        }
        shown_value = 0;
        goto wait_for_key;
    }

    if (shown_value == 0)
        goto wait_for_key;
    status_message_buffer[
        strlen(status_message_buffer) - 1] = 0;

render_conditions:
    draw_game_text(status_layout.text_color, status_message_buffer);

wait_for_key:
    read_and_echo_key();
    cleardevice();
    draw_layered_viewport_border();
    return 0;
}
