#include "gstate.h"
struct effect_node {
    struct effect_node far *next;
    char unused[8];
    int kind;
};

#define effect_head \
    (*(struct effect_node far **)(QMAJIK_GAME_DATA_BASE + 305U))
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))
extern void create_event_record(int first, int second, int third,
                                int fourth, int fifth, int sixth,
                                int seventh, int eighth, int kind, int last);

int create_level_effects(void)
{
    struct effect_node far *node;

    node = effect_head;
    while (node != 0) {
        if (node->kind == 0x9b)
            return 0;
        node = node->next;
    }
    create_event_record(700 - current_level * 3, 0, 0, 0, 0, 0, 0,
                        700 - current_level * 3, 0x9b, 0);
    if (current_level > 50)
        create_event_record(320 - current_level * 3, 0, 0, 0, 0, 0, 0,
                            320 - current_level * 3, 0xad, 0);
    return 0;
}
