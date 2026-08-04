/* Thirteen-link typed record-chain check recovered from MAJIK.EXE. */

struct item_variant {
    char bytes[11];
};

struct chained_record {
    struct chained_record far *next;
    char unused_04[11];
    unsigned char category;
    unsigned int flags;
    unsigned char variant;
    unsigned char group;
};

struct item_variant far *variant_groups[1];
struct item_variant first_chain_variant;
struct item_variant following_chain_variant;

extern void display_message(char far *message);

char chain_complete_message_one[] = "you have collected all the gems!";
char chain_complete_message_two[] = "you are a winner!!!";
char chain_complete_message_three[] = "please retire this character";

int inspect_thirteen_link_chain(int unused_1, int unused_2,
                                struct chained_record far *record)
{
    struct chained_record far *cursor;
    register int count;

    count = 0;
    if (variant_groups[record->group] + record->variant !=
            &first_chain_variant ||
        record->category != 7)
        goto invalid_chain;

    if ((record->flags & 1) != 0)
        cursor = record->next;
    else
        goto clear_cursor;
    goto test_cursor;

scan_cursor:
    if (variant_groups[cursor->group] + cursor->variant !=
            &following_chain_variant ||
        cursor->category != 7)
        goto invalid_chain;

    count++;
    if (count != 13)
        goto advance_cursor;
    display_message(chain_complete_message_one);
    display_message(chain_complete_message_two);
    display_message(chain_complete_message_three);

invalid_chain:
    return 0;

advance_cursor:
    if ((cursor->flags & 1) == 0)
        goto clear_cursor;
    cursor = cursor->next;
    goto test_cursor;

clear_cursor:
    cursor = 0;

test_cursor:
    if (cursor != 0)
        goto scan_cursor;
    goto invalid_chain;
}
