#ifndef QMAJIK_TYPEVIEW_H
#define QMAJIK_TYPEVIEW_H

#include "typedata.h"

/* Near-data view of the original shared 0x4ca5 definition segment
   (flat 0x4CA50): the master variant table (33-byte entries) with the
   handler table at +0x16d1 (0x4E121), recovered from MAJIK.EXE. */
enum qmajik_type_data_offset {
    QMAJIK_TYPE_OPPOSITE_DIRECTION_TABLE_OFFSET = 6605,
    QMAJIK_TYPE_SHARED_ROW_OFFSET = 6625,
    QMAJIK_TYPE_SHARED_COLUMN_OFFSET = 6627,
    QMAJIK_TYPE_ACTION_ABORTED_MESSAGE_ADDRESS = 9713
};

enum qmajik_reaction_data_layout {
    QMAJIK_TYPE_CATALOG_PREFIX_BYTES = 6553,
    QMAJIK_TYPE_REACTION_COUNT = 13,
    QMAJIK_TYPE_TEXT_PREFIX_BYTES = 2867
};

/* Typed view of the reaction portion of the recovered type-data segment.
   The leading byte arrays cover catalog data whose field-level meaning is
   still incomplete; the pointer table and text that follow are known. */
typedef struct qmajik_type_data_layout {
    unsigned char catalog_data[QMAJIK_TYPE_CATALOG_PREFIX_BYTES];
    char far *reaction_messages[QMAJIK_TYPE_REACTION_COUNT];
    unsigned char catalog_text_prefix[
        QMAJIK_TYPE_TEXT_PREFIX_BYTES];
    char reaction_scream[sizeof(" screams in pain")];
    char reaction_twitch[sizeof(" jerks and twitches")];
    char reaction_spin[sizeof(" spins and shrieks")];
    char reaction_jump[sizeof(" jumps in anger")];
    char reaction_hiss[sizeof(" hisses")];
    char reaction_growl[sizeof(" growls")];
    char reaction_run[sizeof(" considers running away")];
    char reaction_sway[sizeof(" sways back and forth")];
    char reaction_aggressive[sizeof(" looks aggressive")];
    char reaction_flinch[sizeof(" flinches")];
    char reaction_tantrum[sizeof(" throws a tantrum")];
    char reaction_moan[sizeof(" moans in agony")];
    char reaction_charge[sizeof(" charges")];
    char disguised_actor_subject[sizeof("The Human")];
    char distant_actor_subject[sizeof("It")];
    char visible_actor_subject_prefix[sizeof("The ")];
} qmajik_type_data_layout;

#define QMAJIK_TYPE_BYTES ((unsigned char near *)master_variant_table)
#define qmajik_type_data \
    (*(qmajik_type_data_layout near *)master_variant_table)

#endif
