/* Actor flinch/displacement action recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[8];
    void far *items;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern void start_actor_reaction(int reaction);
extern void display_message(char far *message);
extern char far *far_string_copy(char far *destination, char far *source);
extern char far *far_string_append(char far *destination, char far *source);
extern char far *actor_name(struct actor_record far *actor);
extern void far *find_record_by_key_8(void far *records, int key);
extern void apply_flinch_displacement(struct actor_record far *actor,
                                     void far *source);

char flinch_message_buffer[157];
char flinch_message_prefix[] = "the ";
char flinch_message_self[] = "you flinch away";
char flinch_message_suffix[] = " flinches away";
char flinch_message_blocked[] = "you cannot flinch away";

int process_flinch(struct actor_record far *actor, void far *source)
{
    if (shared_actor_state.current_actor == actor) {
        start_actor_reaction(11);
        display_message(flinch_message_self);
    } else {
        far_string_copy(flinch_message_buffer, flinch_message_prefix);
        far_string_append(flinch_message_buffer, actor_name(actor));
        far_string_append(flinch_message_buffer, flinch_message_suffix);
        display_message(flinch_message_buffer);
    }

    if (find_record_by_key_8(actor->items, 0x5d) != 0) {
        if (shared_actor_state.current_actor == actor)
            display_message(flinch_message_blocked);
    } else {
        apply_flinch_displacement(actor, source);
    }
    return 0;
}
