/* The win condition: thirteen gems chained on the touchstone, recovered
 * from MAJIK.EXE. */

/*
 * An eleven-byte item kind entry from the class tables at 0x44C67
 * (see recomp/NAMING.md): glyph, name pointer, variant-table pointer,
 * rank flags. This unit never reads the fields; the struct exists so
 * pointer arithmetic steps in kind-entry strides.
 */
struct item_kind_entry {
    unsigned char glyph;
    char far *name;
    char far *variants;
    unsigned int rank_flags;
};

/*
 * Partial view of an item record (see recomp/NAMING.md): chain link,
 * then the descriptor coordinates the check compares — variant at
 * +0x0f, flags at +0x10, kind at +0x12, class at +0x13. Bit 1 of the
 * flags word links the pile onward to the next chained item.
 */
struct chained_item {
    struct chained_item far *next;
    struct chained_item far *previous;
    unsigned int level;
    unsigned char quality;
    unsigned char appearance;
    unsigned char grade;
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int flags;
    unsigned char kind;
    unsigned char item_class;
};

struct item_kind_entry far *variant_groups[1];
struct item_kind_entry first_chain_variant;
struct item_kind_entry following_chain_variant;

extern void display_message(char far *message);

char chain_complete_message_one[] = "you have collected all the gems!";
char chain_complete_message_two[] = "you are a winner!!!";
char chain_complete_message_three[] = "please retire this character";

/*
 * Judge whether the worn item wins the game: the item itself must be
 * the first special kind (its kind entry is first_chain_variant) at
 * variant seven, and exactly thirteen items of the second special kind
 * (following_chain_variant, again variant seven) must hang off its
 * flags-linked chain. On success the three victory messages print;
 * the caller's actor far pointer arrives as two unused words.
 */
int inspect_thirteen_link_chain(int unused_actor_offset,
                                int unused_actor_segment,
                                struct chained_item far *item)
{
    struct chained_item far *cursor;
    register int gems;

    gems = 0;
    if (variant_groups[item->item_class] + item->kind !=
            &first_chain_variant ||
        item->variant != 7)
        goto invalid_chain;

    if ((item->flags & 1) != 0)
        cursor = item->next;
    else
        goto clear_cursor;
    goto test_cursor;

scan_cursor:
    if (variant_groups[cursor->item_class] + cursor->kind !=
            &following_chain_variant ||
        cursor->variant != 7)
        goto invalid_chain;

    gems++;
    if (gems != 13)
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
