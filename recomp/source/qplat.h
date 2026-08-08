#ifndef QMAJIK_PLATFORM_ADAPTERS_H
#define QMAJIK_PLATFORM_ADAPTERS_H

/* Semantic view of the segmented pointer representation used only at DOS
   library-call boundaries.  Gameplay code continues to store real pointers. */
typedef struct qmajik_far_pointer_words {
    uint16_t offset;
    uint16_t segment;
} qmajik_far_pointer_words;

typedef union qmajik_far_pointer_reference {
    void far *pointer;
    qmajik_far_pointer_words words;
} qmajik_far_pointer_reference;

/*
 * Central compile-time boundary between the exact Turbo C program and the
 * flat i686 SDL host.  Recovered translation units use the semantic macros
 * below without carrying platform conditionals through gameplay code.
 */
#ifdef QMAJIK_MODERN

#ifdef QMAJIK_MODERN64
#define QMAJIK_INITIALIZE_GAME_STATE()
#define QMAJIK_EQUIPMENT_STORAGE_BYTES sizeof(qmajik_equipment_slots)
#define QMAJIK_LIST_TABLE_STORAGE_BYTES(entry_count)                  \
    ((entry_count) * sizeof(void far *))
#define QMAJIK_PUT_FAR_IMAGE(x, y, image, operation)                    \
    putimage((x), (y), (image),                                         \
             (operation))
#define QMAJIK_CLEAR_FAR_POINTER(pointer_field) ((pointer_field) = 0)
#define QMAJIK_INSERT_AFTER_FIRST_EFFECT(owner, effect)                 \
    do {                                                               \
        if ((owner)->effects == 0)                                     \
            (owner)->effects = (effect);                               \
        else                                                           \
            insert_node_after((owner)->effects, (effect));             \
    } while (0)
#else
#define QMAJIK_INITIALIZE_GAME_STATE()
#define QMAJIK_EQUIPMENT_STORAGE_BYTES QMAJIK_EQUIPMENT_BUNDLE_BYTES
#define QMAJIK_LIST_TABLE_STORAGE_BYTES(entry_count)                  \
    ((entry_count) * QMAJIK_FAR_POINTER_BYTES)
#define QMAJIK_PUT_FAR_IMAGE(x, y, image, operation)                    \
    putimage((x), (y), (image), (operation))
#define QMAJIK_CLEAR_FAR_POINTER(pointer_field) ((pointer_field) = 0)
#define QMAJIK_INSERT_AFTER_FIRST_EFFECT(owner, effect)                 \
    insert_node_after((owner)->effects, (effect))
#endif

#define QMAJIK_RETURN_IF_AUDIO_UNAVAILABLE()                            \
    do {                                                               \
        if (qmajik_host_audio_available() == 0)                         \
            return 0;                                                  \
    } while (0)

/* DOS used configurable empty-loop counts for cursor flash/dwell timing.
   Native compilers remove those loops, so the host converts the recovered
   count to elapsed time and presents each animation phase first. */
#define QMAJIK_SPIN_DELAY(counter, iterations)                          \
    qmajik_host_spin_delay((iterations))

/* Turbo C materializes the initialized automatic reflection table used by
   map generation in the owning module's data segment.  Clang emits the same
   initializer in read-only constant storage instead.  Retain the named
   native copy so the writable map state and the following messages keep the
   original offsets without changing the recovered automatic array. */
#define QMAJIK_DECLARE_NATIVE_MAP_REFLECTION_TEMPLATE(name)             \
    int name[QMAJIK_DIRECTION_TABLE_ENTRIES] = {                        \
        QMAJIK_DIRECTION_CENTER, QMAJIK_DIRECTION_EAST,                 \
        QMAJIK_DIRECTION_NORTHEAST, QMAJIK_DIRECTION_NORTH,             \
        QMAJIK_DIRECTION_SOUTHEAST, QMAJIK_DIRECTION_SOUTHWEST,         \
        QMAJIK_DIRECTION_NORTHWEST, QMAJIK_DIRECTION_SOUTH,             \
        QMAJIK_DIRECTION_SOUTHWEST, QMAJIK_DIRECTION_WEST               \
    };

/* A null far pointer still addresses readable low memory under DOS.  Some
   recovered pool routines inspect a field before their loop tests the
   pointer itself.  Flat protected memory cannot perform that harmless read. */
#define QMAJIK_RETURN_IF_NULL_POOL_RECORD(record)                       \
    do {                                                               \
        if ((record) == 0)                                             \
            return 0;                                                  \
    } while (0)

/* Movement must become visible before the rest of the turn is simulated.
   DOS draws directly to video memory; SDL needs an explicit logical frame
   boundary after the completed player action. */
#define QMAJIK_PRESENT_COMPLETED_FRAME() qmajik_host_present()

#define QMAJIK_CALCULATE_TARGET_DISTANCE(distance, actor)               \
    do {                                                               \
        if ((actor)->quarry == 0) {                                    \
            (distance) = 0;                                            \
        } else {                                                       \
            (distance) = abs((actor)->row - (actor)->quarry->row);     \
            if ((distance) <                                           \
                    abs((actor)->column - (actor)->quarry->column))     \
                (distance) =                                           \
                    abs((actor)->column - (actor)->quarry->column);     \
        }                                                              \
    } while (0)

#else

#include <dos.h>

#define QMAJIK_INITIALIZE_GAME_STATE()
#define QMAJIK_EQUIPMENT_STORAGE_BYTES QMAJIK_EQUIPMENT_BUNDLE_BYTES
#define QMAJIK_LIST_TABLE_STORAGE_BYTES(entry_count)                  \
    ((entry_count) * QMAJIK_FAR_POINTER_BYTES)
#define QMAJIK_PUT_FAR_IMAGE(x, y, image, operation)                    \
    putimage((x), (y),                                                  \
             (*(qmajik_far_pointer_reference near *)&(image)).words.offset, \
             (*(qmajik_far_pointer_reference near *)&(image)).words.segment, \
             (operation))
#define QMAJIK_CLEAR_FAR_POINTER(pointer_field) ((pointer_field) = 0)
#define QMAJIK_INSERT_AFTER_FIRST_EFFECT(owner, effect)                 \
    insert_node_after((owner)->effects, (effect))
#define QMAJIK_RETURN_IF_AUDIO_UNAVAILABLE()
#define QMAJIK_SPIN_DELAY(counter, iterations)                          \
    for ((counter) = 0; (counter) < (iterations); ++(counter))         \
        ;
#define QMAJIK_DECLARE_NATIVE_MAP_REFLECTION_TEMPLATE(name)
#define QMAJIK_RETURN_IF_NULL_POOL_RECORD(record)
#define QMAJIK_PRESENT_COMPLETED_FRAME()

#define QMAJIK_CALCULATE_TARGET_DISTANCE(distance, actor)               \
    (distance) = abs((actor)->row - (actor)->quarry->row);              \
    if ((distance) < abs((actor)->column - (actor)->quarry->column))    \
        (distance) = abs((actor)->column - (actor)->quarry->column)

#endif

#endif
