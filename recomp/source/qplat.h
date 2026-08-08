#ifndef QMAJIK_PLATFORM_ADAPTERS_H
#define QMAJIK_PLATFORM_ADAPTERS_H

/*
 * Central compile-time boundary between the exact Turbo C program and the
 * flat i686 SDL host.  Recovered translation units use the semantic macros
 * below without carrying platform conditionals through gameplay code.
 */
#ifdef QMAJIK_MODERN

/* Turbo C passes a far pointer as separate offset and segment words at the
   four recovered wipe-image call sites.  Reassemble those words explicitly
   for the flat i686 host instead of making putimage guess from a pointer's
   numeric value. */
#define QMAJIK_PUT_FAR_IMAGE(x, y, offset, segment, operation)         \
    putimage((x), (y),                                                 \
             (void *)((((unsigned long)(unsigned short)(segment))      \
                        << 16) |                                      \
                       (unsigned long)(unsigned short)(offset)),       \
             (operation))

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

/* Native code can name the recovered timing variables directly.  Turbo C
   must retain the original DGROUP-relative expression so its relocation and
   instruction bytes remain identical to MAJIK.EXE. */
#define QMAJIK_CURSOR_DELAY(anchor, offset, value) (value)

/* A Turbo near pointer is an offset inside the owning translation unit's
   data segment.  Flat native code must use the corresponding C object. */
#define QMAJIK_MODULE_NEAR_STRING(symbol, offset) (symbol)
#define QMAJIK_MODULE_NEAR_VALUE(type, base, offset)                    \
    (*(type near *)((unsigned char near *)(base) + (offset)))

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

/* Resolve a recovered near offset through its semantic object on a flat
   host.  The DOS build retains the original module-relative expression. */
#define QMAJIK_MODULE_RELATIVE_STRING(symbol, base, offset) (symbol)

/* Movement must become visible before the rest of the turn is simulated.
   DOS draws directly to video memory; SDL needs an explicit logical frame
   boundary after the completed player action. */
#define QMAJIK_PRESENT_COMPLETED_FRAME() qmajik_host_present()

/* The DOS linker lays the item text pool immediately after its factory
   object.  Native linkers may reorder those independent C objects, so modern
   code addresses the pool by its real symbol instead of crossing an object
   boundary. */
#define QMAJIK_ITEM_NAME_BUFFER_ADDRESS(data_array, factory_address, factory_offset, pool_offset) \
    ((char far *)&(data_array)[(factory_offset) - (pool_offset)])
#define QMAJIK_ITEM_NAME_TEXT_ADDRESS(data_array, factory_address, factory_offset, pool_offset) \
    ((char far *)&(data_array)[(factory_offset) - (pool_offset)])

/* DOS presents the factory definitions and the following item-name pool as
   one DGROUP byte range.  Native compilers may place the two C objects in
   either order, so select the real owner on the modern build instead of
   walking out of one object into unrelated storage. */
#define QMAJIK_ITEM_FACTORY_ADDRESS(definition_data, name_bytes, factory_offset, name_pool_offset) \
    ((unsigned char far *)((factory_offset) >= (name_pool_offset)       \
        ? &(name_bytes)[(factory_offset) - (name_pool_offset)]         \
        : (unsigned char far *)&(definition_data) +                    \
              (factory_offset) - QMAJIK_FACTORY_ENCHANTMENT_TABLE_OFFSET))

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

#define QMAJIK_ATTACH_CONCEALMENT(item, record)                         \
    attach_generation_record(                                          \
        (qmajik_generation_record far * far *)&(item)->effects,         \
        (qmajik_generation_record far *)(record), 0)

#define QMAJIK_DECLARE_NATIVE_PICTURE_RECORDS                           \
    static qmajik_packed_bitmap                                        \
        native_picture_records[GRAPHICS_PACKED_PICTURE_KINDS]          \
                              [GRAPHICS_PACKED_PICTURE_PLANES];
#define QMAJIK_PICTURE_RECORDS(tile_name) native_picture_records

#define QMAJIK_DECLARE_NATIVE_ACTOR_DESCRIPTION_BUFFER                  \
    static char native_actor_description_buffer[                       \
        QMAJIK_ACTOR_DESCRIPTION_CAPACITY];
#define QMAJIK_ACTOR_DESCRIPTION_BUFFER(item_data)                      \
    native_actor_description_buffer

#define QMAJIK_GLYPH_ENABLED(glyph, plane)                              \
    (picture_records[(glyph)][(plane)].byte_count)
#define QMAJIK_GLYPH_WIDTH(glyph, plane)                                \
    (picture_records[(glyph)][(plane)].width)
#define QMAJIK_GLYPH_HEIGHT(glyph, plane)                               \
    (picture_records[(glyph)][(plane)].height)
#define QMAJIK_GLYPH_BITS(glyph, plane)                                 \
    (picture_records[(glyph)][(plane)].bits)
#define QMAJIK_GLYPH_PLANE_COLOR(plane)                                \
    ((plane) == 0 ? glyph_primary_plane_colour :                       \
     (plane) == 1 ? glyph_secondary_plane_colour :                     \
                    glyph_tertiary_plane_colour)

#else

#define QMAJIK_PUT_FAR_IMAGE(x, y, offset, segment, operation)         \
    putimage((x), (y), (offset), (segment), (operation))
#define QMAJIK_RETURN_IF_AUDIO_UNAVAILABLE()
#define QMAJIK_SPIN_DELAY(counter, iterations)                          \
    for ((counter) = 0; (counter) < (iterations); ++(counter))         \
        ;
#define QMAJIK_CURSOR_DELAY(anchor, offset, value)                      \
    (*(int far *)((unsigned char far *)&(anchor) - (offset)))
#define QMAJIK_MODULE_NEAR_STRING(symbol, offset)                       \
    ((char near *)(offset))
#define QMAJIK_MODULE_NEAR_VALUE(type, base, offset)                    \
    (*(type near *)(offset))
#define QMAJIK_DECLARE_NATIVE_MAP_REFLECTION_TEMPLATE(name)
#define QMAJIK_RETURN_IF_NULL_POOL_RECORD(record)
#define QMAJIK_MODULE_RELATIVE_STRING(symbol, base, offset)             \
    ((char near *)&(base) + (offset))
#define QMAJIK_PRESENT_COMPLETED_FRAME()
#define QMAJIK_ITEM_NAME_BUFFER_ADDRESS(data_array, factory_address, factory_offset, pool_offset) \
    ((char far *)((char near *)(factory_address) + (factory_offset)))
#define QMAJIK_ITEM_NAME_TEXT_ADDRESS(data_array, factory_address, factory_offset, pool_offset) \
    ((char near *)(factory_address) + (factory_offset))
#define QMAJIK_ITEM_FACTORY_ADDRESS(definition_data, name_bytes, factory_offset, name_pool_offset) \
    ((unsigned char near *)&item_factory_data_base + (factory_offset))

#define QMAJIK_CALCULATE_TARGET_DISTANCE(distance, actor)               \
    (distance) = abs((actor)->row - (actor)->quarry->row);              \
    if ((distance) < abs((actor)->column - (actor)->quarry->column))    \
        (distance) = abs((actor)->column - (actor)->quarry->column)

#define QMAJIK_ATTACH_CONCEALMENT(item, record)                         \
    insert_node_after((item)->effects, (record))

#define QMAJIK_DECLARE_NATIVE_PICTURE_RECORDS
#define QMAJIK_PICTURE_RECORDS(tile_name)                               \
    ((qmajik_packed_bitmap near (*)[GRAPHICS_PACKED_PICTURE_PLANES])    \
         ((tile_name) + 5))

#define QMAJIK_DECLARE_NATIVE_ACTOR_DESCRIPTION_BUFFER
#define QMAJIK_ACTOR_DESCRIPTION_BUFFER(item_data)                      \
    ((char far *)(&(item_data) +                                       \
                  QMAJIK_ACTOR_DESCRIPTION_BUFFER_OFFSET))

#define QMAJIK_GLYPH_ENABLED(glyph, plane)                              \
    (glyph_enabled_slots[(glyph)][(plane)].scalar)
#define QMAJIK_GLYPH_WIDTH(glyph, plane)                                \
    (glyph_width_slots[(glyph)][(plane)].scalar)
#define QMAJIK_GLYPH_HEIGHT(glyph, plane)                               \
    (glyph_height_slots[(glyph)][(plane)].scalar)
#define QMAJIK_GLYPH_BITS(glyph, plane)                                 \
    (glyph_bits_slots[(glyph)][(plane)].bits)
#define QMAJIK_GLYPH_PLANE_COLOR(plane) (glyph_plane_colors[(plane)])

#endif

#endif
