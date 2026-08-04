/* Uppercase-I invoke action recovered from MAJIK.EXE. */

struct invoke_stats;

/* Effect record on the creature itself (recomp/NAMING.md): a kind word
   with the master-variant bit (0x8000) marks an intrinsic ability. */
struct invoke_ability {
    struct invoke_ability far *next;
    struct invoke_ability far *previous;
    unsigned int kind;              /* +0x08 */
    int handler;                    /* +0x0a index into the handler table */
    unsigned int flags;             /* +0x0c bit 0x1: skipped in scans */
    unsigned int tag;               /* +0x0e */
    unsigned int strength;          /* +0x10 */
    unsigned int magnitude;         /* +0x12 */
    void far *contents;             /* +0x14 list hanging beneath the record */
};

/* Creature record (catalog 3). */
struct invoke_actor {
    struct invoke_actor far *next;
    struct invoke_actor far *previous;
    struct invoke_ability far *effects; /* +0x08 the creature's effect chain */
    void far *owner;                    /* +0x0c the creature it is tamed to */
    void far *quarry;                   /* +0x10 */
    struct invoke_stats far *stats;     /* +0x14 */
    void far *pack;                     /* +0x18 carried-inventory chain */
    void far *slots;                    /* +0x1c equipment-slot pointers */
    void far *spare_pointer;            /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24 action cost accumulator */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30 bit 0x4: the shopkeeper is watching */
};

typedef int (far *invoke_handler)(struct invoke_actor far *actor,
                                  struct invoke_ability far *ability);

#ifndef QMAJIK_INVOKE_TRANSLATION_UNIT
extern struct invoke_actor far *current_actor;
#endif
extern char far *action_blocked_message;
extern int menu_list_count;
extern unsigned char far nd005;
#define action_blocked_message (*(char far * far *)(&nd005 + 20))
#define menu_list_count (*(int far *)(&nd005 + 3780))
#ifndef QMAJIK_INVOKE_TRANSLATION_UNIT
extern invoke_handler invoke_handlers[];
#endif
extern int write_message_line(char far *message);
extern unsigned int read_key_code(void);
#ifdef QMAJIK_INVOKE_TRANSLATION_UNIT
#define invoke_innate_action(actor)                                     \
    invoke_innate_action((struct innate_actor far *)(actor))
#else
extern int invoke_innate_action(struct invoke_actor far *actor);
#endif
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern struct invoke_ability far *select_ability_from_menu(char far *prompt,
                                                       int silent);
extern int play_sound_effect(int mode);
#ifndef QMAJIK_INVOKE_TRANSLATION_UNIT
extern int pace_after_effects(struct invoke_actor far *actor);
#endif

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define invoke_confused ((char near *)&nd007 + 1027)
#define invoke_prompt ((char near *)&nd007 + 1120)
#define invoke_ability_suffix ((char near *)&nd007 + 1158)
#define invoke_nothing_available ((char near *)&nd007 + 1176)
#define invoke_select_prompt ((char near *)&nd007 + 1069)
#define invoke_nothing_selected ((char near *)&nd007 + 1195)
#define invoke_missing_handler ((char near *)&nd007 + 1211)
#else
static char invoke_confused[] = "too confused to invoke!";
static char invoke_prompt[] = "Invoke (i)tem or (a)bility or <ESC>? ";
static char invoke_ability_suffix[] = "intrinsic ability";
static char invoke_nothing_available[] = "nothing to invoke!";
static char invoke_select_prompt[] = "Invoke what? ";
static char invoke_nothing_selected[] = "nothing invoked";
static char invoke_missing_handler[] = "inv9";
#endif

/* The I command: invoke an (i)tem or an intrinsic (a)bility. A watched
   hero is scolded (modes bit 0x4); ESC backs out; 'i' defers to
   invoke_innate_action. 'a' lists the creature's own effect records
   whose kind carries the master-variant bit (0x8000) and runs the
   chosen ability's handler (0 prints the inv9 diagnostic). Costs half
   the actor's minimum action value plus one. */
int action_i_upper(struct invoke_actor far *actor)
{
    struct invoke_ability far *ability;
    register int key;
    register int result;

    if (actor == current_actor && (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
        return 0;
    }
    key = 0;
    while (key != 'i' && key != 'a' && key != 27) {
        write_message_line(invoke_prompt);
        key = read_key_code();
    }
    if (key == 27)
        return 0;
    if (key == 'i') {
        result = invoke_innate_action(actor);
        return result;
    }

    clear_screen_entries();
    ability = actor->effects;
    while (ability != 0) {
        result = ability->kind;
        if ((result & 0x8000) != 0)
            add_text_list_entry(ability, invoke_ability_suffix);
        /* Step past records marked skipped-in-scan (flag 0x1). */
        while ((ability->flags & 1) != 0)
            ability = ability->next;
        if (ability != 0)
            ability = ability->next;
    }
    if (menu_list_count == 0) {
        write_message_line(invoke_nothing_available);
        return 0;
    }
    ability = select_ability_from_menu(invoke_select_prompt, 0);
    if (ability == 0) {
        write_message_line(invoke_nothing_selected);
        return 0;
    }
    play_sound_effect(8);
    if (ability->handler != 0)
        invoke_handlers[ability->handler](actor, ability);
    else
        write_message_line(invoke_missing_handler);
    actor->stored_moves += pace_after_effects(actor) / 2 + 1;
    return 1;
}

#undef menu_list_count
#undef action_blocked_message
