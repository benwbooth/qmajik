#include "gstate.h"
/* Actor/object description construction recovered from MAJIK.EXE. */

/*
 * Pool-record view of the effects walked here: the kind-0x1c number
 * effects carry a name index in their magnitude word (+0x12), and the
 * kind-0x95 name-slot effect carries the slot index there.
 */
struct related_record {
    struct related_record far *next;    /* +0x00 */
    struct related_record far *previous;/* +0x04 */
    unsigned int kind;                  /* +0x08: effect kind */
    unsigned int handler;               /* +0x0a: handler-table index */
    unsigned int flags;                 /* +0x0c: attach flags */
    unsigned int tag;                   /* +0x0e: second identifier */
    unsigned int strength;              /* +0x10 */
    unsigned int magnitude;             /* +0x12: name / slot index here */
};

/* Full creature-record view (49 bytes; recomp/NAMING.md). */
struct related_owner {
    struct related_owner far *next;     /* +0x00 */
    struct related_owner far *previous; /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    void far *leader;                   /* +0x0c: who it follows */
    void far *quarry;                   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats block */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 0x10 = confused */
    unsigned char glyph;                /* +0x2e: display code */
    unsigned char temperament;          /* +0x2f: chase-ladder rank, 0..8 */
};

/* One cell of the screen/terrain grid: glyph plus attribute byte
   (bit 1 = changed, bit 2 = seen). */
struct map_cell {
    unsigned char glyph;
    unsigned char attributes;
};

struct map_row {
    struct map_cell cells[50];
};

/*
 * Head of the fifty-byte creature template (catalog section 5): the name
 * list at +0x00 and the per-form name-index table at +0x04.
 */
struct subtype_definition {
    char far *name;                     /* +0x00: the kind's base name */
    unsigned int far *record_name_indices; /* +0x04: form -> name-entry index */
    int hit_dice_count;                 /* +0x08 */
    int hit_dice_faces;                 /* +0x0a */
    int hit_dice_base;                  /* +0x0c */
    long experience;                    /* +0x0e */
    unsigned char glyph;                /* +0x12 */
    unsigned char armour;               /* +0x13 */
    unsigned char shield;               /* +0x14 */
    unsigned char base_level;           /* +0x15 */
    unsigned char pace;                 /* +0x16 */
    unsigned char strength;             /* +0x17 */
    unsigned char intelligence;         /* +0x18 */
    unsigned char agility;              /* +0x19 */
    unsigned char wisdom;               /* +0x1a */
    unsigned char constitution;         /* +0x1b */
    unsigned char sixth_stat;           /* +0x1c: sixth stat, identity undetermined */
    unsigned char to_hit;               /* +0x1d */
    unsigned char damage;               /* +0x1e */
    unsigned char armour_base;          /* +0x1f */
    unsigned char stealth_base;         /* +0x20 */
    unsigned char modes;                /* +0x21 */
    int first_grants;                   /* +0x22: grant-table flag words */
    int second_grants;                  /* +0x24 */
    int third_grants;                   /* +0x26 */
    int fourth_grants;                  /* +0x28 */
    int fifth_grants;                   /* +0x2a */
    int sixth_grants;                   /* +0x2c */
    int traits;                         /* +0x2e */
    int flags;                          /* +0x30 */
};

/* Twelve-byte bestiary kind entry (nd004+0x3144). */
struct category_index {
    struct subtype_definition far *definitions; /* +0x00: the kind's templates */
    int template_count;                 /* +0x04 */
    unsigned char undecoded_a[6];       /* +0x06: not yet decoded */
};

/* Five-byte short descriptor (nd004+0): name pointer, rank last. */
struct name_entry {
    char far *name;
    unsigned char rank;
};

extern void far *find_record_by_key_8();
extern int random_below(int upper);
extern int remove_actor_effect_chain();
extern char far *strcpy(char far *destination, char far *source);
extern char far *strcat(char far *destination, char far *source);
extern int write_message_line(char far *message);
extern int randomize_text(char far *message);
extern unsigned char nd003a;
/* Despite its name this is the ACTING creature (+0x135); the hero lives
   in the current_actor macro below (+0x143).  Both names are pinned by
   the fragment manifests. */
#define secondary_actor \
    (*(struct related_owner far * far *) \
         (QMAJIK_GAME_DATA_BASE + 309U))
#define map_grid \
    (*(struct map_row far * far *)(QMAJIK_GAME_DATA_BASE + 315U))
#define current_actor \
    (*(struct related_owner far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
/* The forty-byte name slots (catalog: KIND_NAME_SLOTS). */
#define special_record_names \
    ((char far * far *)(&nd003a + 16944U))
#define description_buffer ((char far *)(&nd003a + 17120U))

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define name_entries (*(struct name_entry near (*)[1])((unsigned char near *)&nd004))
#define category_indices (*(struct category_index near (*)[1])((unsigned char near *)&nd004 + 12612))
#define related_choices (*(void far * near (*)[9])((unsigned char near *)&nd004 + 13590))
#define related_alert_text ((char near *)&nd004 + 16825)
#define related_fallback_text ((char near *)&nd004 + 16105)
#define related_prefix_text ((char near *)&nd004 + 13889)
#define related_separator_text ((char near *)&nd004 + 15186)
#define secondary_actor_text ((char near *)&nd004 + 16855)
#else
struct name_entry name_entries[1] = {{0, 0}};
struct category_index category_indices[1];
void far *related_choices[9];

char related_alert_text[] = "you see through the illusion!";
char related_fallback_text[] = "townsperson";
char related_prefix_text[] = "";
char related_separator_text[] = " ";
char secondary_actor_text[] = ", ";
#endif

/* Picks the phrase appended after the creature's name: a random one of
   the nine choices while it is disguised (effect kind 0x43d), otherwise
   the one its temperament selects. */
void far *choose_related_record(struct related_owner far *owner)
{
    if (find_record_by_key_8(owner->effects, 0x43d) != 0)
        return related_choices[random_below(9) - 1];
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
char far *describe_related_owner(struct related_owner far *owner)
{
    struct subtype_definition far *definitions;
    struct related_record far *record;

    if ((record = find_record_by_key_8(owner->effects, 0x95)) != 0) {
        strcpy(description_buffer, special_record_names[record->magnitude]);
        goto finished;
    }

    if ((record = find_record_by_key_8(owner->effects, 0x43d)) != 0) {
        if (find_record_by_key_8(current_actor->effects, 0x39) != 0) {
            write_message_line(related_alert_text);
            remove_actor_effect_chain(owner, record);
            map_grid[owner->row].cells[owner->column].attributes |= 1;

            switch (owner->kind_index) {
            case 7:
                owner->glyph = 0xa8;
                break;
            case 8:
                owner->glyph = 0xeb;
                break;
            case 16:
                owner->glyph = 0x0f;
                break;
            case 0:
                if (owner->variant == 7)
                    owner->glyph = 0x49;
                else
                    owner->glyph = 0x46;
                break;
            }
        } else {
            strcpy(description_buffer, related_fallback_text);
            goto finished;
        }
    }

    strcpy(description_buffer, related_prefix_text);
    record = find_record_by_key_8(owner->effects, 0x1c);
    while (record != 0) {
        definitions = category_indices[owner->kind_index].definitions;
        if (record->magnitude != 0x1b)
            strcat(description_buffer,
                        name_entries[
                            definitions[owner->variant]
                                .record_name_indices[record->magnitude]
                        ].name);
        else
            strcat(description_buffer, name_entries[record->magnitude].name);
        strcat(description_buffer, related_separator_text);
        record = record->next;
        record = find_record_by_key_8(record, 0x1c);
    }

    definitions = category_indices[owner->kind_index].definitions;
    strcat(description_buffer, definitions[owner->variant].name);

    if (secondary_actor != 0 &&
        find_record_by_key_8(secondary_actor->effects, 0x39) != 0) {
        strcat(description_buffer, secondary_actor_text);
        strcat(description_buffer,
                    (char far *)choose_related_record(owner));
    }

    if (current_actor != 0 && (current_actor->state_flags & 0x10) != 0)
        randomize_text(description_buffer);

finished:
    return description_buffer;
}
