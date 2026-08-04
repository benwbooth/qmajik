#include "gstate.h"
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

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
extern unsigned char type_data_tail;
#define effect_handlers \
    ((effect_handler far *)(&type_data_tail + 1584U))
#endif
typedef int (far *kind_handler)(void far *context,
                                struct kind_node far *node);
#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define kind_descriptors ((struct kind_descriptor near *)QMAJIK_TYPE_BYTES)
#define kind_handlers ((kind_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
struct kind_descriptor kind_descriptors[1];
kind_handler kind_handlers[1];
#endif
#endif
#define dispatch_shared \
    (*(struct dispatch_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int play_sound_effect(int mode);
extern void far *find_record_by_key_8();
extern int random_below(int limit);

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
int dispatch_kind_descriptor(void far *unused,
                             struct kind_node far *node)
{
    kind_handlers[kind_descriptors[node->kind & 0x7fff].selector](
        dispatch_shared.context, node);
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
int dispatch_linked_effects(int first, int second,
                            struct effect_owner far *owner, int value)
{
    struct effect_record far *effect;
    register int result;

    result = value;
    play_sound_effect(4);
    effect = owner->effects;
    while (effect != 0) {
        effect = find_record_by_key_8(effect, 0x408);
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
#endif
