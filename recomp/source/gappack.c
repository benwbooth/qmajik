/* Unnamed filtered pack-selection menu recovered from MAJIK.EXE. */

struct unnamed_pack_entry {
    char unused_00[29];
    unsigned int filter_flags;
    char unused_1f[2];
};

struct unnamed_pack_definition {
    char unused_00[5];
    struct unnamed_pack_entry far *entries;
    char unused_09[2];
};

struct unnamed_pack_object {
    struct unnamed_pack_object far *next;
    char unused_04[11];
    unsigned char entry_index;
    unsigned int flags;
    unsigned char definition_index;
    unsigned char group_index;
};

struct unnamed_pack_owner {
    char unused_00[24];
    struct unnamed_pack_object far *pack;
};

extern struct unnamed_pack_definition far * far pack_definition_groups[];
extern int far clear_screen_entries(void);
extern int far add_text_list_entry(void far *object, char far *suffix);
extern void far * far select_menu_list_record(char far *prompt, int silent);

void far *select_unnamed_pack_object(struct unnamed_pack_owner far *owner,
                                     register int filter)
{
    struct unnamed_pack_entry far *entry;
    struct unnamed_pack_definition far *definition;
    struct unnamed_pack_object far *object;

    clear_screen_entries();
    if (owner->pack != 0) {
        object = owner->pack;
        while (object != 0) {
            definition = &pack_definition_groups[object->group_index]
                             [object->definition_index];
            entry = &definition->entries[object->entry_index];
            if (filter != 0) {
                if ((entry->filter_flags & filter) != 0)
                    goto include_object;
            }
            if (filter != 0)
                goto skip_object;
include_object:
            if ((object->flags & 0x10) == 0)
                add_text_list_entry(object, 0);
skip_object:
            while (object != 0 && (object->flags & 1) != 0)
                object = object->next;
            if (object != 0)
                object = object->next;
        }
    }
    return select_menu_list_record("In pack", 1);
}
