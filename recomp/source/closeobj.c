#include "qapi.h"
#include "gstate.h"
/* Close-object action and closed-door effect-chain construction recovered from MAJIK.EXE. */

enum close_door_rule {
    CLOSE_DOOR_MARKER_MAGNITUDE = 1,
    CLOSE_DOOR_OPERATE_HANDLER = 121,
    CLOSE_DOOR_GUARD_MAGNITUDE = 206
};

extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define close_display \
    shared_game_state.screen_cells
#define close_hero shared_game_state.hero
#define close_kind_tables \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* Three table entries denote the door kinds that need the full closed chain. */
#define door_kind_four \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_FOUR_DATA_OFFSET))
#define door_kind_five \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_FIVE_DATA_OFFSET))
#define door_kind_six \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_SIX_DATA_OFFSET))
#define close_message_buffer shared_message_buffer
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect effect);
#endif
#ifndef __clang__
extern void far *find_record_by_kind(void far *records, int kind);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int detach_and_free_object_run(void far *owner, void far *record);
#endif
#ifndef __clang__
extern void far *prepend_contents_record(void far *owner, int kind, int strength, int magnitude, int tag, int handler);
#endif
#ifndef __clang__
extern void far *make_record(int kind, int strength, int magnitude, int tag, int handler);
#endif
#ifndef __clang__
extern int insert_node_after(void far *position, void far *record);
#endif
#ifndef __clang__
extern int strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int strcat(char far *destination, char far *source);
#endif
#ifndef __clang__
extern char far *format_item_display_name(void far *item);
#endif
#ifndef __clang__
extern int pace_after_effects(void far *actor);
#endif
#ifdef QMAJIK_COMMAND_DATA_OWNER
#define missing_close_record_message ((char near *)&command_message_data + 877)
#define close_message_prefix ((char near *)&command_message_data + 881)
#else
static char missing_close_record_message[] = "cd1";
static char close_message_prefix[] = "you close the";
#endif

/* Replace an open-container marker with a closed marker. Door items also
   receive an operate handler, a cell blocker, and a concealment guard;
   their screen cell is then marked for redraw. The hero gets a message,
   and every attempt consumes the actor's normal pace cost. */
int close_special_object(qmajik_actor far *actor,
                         qmajik_item far *object)
{
    qmajik_pool_record far *record;
    qmajik_pool_record far *created;

    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    record = find_record_by_kind(object->effects, QMAJIK_EFFECT_CONTAINER);
    if (record == 0) {
        write_message_line(missing_close_record_message);
        goto close_finished;
    }

    detach_and_free_object_run(object, record);
    created = prepend_contents_record(object, QMAJIK_EFFECT_CLOSED_CONTAINER,
                                      0, CLOSE_DOOR_MARKER_MAGNITUDE, 0, 0);

    if (close_kind_tables[object->item_class] + object->kind ==
            &door_kind_five ||
        close_kind_tables[object->item_class] + object->kind ==
            &door_kind_six ||
        close_kind_tables[object->item_class] + object->kind ==
            &door_kind_four) {
        created->flags = QMAJIK_RECORD_RUN_CONTINUES;
        record = make_record(QMAJIK_EFFECT_CLOSED_CONTAINER, 0,
                             CLOSE_DOOR_MARKER_MAGNITUDE,
                             QMAJIK_TAG_ON_OPERATE,
                             CLOSE_DOOR_OPERATE_HANDLER);
        insert_node_after(created, record);
        record->flags = QMAJIK_RECORD_RUN_CONTINUES;
        created = make_record(QMAJIK_EFFECT_BLOCKS_CELL, 0,
                              CLOSE_DOOR_MARKER_MAGNITUDE, 0, 0);
        insert_node_after(record, created);
        record = make_record(QMAJIK_EFFECT_DOOR_GUARD, 0,
                             CLOSE_DOOR_GUARD_MAGNITUDE,
                             QMAJIK_TAG_CONCEALED_ITEM, 0);
        insert_node_after(created, record);
        close_display[object->row][object->column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    }

    if (close_hero == actor) {
        strcpy(close_message_buffer, close_message_prefix);
        strcat(close_message_buffer, format_item_display_name(object));
        write_message_line(close_message_buffer);
    }

close_finished:
    actor->stored_moves += pace_after_effects(actor);
    return 0;
}

#undef close_message_buffer
#undef door_kind_six
#undef door_kind_five
#undef door_kind_four
#undef close_kind_tables
#undef close_hero
#undef close_display
