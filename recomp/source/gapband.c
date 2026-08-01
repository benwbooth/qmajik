/* Unnamed five-band value selector recovered from MAJIK.EXE. */

struct unnamed_value_record {
    char unused_00[9];
    unsigned char value;
};

struct unnamed_value_owner {
    char unused_00[16];
    struct unnamed_value_owner far *related;
    struct unnamed_value_record far *value_record;
};

int choose_unnamed_value_band(struct unnamed_value_owner far *owner)
{
    register int band;
    register int step;

    if (owner->value_record->value <
            owner->related->value_record->value) {
        step = owner->related->value_record->value / 5;
        for (band = 0; band < 5; ++band) {
            if (owner->related->value_record->value - step * band >=
                    owner->value_record->value &&
                owner->related->value_record->value -
                        (band + 1) * step <=
                    owner->value_record->value)
                return band;
        }
    }
    return 0;
}
