#include "gstate.h"
/* Close-object action and closed-door effect-chain construction recovered from MAJIK.EXE. */

/* Partial creature view: only the banked-move word at +0x24 is used. */
struct close_actor {
    char header_and_pointers[0x24];     /* chain links, effects, quarry,
                                           stats, pack, hands (catalog 3) */
    int stored_moves;                   /* +0x24: banked turn credit */
};

/* Pool record header (recomp/NAMING.md). */
struct close_record {
    struct close_record far *next;
    struct close_record far *previous;
    unsigned int kind;          /* +0x08: 0x53 open, 0x54 closed */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c: set to 1 on the door records built here */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int magnitude;              /* +0x12 */
};

/* Item record (recomp/NAMING.md item family). */
struct close_object {
    void far *next;             /* +0x00 */
    void far *previous;         /* +0x04 */
    int level;                  /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct close_record far *effects;   /* +0x14: the object's effect chain */
};

/* Eleven-byte kind entry from a class table (catalog 7); only compared
   by address here. */
struct close_variant {
    char bytes[11];
};

/* One screen cell: glyph plus change/seen flag bits. */
struct close_display_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1: changed, redraw picks it up */
};

typedef struct close_display_cell close_display_row[50];

/* Game-state block at DS 4057 (catalog 11). */
struct close_shared_state {
    char state_before_display[0x13b];   /* game-state head, grid pointer,
                                           view corner, clock, events */
    close_display_row far *display;     /* +0x13b: the screen cell grid */
    struct close_actor far *creature_list; /* +0x13f: live-creature chain head */
    struct close_actor far *hero;       /* +0x143: the hero pointer (0x4_06B3) */
};

extern unsigned char nd003a;
extern char far shared_message_buffer[];
#define close_display \
    (*(close_display_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + 315U))
/* +0x143: the hero far pointer (0x4_06B3). */
#define close_hero \
    (*(struct close_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define close_kind_tables \
    ((struct close_variant far * far *)(&nd003a + 16765U))
/* Three consecutive 11-byte kind entries (nd003a+16622/16633/16644):
   the door kinds that get the full closed-door record chain. */
#define first_door_kind \
    (*(struct close_variant far *)(&nd003a + 16633U))
#define second_door_kind \
    (*(struct close_variant far *)(&nd003a + 16644U))
#define third_door_kind \
    (*(struct close_variant far *)(&nd003a + 16622U))
#define close_message_buffer shared_message_buffer
extern int play_sound_effect(int effect);
extern void far *find_record_by_key_8(void far *records, int kind);
extern int write_message_line(char far *message);
extern int detach_and_free_object_run(void far *owner, void far *record);
extern void far *create_at_head_20(void far *owner, int kind, int strength, int magnitude, int tag, int handler);
extern void far *create_word_record(int kind, int strength, int magnitude, int tag, int handler);
extern int insert_node_after(void far *position, void far *record);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern char far *format_item_display_name(void far *item);
extern int actor_minimum_value(void far *actor);
#ifdef QMAJIK_NATIVE_DATA_C172
#define missing_close_record_message ((char near *)&nd006 + 877)
#define close_message_prefix ((char near *)&nd006 + 881)
#else
static char missing_close_record_message[] = "cd1";
static char close_message_prefix[] = "you close the";
#endif

/* Close an adjacent open object: swap its open marker (kind 0x53) for
   a closed one (kind 0x54, magnitude 1). When the object is one of the
   three door kinds the closed door's full chain is built: a second
   0x54 record (tag 0x3ed, handler 0x79), a 0x45c record (the kind that
   blocks sight and placement, catalog 10) and a 0x91/0x413 guard of
   magnitude 0xce, and the square is flagged for redraw. The hero gets
   a message; the actor is always charged. Returns 0. */
int close_special_object(struct close_actor far *actor,
                         struct close_object far *object)
{
    struct close_record far *record;
    struct close_record far *created;

    play_sound_effect(0);
    record = find_record_by_key_8(object->effects, 0x53);
    if (record == 0) {
        write_message_line(missing_close_record_message);
        goto close_finished;
    }

    detach_and_free_object_run(object, record);
    created = create_at_head_20(object, 0x54, 0, 1, 0, 0);

    if (close_kind_tables[object->item_class] + object->kind ==
            &first_door_kind ||
        close_kind_tables[object->item_class] + object->kind ==
            &second_door_kind ||
        close_kind_tables[object->item_class] + object->kind ==
            &third_door_kind) {
        created->flags = 1;
        record = create_word_record(0x54, 0, 1, 0x3ed, 0x79);
        insert_node_after(created, record);
        record->flags = 1;
        created = create_word_record(0x45c, 0, 1, 0, 0);
        insert_node_after(record, created);
        record = create_word_record(0x91, 0, 0xce, 0x413, 0);
        insert_node_after(created, record);
        close_display[object->row][object->column].flags |= 1;
    }

    if (close_hero == actor) {
        strcpy(close_message_buffer, close_message_prefix);
        strcat(close_message_buffer, format_item_display_name(object));
        write_message_line(close_message_buffer);
    }

close_finished:
    actor->stored_moves += actor_minimum_value(actor);
    return 0;
}

#undef close_message_buffer
#undef third_door_kind
#undef second_door_kind
#undef first_door_kind
#undef close_kind_tables
#undef close_hero
#undef close_display
