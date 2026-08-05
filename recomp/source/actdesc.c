#include "qapi.h"
#include "gstate.h"
/* Actor/object description construction recovered from MAJIK.EXE. */

enum actor_description_rule {
    ACTOR_DESC_CHOICE_COUNT = 9,
    ACTOR_NUMBER_EFFECT = 28,
    ACTOR_GLOBAL_NAME_INDEX = 27,
    ACTOR_DESC_KIND_16 = 16,
    ACTOR_DESC_KIND_16_GLYPH = 15,
    ACTOR_DESC_TOWNSFOLK_KIND = 0,
    ACTOR_DESC_TOWN_VARIANT = 7,
    ACTOR_DESC_TOWN_SPECIAL_GLYPH = 73,
    ACTOR_DESC_TOWN_DEFAULT_GLYPH = 70
};

/* Five-byte short descriptor (bestiary_data+0): name pointer, rank last. */
struct name_entry {
    char far *name;
    unsigned char rank;
};

#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern char far *strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern char far *strcat(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int randomize_text(char far *message);
#endif
extern unsigned char item_definition_data;
/* Despite its name this is the ACTING creature (+0x135); the hero lives
   in the current_actor macro below (+0x143).  Both names are pinned by
   the fragment manifests. */
#define secondary_actor \
    shared_game_state.focus_actor
#define map_grid \
    (*(qmajik_display_grid_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define current_actor \
    shared_game_state.hero
/* The forty-byte name slots (catalog: KIND_NAME_SLOTS). */
#define special_record_names \
    ((char far * far *)(&item_definition_data + 16944U))
#define description_buffer ((char far *)(&item_definition_data + 17120U))

#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define name_entries (*(struct name_entry near (*)[1])((unsigned char near *)&bestiary_data))
#define category_indices (*(qmajik_actor_kind near (*)[1])((unsigned char near *)&bestiary_data + 12612))
#define related_choices (*(void far * near (*)[ACTOR_DESC_CHOICE_COUNT])((unsigned char near *)&bestiary_data + 13590))
#define related_alert_text ((char near *)&bestiary_data + 16825)
#define related_fallback_text ((char near *)&bestiary_data + 16105)
#define related_prefix_text ((char near *)&bestiary_data + 13889)
#define related_separator_text ((char near *)&bestiary_data + 15186)
#define secondary_actor_text ((char near *)&bestiary_data + 16855)
#else
struct name_entry name_entries[1] = {{0, 0}};
qmajik_actor_kind category_indices[1];
void far *related_choices[ACTOR_DESC_CHOICE_COUNT];

char related_alert_text[] = "you see through the illusion!";
char related_fallback_text[] = "townsperson";
char related_prefix_text[] = "";
char related_separator_text[] = " ";
char secondary_actor_text[] = ", ";
#endif

/* Picks the phrase appended after the creature's name: a random one of
   the nine choices while it is disguised (effect kind 0x43d), otherwise
   the one its temperament selects. */
void far *choose_related_record(qmajik_actor far *owner)
{
    if (find_record_by_kind(owner->effects, QMAJIK_EFFECT_CREATURE_DISGUISE) != 0)
        return related_choices[
            random_below(ACTOR_DESC_CHOICE_COUNT) - 1];
    return related_choices[owner->temperament];
}

/* Builds the creature's display name in the shared buffer.  A kind-0x95
   name-slot effect short-circuits to its stored name.  A disguise
   (kind 0x43d) reads as "townsperson" unless the hero carries true sight
   (kind 0x39), in which case the disguise is stripped, the square marked
   changed, and the true glyph restored per kind.  Otherwise the name is
   the kind-0x1c number effects' adjectives followed by the template
   name, plus a temperament phrase when the acting creature has effect
   0x39; a confused hero (state flag 0x10) reads it garbled. */
char far *describe_related_owner(qmajik_actor far *owner)
{
    qmajik_actor_template far *definitions;
    qmajik_pool_record far *record;

    if ((record = find_record_by_kind(
             owner->effects, QMAJIK_EFFECT_CREATURE_NAME)) != 0) {
        strcpy(description_buffer, special_record_names[record->magnitude]);
        goto finished;
    }

    if ((record = find_record_by_kind(owner->effects, QMAJIK_EFFECT_CREATURE_DISGUISE)) != 0) {
        if (find_record_by_kind(
                current_actor->effects, QMAJIK_EFFECT_TRUE_SIGHT) != 0) {
            write_message_line(related_alert_text);
            detach_and_free_effect(owner, record);
            map_grid[owner->row].cells[owner->column].flags |=
                QMAJIK_TERRAIN_CHANGED;

            switch (owner->kind_index) {
            case STATUS_DISGUISED_KIND_7:
                owner->glyph = STATUS_KIND_7_RESTORED_GLYPH;
                break;
            case STATUS_DISGUISED_KIND_8:
                owner->glyph = STATUS_KIND_8_RESTORED_GLYPH;
                break;
            case ACTOR_DESC_KIND_16:
                owner->glyph = ACTOR_DESC_KIND_16_GLYPH;
                break;
            case ACTOR_DESC_TOWNSFOLK_KIND:
                if (owner->variant == ACTOR_DESC_TOWN_VARIANT)
                    owner->glyph = ACTOR_DESC_TOWN_SPECIAL_GLYPH;
                else
                    owner->glyph = ACTOR_DESC_TOWN_DEFAULT_GLYPH;
                break;
            }
        } else {
            strcpy(description_buffer, related_fallback_text);
            goto finished;
        }
    }

    strcpy(description_buffer, related_prefix_text);
    record = find_record_by_kind(owner->effects, ACTOR_NUMBER_EFFECT);
    while (record != 0) {
        definitions = category_indices[owner->kind_index].variants;
        if (record->magnitude != ACTOR_GLOBAL_NAME_INDEX)
            strcat(description_buffer,
                        name_entries[
                            definitions[owner->variant]
                                .form_name_indices[record->magnitude]
                        ].name);
        else
            strcat(description_buffer, name_entries[record->magnitude].name);
        strcat(description_buffer, related_separator_text);
        record = record->next;
        record = find_record_by_kind(record, ACTOR_NUMBER_EFFECT);
    }

    definitions = category_indices[owner->kind_index].variants;
    strcat(description_buffer, definitions[owner->variant].name);

    if (secondary_actor != 0 &&
        find_record_by_kind(
            secondary_actor->effects, QMAJIK_EFFECT_TRUE_SIGHT) != 0) {
        strcat(description_buffer, secondary_actor_text);
        strcat(description_buffer,
                    (char far *)choose_related_record(owner));
    }

    if (current_actor != 0 &&
        (current_actor->state_flags & QMAJIK_CREATURE_CONFUSED) != 0)
        randomize_text(description_buffer);

finished:
    return description_buffer;
}
