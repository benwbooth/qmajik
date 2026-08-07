/* Shared records used by the actor-system descriptor and filter helpers.
   Both historical fragments consume these same layouts; keeping one tag
   owner prevents the old duplicate definitions from drifting apart. */
struct sequence_record {
    char before_armour_dice[4];
    int armour_count;
    int armour_faces;
    int armour_base;
    char before_rank[8];
    unsigned char rank;
    unsigned char grade;
    unsigned char appearance;
    int far *enchantments;
};

struct grouped_sequence_record {
    char before_armour_dice[4];
    int armour_count;
    int armour_faces;
    int armour_base;
    char before_rank[8];
    unsigned char rank;
    unsigned char grade;
    unsigned char appearance;
    void far *enchantments;
    int far *properties;
};

struct sequence_kind {
    int kind;
    int into_handler;
    int into_tag;
    int rank;
    int chain;
};

struct filter_result {
    qmajik_effect_record far *node;
    int mark;
};
