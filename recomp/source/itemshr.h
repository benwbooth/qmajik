#ifndef QMAJIK_ITEM_SYSTEM_SHARED_DATA_H
#define QMAJIK_ITEM_SYSTEM_SHARED_DATA_H

#include "msgbuf.h"


extern char strike_message_prefix[];
typedef struct qmajik_player_hit_text_parts {
    char verb[5];
    char target[6];
} qmajik_player_hit_text_parts;

typedef struct qmajik_player_hit_punctuation_parts {
    char sentence[9];
    char exclamation[2];
} qmajik_player_hit_punctuation_parts;

typedef union qmajik_player_hit_text {
    char full[11];
    qmajik_player_hit_text_parts parts;
    qmajik_player_hit_punctuation_parts punctuation;
} qmajik_player_hit_text;

typedef struct qmajik_observer_hit_target_parts {
    char verb[5];
    char target[6];
} qmajik_observer_hit_target_parts;

typedef struct qmajik_observer_hit_subject_parts {
    char prefix[6];
    char subject_article[5];
} qmajik_observer_hit_subject_parts;

typedef struct qmajik_observer_hit_spacing_parts {
    char prefix[9];
    char spacing[2];
} qmajik_observer_hit_spacing_parts;

typedef union qmajik_observer_hit_text {
    char full[11];
    qmajik_observer_hit_target_parts target;
    qmajik_observer_hit_subject_parts subject;
    qmajik_observer_hit_spacing_parts separator;
} qmajik_observer_hit_text;

typedef struct qmajik_inventory_status_parts {
    char prefix[22];
    char third_person_suffix[2];
} qmajik_inventory_status_parts;

typedef union qmajik_inventory_status_text {
    char full[24];
    qmajik_inventory_status_parts parts;
} qmajik_inventory_status_text;

typedef struct qmajik_move_prompt_parts {
    char verb[5];
    char location[7];
} qmajik_move_prompt_parts;

typedef union qmajik_move_prompt_text {
    char full[12];
    qmajik_move_prompt_parts parts;
} qmajik_move_prompt_text;

extern qmajik_player_hit_text strike_player_text;
extern qmajik_observer_hit_text strike_observer_text;
extern qmajik_inventory_status_text inventory_status_text;
extern qmajik_move_prompt_text message_move_prompt;
extern char apply_observer_suffix[];
extern char boost_prefix[];
extern char no_longer_message[];

extern char craft_no_source_message[];
extern char craft_null_message[];
extern char craft_no_owner_message[];
extern char craft_item_prompt[];

#endif
