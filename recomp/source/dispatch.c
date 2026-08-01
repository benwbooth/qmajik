/* Linked effect-handler dispatch recovered from MAJIK.EXE. */

struct effect_record {
    struct effect_record far *next;
    char unused_04[6];
    int handler;
};

struct effect_owner {
    char unused_00[0x14];
    struct effect_record far *effects;
};

struct kind_node {
    char unused_00[8];
    unsigned int kind;
};

struct kind_descriptor {
    char unused_00[0x0d];
    int selector;
    char unused_0f[0x12];
};

struct dispatch_shared_state {
    char unused_000[0x135];
    void far *context;
};

typedef int (far *effect_handler)(int first, int second,
                                  struct effect_record far *effect,
                                  int value);

extern effect_handler effect_handlers[];
typedef int (far *kind_handler)(void far *context,
                                struct kind_node far *node);
struct kind_descriptor kind_descriptors[1];
kind_handler kind_handlers[1];
extern struct dispatch_shared_state dispatch_shared;
extern void select_runtime_mode(int mode);
extern struct effect_record far *find_record(
    struct effect_record far *record, int kind);
extern int random_below(int limit);

int dispatch_kind_descriptor(void far *unused,
                             struct kind_node far *node)
{
    kind_handlers[kind_descriptors[node->kind & 0x7fff].selector](
        dispatch_shared.context, node);
    return 1;
}

int dispatch_linked_effects(int first, int second,
                            struct effect_owner far *owner, int value)
{
    struct effect_record far *effect;
    register int result;

    result = value;
    select_runtime_mode(4);
    effect = owner->effects;
    while (effect != 0) {
        effect = find_record(effect, 0x408);
        if (effect == 0)
            break;
        if (effect->handler != 0)
            result = effect_handlers[effect->handler](
                first, second, effect, result);
        if (effect != 0)
            effect = effect->next;
    }
    return 3 - random_below(2) + result;
}
