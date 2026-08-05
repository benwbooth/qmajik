#include "qapi.h"
#include "gstate.h"
#include "effects.h"
/* Definition-scaled record splitting recovered from MAJIK.EXE. */

extern unsigned char master_variant_table_end;
#define split_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - \
                                      QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))

/* Burst a source record into several bounded areas at the square: the
   main burst (kind 0x803e for source 0x804f, 0x803d for 0x8051, else
   0x803f) covers amount/divisor squares, then half-sized 0x802a and
   0x801f bursts follow, plus a kind-specific extra (0x8020 for 0x804f,
   0x8014 for 0x8051).  The scratch record is freed and the view around
   the hero refreshed. */
int split_source_records(qmajik_pool_record far *source,
                         int row, int column)
{
    qmajik_pool_record far *record;
    register int count;
    register unsigned int source_kind;

    play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
    source_kind = source->kind;
    count = source->magnitude /
            split_definitions[
                source_kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                .amount_divisor;

    if (source_kind == QMAJIK_AREA_BURST_KIND(
                           QMAJIK_AREA_BURST_SOURCE_A_INDEX))
        record = make_record(
            QMAJIK_AREA_BURST_KIND(QMAJIK_AREA_BURST_PRIMARY_A_INDEX),
            0, source->magnitude, 0, 0);
    else if (source_kind == QMAJIK_AREA_BURST_KIND(
                                QMAJIK_AREA_BURST_SOURCE_B_INDEX))
        record = make_record(
            QMAJIK_AREA_BURST_KIND(QMAJIK_AREA_BURST_PRIMARY_B_INDEX),
            0, source->magnitude, 0, 0);
    else
        record = make_record(
            QMAJIK_AREA_BURST_KIND(QMAJIK_AREA_BURST_PRIMARY_C_INDEX),
            0, source->magnitude, 0, 0);

    apply_bounded_area(record, count, row, column);
    record->magnitude =
        source->magnitude / QMAJIK_AREA_BURST_HALF_DIVISOR +
        QMAJIK_AREA_BURST_BASE_MAGNITUDE;
    record->kind = QMAJIK_AREA_BURST_KIND(
        QMAJIK_AREA_BURST_SECONDARY_A_INDEX);
    apply_bounded_area(
        record, count / QMAJIK_AREA_BURST_HALF_DIVISOR +
                    QMAJIK_AREA_BURST_BASE_MAGNITUDE,
        row, column);
    record->kind = QMAJIK_AREA_BURST_KIND(
        QMAJIK_AREA_BURST_SECONDARY_B_INDEX);
    apply_bounded_area(
        record, count / QMAJIK_AREA_BURST_HALF_DIVISOR +
                    QMAJIK_AREA_BURST_BASE_MAGNITUDE,
        row, column);

    if (source_kind == QMAJIK_AREA_BURST_KIND(
                           QMAJIK_AREA_BURST_SOURCE_A_INDEX)) {
        record->kind = QMAJIK_AREA_BURST_KIND(
            QMAJIK_AREA_BURST_EXTRA_A_INDEX);
        apply_bounded_area(
            record, count / QMAJIK_AREA_BURST_SMALL_DIVISOR +
                        QMAJIK_AREA_BURST_BASE_MAGNITUDE,
            row, column);
    } else if (source_kind == QMAJIK_AREA_BURST_KIND(
                                QMAJIK_AREA_BURST_SOURCE_B_INDEX)) {
        record->kind = QMAJIK_AREA_BURST_KIND(
            QMAJIK_AREA_BURST_EXTRA_B_INDEX);
        apply_bounded_area(
            record, count / QMAJIK_AREA_BURST_HALF_DIVISOR +
                        QMAJIK_AREA_BURST_BASE_MAGNITUDE,
            row, column);
    }

    free_record_chain(record);
    refresh_actor_view_edges(shared_game_state.hero);
    return 1;
}


#undef split_definitions
