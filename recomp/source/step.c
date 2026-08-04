#include "gstate.h"
/* One-cell object movement, collision, and terrain handling. */

struct step_item;

/* The first two of the sixteen equipment slots; the captions at
   nd005+0x12da name them right hand and left hand. */
struct step_held {
    struct step_item far *right_hand;
    struct step_item far *left_hand;
};

/* Head of the 28-byte stats block: the carry and digging rolls total
   effect 0x406 over the first base stat (not pinned to a named
   attribute). */
struct step_stats {
    unsigned char stat_copy[6];
    unsigned char base_stat_first;
};

/* Creature record (recomp/NAMING.md). */
struct step_object {
    struct step_object far *next;
    struct step_object far *previous;
    void far *effects;          /* +0x08: the creature's own effect chain */
    void far *active_state;     /* +0x0c: header flags/tag words; non-zero for a
                                   creature steered like the player */
    void far *quarry;           /* +0x10 */
    struct step_stats far *stats;       /* +0x14 */
    void far *pack;             /* +0x18: carried-inventory chain */
    struct step_held far *slots;        /* +0x1c: equipment-slot pointers */
    unsigned char spare_bytes[4];       /* +0x20: cleared on reuse; no recovered reader */
    int action_count;           /* +0x24: turn credit spent by acting */
    unsigned char variant;      /* +0x26 */
    unsigned char kind_index;   /* +0x27 */
    unsigned char level;        /* +0x28 */
    unsigned char armour;       /* +0x29 */
    unsigned char shield;       /* +0x2a */
    unsigned char row;
    unsigned char column;
    unsigned char state_flags;  /* +0x2d: bit 0x4 is the third exclusive state bit;
                                   waking clears it ("the spellcast was interrupted") */
    unsigned char glyph;        /* +0x2e */
    unsigned char temperament;  /* +0x2f */
    unsigned char modes;        /* +0x30: 0x10 hands the move to the shared walker,
                                   0x20 clings to walls, 0x40 scans the floor first */
};

/* Item record (recomp/NAMING.md item family). */
struct step_item {
    struct step_item far *next;
    struct step_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
};

/* Eleven-byte kind entry from a class table (catalog 7), compared here
   by address only. */
struct step_kind_entry {
    unsigned char undecoded[5];
    void far *descriptors;      /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
};

/* Floor (owner) record: only the contents chain at +0x14 is read. */
struct step_feature {
    struct step_feature far *next;
    struct step_feature far *previous;
    unsigned int kind;          /* +0x08 */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    unsigned int magnitude;     /* +0x12 */
    void far *contents;         /* +0x14: the list hanging beneath the record */
};

/* One eight-byte grid entry (recomp/NAMING.md grid entry). */
struct step_cell {
    int floor_list;             /* +0x00: indexes the owner/floor list table at 0x4_0ACA */
    int creature;               /* +0x02: indexes the creature list table at 0x4_0ACE */
    unsigned int record_list;   /* +0x04: indexes the record list table at 0x4_0AD2 */
    int terrain;                /* +0x06: the position's kind word */
};

struct step_row {
    struct step_cell cells[50];
};

/* Documentation view of the game-state block at DGROUP+0 (catalog 11);
   the macros below reach the same words through the data anchors. */
struct step_runtime {
    unsigned char before_view_size[0x10];
    int column_steps[10];       /* +0x10 (0x4_0580): per-direction column steps */
    int row_steps[10];          /* +0x24 (0x4_0594): per-direction row steps */
    unsigned char before_map_flag[0x34];
    int map_showing;            /* +0x6c (0x4_05DC) */
    unsigned char before_run_image[0x92];
    void far *run_image;        /* +0x100 (0x4_0670) */
    void far *region_buffer;    /* +0x104 (0x4_0674) */
    struct step_row far *grid;  /* +0x108 (0x4_0678): the 100x50 grid */
    unsigned char before_wipe_image[4];
    void far *wipe_image;       /* +0x110 (0x4_0680) */
    int view_top;               /* +0x114 (0x4_0684) */
    int view_left;              /* +0x116 (0x4_0686) */
    unsigned char clock_and_lists[0x2b];        /* clock, dungeon level, shown corner,
                                                   event queue, message line */
    struct step_object far *hero;       /* +0x143 (0x4_06B3): the hero pointer */
};

extern unsigned char nd000a;
extern unsigned char actor_detach_error;
extern unsigned char nd003a;
/* Per-direction steps (0x4_0580/0x4_0594); direction 5 is "stay". */
#define step_column_delta ((int far *)(&nd000a - 20))
#define step_row_delta ((int far *)(&nd000a))
#define step_world \
    (*(struct step_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
/* The hero pointer at DGROUP+0x143 (0x4_06B3). */
#define step_hero \
    (*(struct step_object far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
/* The owner/floor list table (0x4_0ACA) and creature list table
   (0x4_0ACE), anchored on the public between them. */
#define step_floor_lists \
    (*(volatile unsigned long far * far *)&actor_detach_error)
#define step_creature_lists \
    (*(volatile unsigned long far * far *) \
         (&actor_detach_error + 4U))
#define step_kind_tables \
    ((struct step_kind_entry far * far *)(&nd003a + 16765U))
/* The digging tool's kind entry (nd003a+16226); its variant 3 digs. */
#define digging_tool_kind \
    (*(struct step_kind_entry far *)(&nd003a + 16226U))

extern int move_actor_direction();
extern int total_actor_inventory_value();
extern int total_actor_effect();
extern int write_message_line(char far *message);
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
extern int actor_minimum_value();
extern int scan_actor_cell_objects(struct step_object far *object);
extern int random_below(int maximum);
extern void select_record_mode(struct step_object far *object, int state);
extern int resolve_actor_attack(struct step_object far *attacker,
                                struct step_object far *defender);
extern int play_sound_effect();
extern void melee_apply_hit_damage(struct step_object far *attacker,
                            struct step_object far *defender);
extern int compute_actor_link_tier(struct step_object far *object);
extern int cell_accepts_object(int row, int column);
extern void far *find_record_by_key_8();
extern int detach_actor_from_cell();
extern int add_actor_to_cell();
extern int inspect_current_cell();
extern void trigger_cell_transition(long mode, int row, int column);
extern void show_fatal_message_one(struct step_object far *object, long mode);
extern int visit_action_nodes();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define collapse_focus_message ((char near *)&nd005 + 5158)
#define collapse_seen_message ((char near *)&nd005 + 5187)
#define push_wall_focus_message ((char near *)&nd005 + 5216)
#define push_wall_seen_message ((char near *)&nd005 + 5247)
#define dangling_message ((char near *)&nd005 + 5277)
#define interrupted_message ((char near *)&nd005 + 5327)
#define dig_attempt_message ((char near *)&nd005 + 5357)
#define dig_success_message ((char near *)&nd005 + 5392)
#define dig_tired_message ((char near *)&nd005 + 5417)
#else
char collapse_focus_message[] = "you collapse under the load!";
char collapse_seen_message[] = "it collapses under the load!";
char push_wall_focus_message[] = "you push yourself off the wall";
char push_wall_seen_message[] = "it pushes itself off the wall";
char dangling_message[1];
char interrupted_message[] = "the spellcast was interrupted";
char dig_attempt_message[] = "you start digging through the wall";
char dig_success_message[] = "you dig through the wall";
char dig_tired_message[] = "digging is a tiring task, don't you think?";
#endif

/* Try to move a creature one square. In order: overload collapse (load
   above ten times the effect-0x406 total plus fifty); wall-clingers
   (mode 0x20) need an adjacent wall to push off; an occupied square
   means an attack for the hero -- a sleeping occupant may wake (3 in
   10), losing state 0x4 as "the spellcast was interrupted"; a blocked
   square offers a door bump (tag 0x3ed on the floor record's contents)
   or a dig with the digging tool in hand (kind entry nd003a+16226,
   variant 3), rolled against the effect-0x406 total; an open square
   moves the creature. Terrain kinds 3 and 8 block; a kind-0x87 effect
   passes kind 3. Answers 1 when the turn was spent. */
int object_attempt_step(struct step_object far *object,
                        unsigned char direction)
{
    int old_column;
    int old_row;
    int scratch;
    int terrain;
    unsigned long occupant_address;
    unsigned long feature_address;
    struct step_item far *tool;
    register int row;
    register int column;

    if ((object->modes & 0x10) != 0)
        return move_actor_direction(object, direction);

    if (object == step_hero || object->active_state != 0) {
        if (total_actor_inventory_value(object) >
            total_actor_effect(
                object, 0x406, object->stats->base_stat_first) * 10 + 50) {
            if (object == step_hero) {
                write_message_line(collapse_focus_message);
            } else {
                if (find_visible_actor(
                        step_hero->row,
                        step_hero->column,
                        object->row, object->column) != 0)
                    write_message_line(collapse_seen_message);
            }
            goto charged_success;
        }
    }

    if ((object->modes & 0x20) != 0) {
        column = object->column + step_column_delta[direction];
        row = object->row + step_row_delta[direction];
        if ((occupant_address = step_creature_lists[
                step_world[row].cells[column].creature]) != 0 &&
            object == step_hero)
            goto attack;

        for (scratch = 1; scratch < 10; ++scratch) {
            if (scratch != 5) {
                terrain = step_world[
                    object->row + step_row_delta[scratch]]
                    .cells[object->column +
                           step_column_delta[scratch]].terrain;
                if (terrain == 3 || terrain == 8) {
                    if (object == step_hero) {
                        write_message_line(push_wall_focus_message);
                    } else if (find_visible_actor(
                                   step_hero->row,
                                   step_hero->column,
                                   object->row, object->column) != 0) {
                        write_message_line(push_wall_seen_message);
                    }
                    break;
                }
            }
        }

        if (scratch == 10) {
            if (object == step_hero) {
                write_message_line(dangling_message);
                goto charge_and_fail;
            }
            return 0;
        }
    }

    old_column = object->column;
    old_row = object->row;
    column = old_column + step_column_delta[direction];
    row = old_row + step_row_delta[direction];

    if ((object->modes & 0x40) != 0 &&
        scan_actor_cell_objects(object) == 0)
        return 1;

    if ((occupant_address = step_creature_lists[
            step_world[row].cells[column].creature]) != 0) {
        if (object == step_hero)
            goto collision_gate;
        if ((struct step_object far *)occupant_address == step_hero)
            goto collision_gate;
        if (object->active_state != 0 &&
            ((struct step_object far *)occupant_address)->active_state != 0)
            goto collision_gate;

        if (random_below(10) >= 7)
            return 0;
        row = ((struct step_object far *)occupant_address)->state_flags;
        select_record_mode(
            (struct step_object far *)occupant_address, 1);
        if (((struct step_object far *)occupant_address)->active_state == 0)
            return 0;
        if ((row & 4) == 0)
            return 0;
        if (find_visible_actor(
                step_hero->row, step_hero->column,
                ((struct step_object far *)occupant_address)->row,
                ((struct step_object far *)occupant_address)->column) == 0)
            return 0;
        write_message_line(interrupted_message);
        return 0;
    }

    goto move_or_special;

collision_gate:
    if (object != step_hero)
        return 0;

attack:
    if (resolve_actor_attack(
            object, (struct step_object far *)occupant_address) != 0) {
        play_sound_effect(1);
        melee_apply_hit_damage(object, (struct step_object far *)occupant_address);
    }
    scratch = compute_actor_link_tier(object);
    object->action_count += actor_minimum_value(object) / scratch + 1;
    return 1;

move_or_special:
    if (cell_accepts_object(row, column) != 0)
        goto move_object;
    if (step_world[row].cells[column].terrain == 3 &&
        find_record_by_key_8(object->effects, 0x87) != 0)
        goto move_object;
    if (object != step_hero)
        goto charged_failure;

    if (step_world[row].cells[column].terrain != 3 &&
        step_world[row].cells[column].terrain != 8)
        goto dispatch_door;

    tool = object->slots->left_hand;
    if (tool != 0 &&
        (step_kind_tables[tool->item_class] +
             tool->kind != &digging_tool_kind ||
         tool->variant != 3))
        tool = 0;
    if (tool == 0) {
        tool = object->slots->right_hand;
        if (tool != 0 &&
            (step_kind_tables[tool->item_class] +
                 tool->kind != &digging_tool_kind ||
             tool->variant != 3))
            tool = 0;
    }

    if (tool != 0) {
        play_sound_effect(4);
        write_message_line(dig_attempt_message);
        if (random_below(100) <=
            total_actor_effect(
                object, 0x406, object->stats->base_stat_first)) {
            write_message_line(dig_success_message);
            trigger_cell_transition(1L, row, column);
        } else {
            write_message_line(dig_tired_message);
        }
    } else {
        show_fatal_message_one(object, 1L);
    }
    goto charged_failure;

dispatch_door:
    if ((feature_address = step_floor_lists[
             step_world[row].cells[column].floor_list]) != 0)
        visit_action_nodes(
            ((struct step_feature far *)feature_address)->contents,
            0x3ed, object);

charged_failure:
    if (object != step_hero)
        return 0;

charge_and_fail:
    object->action_count += actor_minimum_value(object);
    return 0;

move_object:
    detach_actor_from_cell(object);
    add_actor_to_cell(row, column, object);
    if (object == step_hero) {
        play_sound_effect(0);
        if ((feature_address = step_floor_lists[
                 step_world[row].cells[column].floor_list]) != 0)
            inspect_current_cell(
                (struct step_feature far *)feature_address, 1L);
    }

charged_success:
    object->action_count += actor_minimum_value(object);
    return 1;
}

#undef digging_tool_kind
#undef step_kind_tables
#undef step_creature_lists
#undef step_floor_lists
#undef step_hero
#undef step_world
#undef step_row_delta
#undef step_column_delta
