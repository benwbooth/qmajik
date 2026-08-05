#include "qapi.h"
#include "gstate.h"
/* Acid-exposure tick with pack corrosion recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
#define weapon_message_buffer shared_message_buffer
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern char far * format_item_display_name();
#endif
#ifndef __clang__
extern int unlink_inventory_node();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern char far * describe_related_owner();
#endif
#ifndef __clang__
extern int count_effect_amount();
#endif
#ifndef __clang__
extern void far * destroy_actor();
#endif

static char focus_hit_message[] = "the acid burns you";
static char focus_glance_message[] = "you are surrounded by acid";
static char item_damage_prefix[] = "the";
static char item_damage_suffix[] = " in your pack corrodes!";
static char broken_item_reason[] = "crumbled";
#ifndef remote_hit_prefix
static char remote_hit_prefix[] = "the ";
#endif
static char remote_hit_suffix[] = " is burned by acid";

/* One tick in acid: half the effect's magnitude, less the victim's
   acid-resistance total (tripled for anything that is not the
   hero, capped at 90%), comes off the hit points.  A splashed hero may
   also have pack items corrode -- each loses a point of quality, crumbling
   away at zero -- while a monster the hero can see is named "burned by
   acid".  Answers 1 when the bearer was already gone, the effect freed,
   or the victim dies of it. */
int resolve_weapon_impact(qmajik_actor far *actor,
                          qmajik_pool_record far *effect)
{
    qmajik_item far *item;
    register int damage;
    register int resistance;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    if (effect->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(4) - 1 == 0)
        return 0;

    damage = effect->magnitude;
    if (shared_game_state.hero == actor) {
        play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
        if (random_below(10) < 6)
            write_message_line(focus_hit_message);
        else
            write_message_line(focus_glance_message);

        if (random_below(100) < effect->magnitude) {
            item = actor->inventory;
            while (item != 0) {
                if (random_below(100) < 34) {
                    item->quality = item->quality - 1;
                    strcpy(weapon_message_buffer,
                                     item_damage_prefix);
                    strcat(weapon_message_buffer,
                                       format_item_display_name(item));
                    strcat(weapon_message_buffer,
                                       item_damage_suffix);
                    write_message_line(weapon_message_buffer);
                    if (item->quality <= 0) {
                        unlink_inventory_node(actor, item,
                                                  broken_item_reason);
                        break;
                    }
                }
                item = item->next;
            }
        }
    }
    else if (random_below(10) < 6) {
        if (find_visible_actor(shared_game_state.hero->row,
                               shared_game_state.hero->column,
                               actor->row, actor->column) != 0) {
            strcpy(weapon_message_buffer, remote_hit_prefix);
            strcat(weapon_message_buffer,
                               describe_related_owner(actor));
            strcat(weapon_message_buffer,
                               remote_hit_suffix);
            write_message_line(weapon_message_buffer);
        }
    }

    resistance = count_effect_amount(
        actor, QMAJIK_EFFECT_ACID_RESISTANCE);
    if (shared_game_state.hero != actor)
        resistance *= 3;
    resistance = resistance > 90 ? 90 : resistance;
    damage -= damage * resistance / 100;
    damage = damage < 0 ? 0 : damage / 2;
    actor->stats->hit_points -= damage;
    if (actor->stats->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }
    return 0;
}
