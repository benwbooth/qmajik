//! Direct translation of `recomp/source/deitysys.c`.
//!
//! Deity selection, prayer, calendar transitions, and full-moon actor changes
//! remain in this one module, matching the recovered C translation unit. Calls
//! implemented by other C units are explicit in [`DeityGameServices`]; the SDL
//! concerns among them use the narrower platform traits.

use crate::catalog_symbols::{ActionId, EffectKindId, EffectTagId};
use crate::model::{
    action_definition_from_record_kind, Actor, ActorAdjective, ActorAttribute, ActorModes,
    ActorSpeciesKind, ActorStateFlags, Deity, EffectRecord, EventCallback, EventRecord, GameInt,
    GameState, Id, Item, Position,
};
use crate::platform::{KeyInput, MessageSink, RandomSource, SoundEffect, SoundSink};

const INITIAL_DEITY_FAVOR: GameInt = 50;
const MAXIMUM_DEITY_FAVOR: GameInt = 100;
const DEITY_MOOD_FAVOR_BAND: GameInt = 20;

const LEVEL_PERIODIC_BASE: GameInt = 700;
const LEVEL_DEEP_BASE: GameInt = 320;
const LEVEL_EVENT_DEPTH_MULTIPLIER: GameInt = 3;
const LEVEL_DEEP_EVENT_THRESHOLD: GameInt = 50;

const OMEN_ROLL_FACES: GameInt = 20;
const OMEN_ROLL_UNDER: GameInt = 11;
const DISOWN_FAVOR_BELOW: GameInt = 5;
const DISOWN_ROLL_UNDER: GameInt = 6;
const DISOWN_HIT_POINT_DIVISOR: GameInt = 8;
const REASSURANCE_FAVOR_OVER: GameInt = 50;
const CURE_FAVOR_OVER: GameInt = 60;
const BLESSING_FAVOR_OVER: GameInt = 70;
const REWARD_FAVOR_OVER: GameInt = 80;
const REWARD_STAT_GAIN: GameInt = 2;
const TREASURE_FAVOR_OVER: GameInt = 95;
const TREASURE_ROLL_FACES: GameInt = 50;
const TREASURE_ROLL_UNDER: GameInt = 26;
const TREASURE_LEVEL_DIVISOR: GameInt = 4;
const RIVAL_STRIKE_FAVOR_BELOW: GameInt = 20;
const RIVAL_STRIKE_ROLL_UNDER: GameInt = 15;
const MINION_FAVOR_BELOW: GameInt = 5;
const MINION_ROLL_UNDER: GameInt = 15;
const CREATURE_LEVEL_DIVISOR: GameInt = 3;
const CREATURE_LEVEL_BASE: GameInt = 1;
const REPOPULATION_LEVEL_OVER: GameInt = 2;
const REPOPULATION_TARGET: usize = 30;
const REPOPULATION_ROLL_FACES: GameInt = 50;
const REPOPULATION_ROLL_UNDER: GameInt = 26;
const FAVOR_AFTER_EVENT: GameInt = 50;
const PRAYER_DEFAULT_FAVOR_INCREMENT: GameInt = 1;
const PRAYER_EFFECT_VALUE: GameInt = 500;
const PRAYER_LOW_VALUE_THRESHOLD: GameInt = 40;
const PRAYER_LOW_VALUE_PENALTY: GameInt = 10;
const PRAYER_FAVOR_ROLL: GameInt = 20;
const PRAYER_FAVOR_ROLL_LIMIT: GameInt = 18;
const PRAYER_MOVE_COST: u16 = 3;
const PRIEST_FAVOR_LEVEL_DIVISOR: GameInt = 10;
const PRIEST_FAVOR_BASE: GameInt = 1;

const DEITY_PRAYER_ROLL: GameInt = 20;
const DEITY_PRAYER_SKIP_LIMIT: GameInt = 13;
const DEITY_ANNOUNCEMENT_ROLL: GameInt = 20;
const DEITY_ANNOUNCEMENT_LIMIT: GameInt = 8;

const CALENDAR_TICKS_PER_MINUTE: GameInt = 20;
const CALENDAR_HOUR_TICK_LIMIT: GameInt = 1_200;
const CALENDAR_NIGHT_HOUR: GameInt = 19;
const CALENDAR_MORNING_HOUR: GameInt = 7;
const CALENDAR_HOUR_LIMIT: GameInt = 24;
const CALENDAR_NEW_MOON_DAY: GameInt = 31;
const CALENDAR_FULL_MOON_DAY: GameInt = 15;
const CALENDAR_DAY_LIMIT: GameInt = 30;
const CALENDAR_MONTH_LIMIT: GameInt = 12;
const CALENDAR_DISPLAY_BASE: GameInt = 1;

/// Month identities that announce a seasonal transition.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(i16)]
enum SeasonStart {
    Winter = 0,
    Spring = 3,
    Summer = 6,
    Autumn = 9,
}

const TRANSFORMATION_MINIMUM_DUNGEON_LEVEL: GameInt = 10;
const TRANSFORMATION_ROLL_FACES: GameInt = 100;
const SILVER_VULNERABILITY_MAGNITUDE: GameInt = 1;
const TRANSFORMATION_GLYPH: u8 = b'a';
const TRANSFORMATION_PACE_DIVISOR: u8 = 3;

const DEITY_MOODS: [&str; 6] = [
    " angry",
    " irate",
    " concerned about your lack of piety",
    " noncommittal",
    " mostly pleased",
    " exalted",
];

/// State owned by the recovered `deitysys.c` data segment.
#[derive(Clone, Debug, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
pub struct DeityState {
    /// Current favour score for each deity in [`Deity`] discriminant order.
    pub favor: [GameInt; Deity::ALL.len()],
    /// Deity whose periodic world event currently owns the calendar tick.
    pub controlling: Deity,
}

impl Default for DeityState {
    fn default() -> Self {
        Self {
            favor: [INITIAL_DEITY_FAVOR; Deity::ALL.len()],
            controlling: Deity::Gaia,
        }
    }
}

impl DeityState {
    /// Read the player's current favour score for a deity.
    pub fn favor(&self, deity: Deity) -> GameInt {
        self.favor[deity.index()]
    }

    /// Set favor.
    pub fn set_favor(&mut self, deity: Deity, favor: GameInt) {
        self.favor[deity.index()] = favor;
    }

    fn add_favor_capped(&mut self, deity: Deity, increment: GameInt) {
        let favor = self.favor(deity).wrapping_add(increment);
        self.set_favor(deity, favor.min(MAXIMUM_DEITY_FAVOR));
    }
}

/// Cross-translation-unit calls made by `deitysys.c`.
///
/// Each method corresponds to real behavior translated in another source unit;
/// this boundary makes those dependencies testable without pretending they are
/// platform I/O or filling them with no-op implementations.
pub trait DeityGameServices: RandomSource + MessageSink + SoundSink + KeyInput {
    /// Refresh creature panel.
    fn refresh_creature_panel(&mut self, game: &GameState, actor: Id<Actor>);
    /// Dispatch one effect against the records occupying a map cell.
    fn execute_cell_effect(
        &mut self,
        game: &mut GameState,
        position: Position,
        effect: EffectRecord,
    );
    /// Scatter an actor's carried hoard onto its current cell.
    fn drop_hoard(
        &mut self,
        game: &mut GameState,
        level: GameInt,
        count: GameInt,
        position: Position,
    );
    /// Resolve strike damage.
    fn resolve_strike_damage(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: EffectRecord,
    );
    /// Create creature.
    fn create_creature(&mut self, game: &mut GameState, level: GameInt) -> Option<Id<Actor>>;
    /// Find open position.
    fn find_open_position(&mut self, game: &GameState, origin: Position) -> Position;
    /// Link an actor into the creature chain at its stored position.
    fn place_actor(&mut self, game: &mut GameState, actor: Id<Actor>, position: Position);
    /// Test whether the player can currently perceive an actor.
    fn actor_is_visible(&mut self, game: &GameState, actor: Id<Actor>) -> bool;
    /// Produce the observer-facing name of an actor.
    fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String;
    /// Choose sacrifice.
    fn choose_sacrifice(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<Id<Item>>;
    /// Detach an item from an actor's inventory or equipment chain.
    fn unlink_actor_item(&mut self, game: &mut GameState, actor: Id<Actor>, item: Id<Item>);
    /// Run item tag.
    fn run_item_tag(&mut self, game: &mut GameState, item: Option<Id<Item>>, tag: u16);
    /// Link an item into the floor-object chain at its stored position.
    fn place_item(&mut self, game: &mut GameState, item: Id<Item>, position: Position);
    /// Remove actor record.
    fn remove_actor_record(&mut self, game: &mut GameState, item: Id<Item>, announce: bool);
    /// Compute scheduler pace after active and equipment modifiers.
    fn pace_after_effects(&mut self, game: &GameState, actor: Id<Actor>) -> u16;
}

fn mood_for_favor(favor: GameInt) -> &'static str {
    DEITY_MOODS[(favor / DEITY_MOOD_FAVOR_BAND) as usize]
}

fn make_effect(kind: u16, magnitude: GameInt) -> EffectRecord {
    EffectRecord {
        kind,
        magnitude,
        ..EffectRecord::default()
    }
}

fn prepend_actor_effect(game: &mut GameState, actor: Id<Actor>, effect: EffectRecord) {
    let mut head = game.actors.get(actor).effects;
    game.effects.prepend(&mut head, effect);
    game.actors.get_mut(actor).effects = head;
}

fn detach_actor_effect(game: &mut GameState, actor: Id<Actor>, effect: Id<EffectRecord>) {
    let mut head = game.actors.get(actor).effects;
    game.effects.detach(&mut head, effect);
    game.actors.get_mut(actor).effects = head;
}

/// Make sure the level's periodic kind-0x9b event is on the event
/// queue, creating it with a period of 700 minus three per level when
/// it is missing; past level 50 a faster kind-0xad event (320 minus
/// three per level) is queued alongside it.
/// C: `deitysys.c::ensure_level_events`.
// @c-function ensure_level_events
pub fn ensure_level_events(game: &mut GameState) {
    if game
        .event_queue
        .iter()
        .any(|event| game.event_records.get(*event).callback == EventCallback::LevelPeriodic)
    {
        return;
    }

    let periodic = LEVEL_PERIODIC_BASE.wrapping_sub(
        game.dungeon_level
            .wrapping_mul(LEVEL_EVENT_DEPTH_MULTIPLIER),
    );
    let periodic_event = game.event_records.insert(EventRecord {
        due_tick: game.game_clock.wrapping_add(periodic),
        repeat_period: periodic,
        callback: EventCallback::LevelPeriodic,
        integer_argument: 0,
        ..EventRecord::default()
    });
    game.event_queue.insert(0, periodic_event);

    if game.dungeon_level > LEVEL_DEEP_EVENT_THRESHOLD {
        let deep = LEVEL_DEEP_BASE.wrapping_sub(
            game.dungeon_level
                .wrapping_mul(LEVEL_EVENT_DEPTH_MULTIPLIER),
        );
        let deep_event = game.event_records.insert(EventRecord {
            due_tick: game.game_clock.wrapping_add(deep),
            repeat_period: deep,
            callback: EventCallback::LevelDeep,
            integer_argument: 0,
            ..EventRecord::default()
        });
        game.event_queue.insert(0, deep_event);
    }
}

/// One turn of the deity/world tick; see the header comment.  index
/// doubles as the controlling deity's favor after the decay loop and
/// as the creature count in the replenishment pass.
/// C: `deitysys.c::deity_favor_tick`.
// @c-function deity_favor_tick
pub fn deity_favor_tick(
    game: &mut GameState,
    deities: &mut DeityState,
    services: &mut impl DeityGameServices,
) {
    for deity in Deity::ALL {
        if deity != deities.controlling {
            let decayed = deities.favor(deity).wrapping_sub(1).max(0);
            deities.set_favor(deity, decayed);
        }
    }

    let hero = game.hero.expect("deity tick requires the hero");
    let controlling = deities.controlling;
    let controlling_favor = deities.favor(controlling);
    let hero_worships_controller = game.actors.get(hero).disposition.deity() == controlling;

    let omen_roll = services.random_below(OMEN_ROLL_FACES);
    if omen_roll < OMEN_ROLL_UNDER && game.actors.get(hero).variant.is_priestly() {
        services.write_message_line(if hero_worships_controller {
            "your god is in effect"
        } else {
            "your god is not in effect"
        });
        services.write_message_line(&format!(
            "{} is{}",
            controlling.name(),
            mood_for_favor(controlling_favor)
        ));
    }

    if hero_worships_controller {
        if controlling_favor < DISOWN_FAVOR_BELOW
            && services.random_below(OMEN_ROLL_FACES) < DISOWN_ROLL_UNDER
        {
            services.play_sound_effect(SoundEffect::SweepsThree);
            services.write_message_line("a voice booms:");
            services.write_message_line("YOU HAVE OFFENDED ME FOR THE LAST TIME!!!!");
            loop {
                let deity = Deity::from_roll(services.random_below(Deity::ALL.len() as GameInt));
                if deity != controlling {
                    game.actors.get_mut(hero).disposition.set_deity(deity);
                    break;
                }
            }
            let stats = &mut game.actors.get_mut(hero).stats;
            stats.maximum_hit_points = stats
                .maximum_hit_points
                .wrapping_sub(stats.maximum_hit_points / DISOWN_HIT_POINT_DIVISOR);
            stats.hit_points = stats.hit_points.min(stats.maximum_hit_points);
            services.refresh_creature_panel(game, hero);
            deities.set_favor(controlling, FAVOR_AFTER_EVENT);
        }

        if controlling_favor > REASSURANCE_FAVOR_OVER {
            services.play_sound_effect(SoundEffect::SweepsThree);
            services.write_message_line("a voice booms:");
            services.write_message_line("I HEAR YOU, OH PIOUS SOUL");
        }

        if controlling_favor > CURE_FAVOR_OVER
            && services.random_below(OMEN_ROLL_FACES) < OMEN_ROLL_UNDER
        {
            if game.actors.get(hero).modes.contains(ActorModes::CANNOT_SEE) {
                services.write_message_line("you can see again!");
                game.actors
                    .get_mut(hero)
                    .modes
                    .remove(ActorModes::CANNOT_SEE);
            }
            let effect = game.effects.find_by_kind(
                game.actors.get(hero).effects,
                EffectKindId::CharmMonster.id(),
            );
            if let Some(effect) = effect {
                detach_actor_effect(game, hero, effect);
            }
            deities.set_favor(controlling, FAVOR_AFTER_EVENT);
        }

        if controlling_favor > BLESSING_FAVOR_OVER
            && services.random_below(OMEN_ROLL_FACES) < OMEN_ROLL_UNDER
        {
            let actor = game.actors.get(hero);
            services.execute_cell_effect(
                game,
                actor.position,
                make_effect(
                    ActionId::SeeInDark.record_kind(),
                    GameInt::from(actor.level),
                ),
            );
        }

        if controlling_favor > REWARD_FAVOR_OVER
            && services.random_below(OMEN_ROLL_FACES) < OMEN_ROLL_UNDER
        {
            services.play_sound_effect(SoundEffect::SweepsThree);
            services.write_message_line("a voice booms:");
            services.write_message_line("YOU ARE GRANTED A BOON!!");
            let stats = &mut game.actors.get_mut(hero).stats;
            stats.maximum_hit_points = stats.maximum_hit_points.wrapping_add(REWARD_STAT_GAIN);
            stats.maximum_mana = stats.maximum_mana.wrapping_add(REWARD_STAT_GAIN as u8);
            stats.hit_points = stats.maximum_hit_points;
            services.refresh_creature_panel(game, hero);
            deities.set_favor(controlling, FAVOR_AFTER_EVENT);
        }

        if controlling_favor > TREASURE_FAVOR_OVER {
            if services.random_below(TREASURE_ROLL_FACES) < TREASURE_ROLL_UNDER {
                let actor = game.actors.get(hero);
                services.drop_hoard(
                    game,
                    GameInt::from(actor.level),
                    GameInt::from(actor.level) / TREASURE_LEVEL_DIVISOR + 1,
                    actor.position,
                );
                services.write_message_line("TAKE THE TREASURE I GRANT THEE!");
            }
            deities.set_favor(controlling, FAVOR_AFTER_EVENT);
        }
    } else {
        if controlling_favor < RIVAL_STRIKE_FAVOR_BELOW
            && services.random_below(OMEN_ROLL_FACES) < RIVAL_STRIKE_ROLL_UNDER
        {
            services.write_message_line("...and, from out of nowhere,...");
            let level = GameInt::from(game.actors.get(hero).level);
            services.resolve_strike_damage(
                game,
                hero,
                make_effect(ActionId::LightningBolt.record_kind(), level),
            );
            deities.set_favor(controlling, FAVOR_AFTER_EVENT);
        }

        if controlling_favor < MINION_FAVOR_BELOW
            && services.random_below(OMEN_ROLL_FACES) < MINION_ROLL_UNDER
        {
            let level = game.dungeon_level / CREATURE_LEVEL_DIVISOR + CREATURE_LEVEL_BASE;
            if let Some(new_actor) = services.create_creature(game, level) {
                let hero_position = game.actors.get(hero).position;
                {
                    let actor = game.actors.get_mut(new_actor);
                    actor.modes.remove(ActorModes::NEVER_NOTICES);
                    actor.modes.insert(ActorModes::REJECTS_RECRUITING);
                    actor.quarry = Some(hero);
                    actor.state_flags.insert(ActorStateFlags::HUNTING);
                }
                let position = services.find_open_position(game, hero_position);
                services.place_actor(game, new_actor, position);
                game.actors.get_mut(new_actor).stored_moves =
                    game.game_clock.wrapping_add(1) as u16;
                game.prepend_creature(new_actor);
                services.play_sound_effect(SoundEffect::SweepsThree);
                services.write_message_line("a voice booms:");
                services.write_message_line("MY MINION WILL CRUSH YOUR LIFE!!!");
                deities.set_favor(controlling, FAVOR_AFTER_EVENT);
            }
        }
    }

    deities.controlling = Deity::from_roll(services.random_below(Deity::ALL.len() as GameInt));

    if game.dungeon_level > REPOPULATION_LEVEL_OVER {
        let creature_count = game.creature_ids().len();
        for _ in creature_count..REPOPULATION_TARGET {
            if services.random_below(REPOPULATION_ROLL_FACES) < REPOPULATION_ROLL_UNDER {
                let level = game.dungeon_level / CREATURE_LEVEL_DIVISOR + CREATURE_LEVEL_BASE;
                if let Some(new_actor) = services.create_creature(game, level) {
                    {
                        let actor = game.actors.get_mut(new_actor);
                        actor.state_flags.insert(ActorStateFlags::HUNTING);
                        actor.stored_moves = game.game_clock.wrapping_add(1) as u16;
                    }
                    game.prepend_creature(new_actor);
                    services.place_actor(game, new_actor, Position::default());
                    if services.actor_is_visible(game, new_actor) {
                        services.play_sound_effect(SoundEffect::PairsDescending);
                    }
                }
            }
        }
    }
}

/// The upper-case C prayer command.  Priestly character classes learn
/// who rules the world and their god's mood, and earn level-scaled
/// favor; everyone may sacrifice an item — a cursed wielded item is
/// refused, a wielded one is unequipped, and the rest vanishes for favor
/// worth its descriptor value plus 500 per master-variant effect, minus ten favor when the
/// lot came to less than forty.  Praying costs three moves.
/// C: `deitysys.c::pray_or_sacrifice`.
// @c-function pray_or_sacrifice
pub fn pray_or_sacrifice(
    game: &mut GameState,
    deities: &mut DeityState,
    actor: Id<Actor>,
    services: &mut impl DeityGameServices,
) -> bool {
    let actor_deity = game.actors.get(actor).disposition.deity();
    services.write_message_line(&format!("you kneel and pray to {}", actor_deity.name()));

    let mut favor_increment = if game.actors.get(actor).variant.is_priestly() {
        let increment = GameInt::from(game.actors.get(actor).level) / PRIEST_FAVOR_LEVEL_DIVISOR
            + PRIEST_FAVOR_BASE;
        services.write_message_line(&format!(
            "{} was in control over the world",
            deities.controlling.name()
        ));
        services.write_message_line(&format!(
            "{} was{}",
            actor_deity.name(),
            mood_for_favor(deities.favor(actor_deity))
        ));
        increment
    } else {
        PRAYER_DEFAULT_FAVOR_INCREMENT
    };

    let prompt = format!("sacrifice an item to {}? (y/n)", actor_deity.name());
    services.write_message_line(&prompt);
    let answer = loop {
        let key = services.read_key_code() as u8;
        if key == b'y' || key == b'n' {
            break key;
        }
        services.write_message_line(&prompt);
    };

    if answer == b'y' {
        if let Some(selected_item) = services.choose_sacrifice(game, actor) {
            if game.items.get(selected_item).is_campaign_artifact() {
                services.write_message_line("the Touchstone refuses the sacrifice");
                charge_prayer_moves(game, actor, services);
                return true;
            }
            let equipment = game.actors.get(actor).equipment.as_ref();
            let right_hand = equipment.and_then(|slots| slots.right_hand());
            let left_hand = equipment.and_then(|slots| slots.left_hand());

            if right_hand != Some(selected_item) && left_hand != Some(selected_item) {
                services.unlink_actor_item(game, actor, selected_item);
            } else if game
                .effects
                .find_by_kind(
                    game.items.get(selected_item).effects,
                    EffectKindId::ActorCurse.id(),
                )
                .is_some()
            {
                services.write_message_line("A POX ON YOU!!!");
                charge_prayer_moves(game, actor, services);
                return true;
            } else {
                if right_hand == Some(selected_item) {
                    services.run_item_tag(game, right_hand, EffectTagId::FastenedItem.id());
                    let equipment = game
                        .actors
                        .get_mut(actor)
                        .equipment
                        .as_mut()
                        .expect("equipped sacrifice requires equipment slots");
                    equipment.set_right_hand(None);
                    if equipment.left_hand() == Some(selected_item) {
                        equipment.set_left_hand(None);
                    }
                }
                let remaining_left = game
                    .actors
                    .get(actor)
                    .equipment
                    .as_ref()
                    .and_then(|slots| slots.left_hand());
                if remaining_left == Some(selected_item) {
                    let current_right = game
                        .actors
                        .get(actor)
                        .equipment
                        .as_ref()
                        .and_then(|slots| slots.right_hand());
                    services.run_item_tag(game, current_right, EffectTagId::FastenedItem.id());
                    game.actors
                        .get_mut(actor)
                        .equipment
                        .as_mut()
                        .expect("equipped sacrifice requires equipment slots")
                        .set_left_hand(None);
                }
            }

            let item = game.items.get(selected_item).clone();
            let mut item_value = game.item_catalog.kind(item.item_class, item.kind).variants
                [usize::from(item.variant)]
            .base_value;
            let mut effect = item.effects;
            while let Some(effect_id) = effect {
                let record = game.effects.get(effect_id);
                if action_definition_from_record_kind(record.kind).is_some() {
                    item_value = item_value.wrapping_add(PRAYER_EFFECT_VALUE);
                }
                effect = record.next;
            }

            favor_increment = favor_increment.wrapping_add(item_value / PRAYER_EFFECT_VALUE);
            services.place_item(game, selected_item, game.actors.get(actor).position);
            services.remove_actor_record(game, selected_item, true);
            services.write_message_line("the item vanished with a puff of blue smoke");
            if item_value < PRAYER_LOW_VALUE_THRESHOLD {
                favor_increment = favor_increment.wrapping_sub(PRAYER_LOW_VALUE_PENALTY);
                services.write_message_line("(a very low value...)");
            }
        }
    }

    deities.controlling = actor_deity;
    if services.random_below(PRAYER_FAVOR_ROLL) < PRAYER_FAVOR_ROLL_LIMIT {
        deities.add_favor_capped(actor_deity, favor_increment);
    }
    charge_prayer_moves(game, actor, services);
    true
}

fn charge_prayer_moves(
    game: &mut GameState,
    actor: Id<Actor>,
    services: &mut impl DeityGameServices,
) {
    let pace = services.pace_after_effects(game, actor);
    let cost = pace.wrapping_mul(PRAYER_MOVE_COST);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(cost);
}

/// A non-hero creature's prayer: only creatures worshipping a deity
/// other than the hero's pray, seven times in twenty.  When the hero
/// can see it, the prayer may be announced; priestly variants earn
/// level-scaled favor for their deity (others one point), capped at
/// one hundred, and the prayer costs the creature one move.
/// C: `deitysys.c::update_deity_prayer`.
// @c-function update_deity_prayer
pub fn update_deity_prayer(
    game: &mut GameState,
    deities: &mut DeityState,
    actor: Id<Actor>,
    services: &mut impl DeityGameServices,
) -> bool {
    let focus = game
        .focus_actor
        .expect("deity prayer requires a focus actor");
    deities.controlling = game.actors.get(focus).disposition.deity();
    let hero = game.hero.expect("deity prayer requires the hero");
    if game.actors.get(hero).disposition.deity() == deities.controlling
        || services.random_below(DEITY_PRAYER_ROLL) < DEITY_PRAYER_SKIP_LIMIT
    {
        return false;
    }

    if services.actor_is_visible(game, focus)
        && services.random_below(DEITY_ANNOUNCEMENT_ROLL) < DEITY_ANNOUNCEMENT_LIMIT
    {
        let actor_name = services.describe_actor(game, actor);
        services.write_message_line(&format!(
            "the {actor_name} is praying to {}",
            deities.controlling.name()
        ));
    }

    let increment = if game.actors.get(actor).variant.is_priestly() {
        GameInt::from(game.actors.get(actor).level) / PRIEST_FAVOR_LEVEL_DIVISOR + PRIEST_FAVOR_BASE
    } else {
        PRIEST_FAVOR_BASE
    };
    deities.add_favor_capped(deities.controlling, increment);
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(pace);
    true
}

/// The tell-time effect: when the acting creature is the hero, speak
/// the time as hour:minute month-day-year with a tone (sound 6).
/// C: `deitysys.c::object_tell_time_effect`.
// @c-function object_tell_time_effect
pub fn object_tell_time_effect(game: &GameState, services: &mut impl DeityGameServices) {
    if game.focus_actor == game.hero {
        services.write_message_line("at the tone, the time and date is:");
        services.write_message_line(&format!(
            "{}:{} {}-{}-{}",
            game.calendar.hour,
            game.calendar.ticks / CALENDAR_TICKS_PER_MINUTE,
            game.calendar.month + CALENDAR_DISPLAY_BASE,
            game.calendar.day + CALENDAR_DISPLAY_BASE,
            game.calendar.year
        ));
        services.play_sound_effect(SoundEffect::AlternatingRise);
    }
}

/// One calendar tick.  Nightfall at 19:00 wakes the nocturnal kind,
/// morning at 7:00 puts it to sleep; day 15 is the full moon (with its
/// transformation pass), day 31 the new moon; the seasons turn with
/// the months and winter starts the new year.
/// C: `deitysys.c::advance_calendar_clock`.
// @c-function advance_calendar_clock
pub fn advance_calendar_clock(game: &mut GameState, services: &mut impl DeityGameServices) {
    game.calendar.ticks = game.calendar.ticks.wrapping_add(1);
    if game.calendar.ticks <= CALENDAR_HOUR_TICK_LIMIT {
        return;
    }

    game.calendar.ticks = 0;
    game.calendar.hour = game.calendar.hour.wrapping_add(1);
    if game.calendar.hour == CALENDAR_NIGHT_HOUR {
        services.write_message_line("it is night");
        wake_matching_actors(game, services);
    } else if game.calendar.hour == CALENDAR_MORNING_HOUR {
        services.write_message_line("good morning");
        put_matching_actors_to_sleep(game, services);
    }

    if game.calendar.hour <= CALENDAR_HOUR_LIMIT {
        return;
    }
    game.calendar.hour = 0;
    game.calendar.day = game.calendar.day.wrapping_add(1);
    if game.calendar.day == CALENDAR_NEW_MOON_DAY {
        services.write_message_line("it is a new moon");
    } else if game.calendar.day == CALENDAR_FULL_MOON_DAY {
        services.write_message_line("it is full moon");
        transform_random_actors(game, services);
    }

    if game.calendar.day <= CALENDAR_DAY_LIMIT {
        return;
    }
    game.calendar.day = 0;
    game.calendar.month = game.calendar.month.wrapping_add(1);
    if game.calendar.month > CALENDAR_MONTH_LIMIT {
        game.calendar.month = 0;
        game.calendar.year = game.calendar.year.wrapping_add(1);
    }
    match game.calendar.month {
        month if month == SeasonStart::Winter as GameInt => {
            services.write_message_line("it is Winter. Happy New Year!")
        }
        month if month == SeasonStart::Spring as GameInt => {
            services.write_message_line("it is Spring")
        }
        month if month == SeasonStart::Summer as GameInt => {
            services.write_message_line("it is Summer")
        }
        month if month == SeasonStart::Autumn as GameInt => {
            services.write_message_line("it is Autumn")
        }
        _ => {}
    }
}

/// The full-moon pass, run from the calendar on day 15 past level ten.
/// Each creature of kinds 0, 2, 13 or 14 not already changed (kind-0x1c
/// effect of magnitude 0x1b) may change, dungeon-level times in a
/// hundred: glyph 0x61, marker effects 0x1c/0x1b and 0x9c/1 attached,
/// pace cut to a third plus one, damage, strength and to-hit doubled,
/// quarry fixed on the hero, and mode 1 (hunting) selected.
/// C: `deitysys.c::transform_random_actors`.
// @c-function transform_random_actors
pub fn transform_random_actors(game: &mut GameState, services: &mut impl DeityGameServices) {
    if game.dungeon_level < TRANSFORMATION_MINIMUM_DUNGEON_LEVEL {
        return;
    }
    let hero = game.hero.expect("transformation pass requires the hero");
    for actor_id in game.creature_ids() {
        let actor = game.actors.get(actor_id);
        let marker = game
            .effects
            .find_by_kind(actor.effects, EffectKindId::Adjective.id());
        let already_transformed = marker.is_some_and(|record| {
            game.effects.get(record).magnitude == ActorAdjective::Were as GameInt
        });
        if already_transformed
            || !matches!(
                ActorSpeciesKind::from_index(actor.kind_index),
                Some(
                    ActorSpeciesKind::Human
                        | ActorSpeciesKind::Animal
                        | ActorSpeciesKind::Orc
                        | ActorSpeciesKind::Goblin
                )
            )
            || actor_id == hero
            || services.random_below(TRANSFORMATION_ROLL_FACES) > game.dungeon_level
        {
            continue;
        }

        if services.actor_is_visible(game, actor_id) {
            let name = services.describe_actor(game, actor_id);
            services.write_message_line(&format!("the {name} gets hairier, faster and stronger!"));
        }

        {
            let actor = game.actors.get_mut(actor_id);
            actor.glyph = TRANSFORMATION_GLYPH;
            actor.stats.pace = actor.stats.pace / TRANSFORMATION_PACE_DIVISOR + 1;
            actor.stats.damage = actor.stats.damage.wrapping_mul(2);
            actor.stats.base_stats[ActorAttribute::Strength.index()] =
                actor.stats.base_stats[ActorAttribute::Strength.index()].wrapping_mul(2);
            actor.stats.to_hit = actor.stats.to_hit.wrapping_mul(2);
            actor.quarry = Some(hero);
            actor
                .state_flags
                .set_exclusive_mode(ActorStateFlags::HUNTING);
        }
        prepend_actor_effect(
            game,
            actor_id,
            make_effect(
                EffectKindId::Adjective.id(),
                ActorAdjective::Were as GameInt,
            ),
        );
        prepend_actor_effect(
            game,
            actor_id,
            make_effect(
                EffectKindId::SilverVulnerability.id(),
                SILVER_VULNERABILITY_MAGNITUDE,
            ),
        );
    }
}

/// Nightfall: every sleeping kind-5 creature wakes, fixes its quarry
/// on the hero and goes to mode 1 (hunting); announced when the hero
/// can see it.
/// C: `deitysys.c::wake_matching_actors`.
// @c-function wake_matching_actors
pub fn wake_matching_actors(game: &mut GameState, services: &mut impl DeityGameServices) {
    let hero = game.hero.expect("wake pass requires the hero");
    for actor_id in game.creature_ids() {
        let actor = game.actors.get(actor_id);
        if actor.kind_index != ActorSpeciesKind::Vampire as u8
            || actor_id == hero
            || !actor.state_flags.contains(ActorStateFlags::ASLEEP)
        {
            continue;
        }
        if services.actor_is_visible(game, actor_id) {
            let name = services.describe_actor(game, actor_id);
            services.write_message_line(&format!("the {name} opens his eyes!"));
        }
        let actor = game.actors.get_mut(actor_id);
        actor.quarry = Some(hero);
        actor
            .state_flags
            .set_exclusive_mode(ActorStateFlags::HUNTING);
    }
}

/// Morning: every kind-5 creature drops its quarry and goes to mode 2
/// (asleep); announced when the hero can see it.
/// C: `deitysys.c::put_matching_actors_to_sleep`.
// @c-function put_matching_actors_to_sleep
pub fn put_matching_actors_to_sleep(game: &mut GameState, services: &mut impl DeityGameServices) {
    let hero = game.hero.expect("sleep pass requires the hero");
    for actor_id in game.creature_ids() {
        let actor = game.actors.get(actor_id);
        if actor.kind_index != ActorSpeciesKind::Vampire as u8 || actor_id == hero {
            continue;
        }
        if services.actor_is_visible(game, actor_id) {
            let name = services.describe_actor(game, actor_id);
            services.write_message_line(&format!("the {name} falls asleep!"));
        }
        let actor = game.actors.get_mut(actor_id);
        actor.quarry = None;
        actor
            .state_flags
            .set_exclusive_mode(ActorStateFlags::ASLEEP);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::{ActorStats, ActorVariant, Calendar, EquipmentSlots, QuestItemRole};
    use std::collections::VecDeque;

    #[derive(Default)]
    struct Services {
        random: VecDeque<GameInt>,
        keys: VecDeque<u8>,
        messages: Vec<String>,
        sounds: Vec<SoundEffect>,
        refreshed: Vec<Id<Actor>>,
        cell_effects: Vec<(Position, EffectRecord)>,
        hoards: Vec<(GameInt, GameInt, Position)>,
        strikes: Vec<(Id<Actor>, EffectRecord)>,
        placements: Vec<(Id<Actor>, Position)>,
        selected_item: Option<Id<Item>>,
        unlinked_items: Vec<(Id<Actor>, Id<Item>)>,
        item_tags: Vec<(Option<Id<Item>>, u16)>,
        placed_items: Vec<(Id<Item>, Position)>,
        removed_items: Vec<(Id<Item>, bool)>,
        visible: bool,
        pace: u16,
        create_creature: bool,
    }

    impl RandomSource for Services {
        fn random_below(&mut self, upper: GameInt) -> GameInt {
            let value = self.random.pop_front().expect("missing deterministic roll");
            assert!((1..=upper).contains(&value));
            value
        }
    }

    impl MessageSink for Services {
        fn write_message_line(&mut self, text: &str) {
            self.messages.push(text.to_owned());
        }
    }

    impl SoundSink for Services {
        fn play_sound_effect(&mut self, effect: SoundEffect) {
            self.sounds.push(effect);
        }
    }

    impl KeyInput for Services {
        fn read_key_code(&mut self) -> u16 {
            u16::from(self.keys.pop_front().expect("missing deterministic key"))
        }
    }

    impl DeityGameServices for Services {
        fn refresh_creature_panel(&mut self, _game: &GameState, actor: Id<Actor>) {
            self.refreshed.push(actor);
        }

        fn execute_cell_effect(
            &mut self,
            _game: &mut GameState,
            position: Position,
            effect: EffectRecord,
        ) {
            self.cell_effects.push((position, effect));
        }

        fn drop_hoard(
            &mut self,
            _game: &mut GameState,
            level: GameInt,
            count: GameInt,
            position: Position,
        ) {
            self.hoards.push((level, count, position));
        }

        fn resolve_strike_damage(
            &mut self,
            _game: &mut GameState,
            actor: Id<Actor>,
            effect: EffectRecord,
        ) {
            self.strikes.push((actor, effect));
        }

        fn create_creature(&mut self, game: &mut GameState, level: GameInt) -> Option<Id<Actor>> {
            self.create_creature.then(|| {
                game.actors.insert(Actor {
                    level: level as u8,
                    ..Actor::default()
                })
            })
        }

        fn find_open_position(&mut self, _game: &GameState, origin: Position) -> Position {
            Position::new(origin.row.wrapping_add(1), origin.column)
        }

        fn place_actor(&mut self, game: &mut GameState, actor: Id<Actor>, position: Position) {
            game.actors.get_mut(actor).position = position;
            self.placements.push((actor, position));
        }

        fn actor_is_visible(&mut self, _game: &GameState, _actor: Id<Actor>) -> bool {
            self.visible
        }

        fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
            game.actors.get(actor).name.clone()
        }

        fn choose_sacrifice(
            &mut self,
            _game: &mut GameState,
            _actor: Id<Actor>,
        ) -> Option<Id<Item>> {
            self.selected_item
        }

        fn unlink_actor_item(&mut self, game: &mut GameState, actor: Id<Actor>, item: Id<Item>) {
            if game.actors.get(actor).inventory == Some(item) {
                game.actors.get_mut(actor).inventory = game.items.get(item).next;
            }
            self.unlinked_items.push((actor, item));
        }

        fn run_item_tag(&mut self, _game: &mut GameState, item: Option<Id<Item>>, tag: u16) {
            self.item_tags.push((item, tag));
        }

        fn place_item(&mut self, game: &mut GameState, item: Id<Item>, position: Position) {
            game.items.get_mut(item).row = position.row;
            game.items.get_mut(item).column = position.column;
            self.placed_items.push((item, position));
        }

        fn remove_actor_record(&mut self, _game: &mut GameState, item: Id<Item>, announce: bool) {
            self.removed_items.push((item, announce));
        }

        fn pace_after_effects(&mut self, _game: &GameState, _actor: Id<Actor>) -> u16 {
            self.pace
        }
    }

    fn game_with_hero() -> (GameState, Id<Actor>) {
        let mut game = GameState::default();
        let hero = game.actors.insert(Actor {
            name: "hero".to_owned(),
            disposition: crate::model::ActorDisposition(Deity::Gaia as u8),
            position: Position::new(10, 20),
            ..Actor::default()
        });
        game.hero = Some(hero);
        game.focus_actor = Some(hero);
        game.prepend_creature(hero);
        (game, hero)
    }

    #[test]
    fn level_events_are_prepended_with_depth_scaled_periods() {
        let mut game = GameState {
            game_clock: 100,
            dungeon_level: 51,
            ..GameState::default()
        };
        ensure_level_events(&mut game);
        assert_eq!(game.event_queue.len(), 2);
        let deep = game.event_records.get(game.event_queue[0]);
        assert_eq!(deep.callback, EventCallback::LevelDeep);
        assert_eq!(deep.repeat_period, 167);
        assert_eq!(deep.due_tick, 267);
        let periodic = game.event_records.get(game.event_queue[1]);
        assert_eq!(periodic.callback, EventCallback::LevelPeriodic);
        assert_eq!(periodic.repeat_period, 547);
        assert_eq!(periodic.due_tick, 647);

        ensure_level_events(&mut game);
        assert_eq!(game.event_queue.len(), 2);
    }

    #[test]
    fn tell_time_uses_the_original_unpadded_calendar_format() {
        let (mut game, _) = game_with_hero();
        game.calendar = Calendar {
            ticks: 40,
            hour: 13,
            day: 5,
            month: 3,
            year: 1991,
        };
        let mut services = Services::default();
        object_tell_time_effect(&game, &mut services);
        assert_eq!(
            services.messages,
            ["at the tone, the time and date is:", "13:2 4-6-1991"]
        );
        assert_eq!(services.sounds, [SoundEffect::AlternatingRise]);
    }

    #[test]
    fn nightfall_wakes_sleeping_kind_five_actors() {
        let (mut game, hero) = game_with_hero();
        let sleeper = game.actors.insert(Actor {
            name: "owl".to_owned(),
            kind_index: ActorSpeciesKind::Vampire as u8,
            state_flags: ActorStateFlags(ActorStateFlags::ASLEEP),
            ..Actor::default()
        });
        game.prepend_creature(sleeper);
        game.calendar.hour = 18;
        game.calendar.ticks = CALENDAR_HOUR_TICK_LIMIT;
        let mut services = Services {
            visible: true,
            ..Services::default()
        };

        advance_calendar_clock(&mut game, &mut services);
        assert_eq!(game.calendar.hour, CALENDAR_NIGHT_HOUR);
        assert_eq!(game.actors.get(sleeper).quarry, Some(hero));
        assert!(game
            .actors
            .get(sleeper)
            .state_flags
            .contains(ActorStateFlags::HUNTING));
        assert_eq!(
            services.messages,
            ["it is night", "the owl opens his eyes!"]
        );
    }

    #[test]
    fn full_moon_transformation_changes_stats_and_prepends_both_effects() {
        let (mut game, hero) = game_with_hero();
        game.dungeon_level = 20;
        let werewolf = game.actors.insert(Actor {
            name: "wolf".to_owned(),
            kind_index: 2,
            stats: ActorStats {
                pace: 9,
                damage: 4,
                base_stats: [7, 0, 0, 0, 0, 0],
                to_hit: 6,
                ..ActorStats::default()
            },
            ..Actor::default()
        });
        game.prepend_creature(werewolf);
        let mut services = Services {
            random: VecDeque::from([20]),
            visible: true,
            ..Services::default()
        };

        transform_random_actors(&mut game, &mut services);
        let actor = game.actors.get(werewolf);
        assert_eq!(actor.glyph, b'a');
        assert_eq!(actor.stats.pace, 4);
        assert_eq!(actor.stats.damage, 8);
        assert_eq!(actor.stats.base_stats[0], 14);
        assert_eq!(actor.stats.to_hit, 12);
        assert_eq!(actor.quarry, Some(hero));
        assert!(actor.state_flags.contains(ActorStateFlags::HUNTING));
        let speed = actor.effects.expect("speed effect");
        let marker = game.effects.get(speed).next.expect("marker effect");
        assert_eq!(
            game.effects.get(speed).kind,
            EffectKindId::SilverVulnerability.id()
        );
        assert_eq!(game.effects.get(marker).kind, EffectKindId::Adjective.id());
        assert_eq!(
            services.messages,
            ["the wolf gets hairier, faster and stronger!"]
        );
    }

    #[test]
    fn creature_prayer_caps_favor_and_charges_one_pace() {
        let (mut game, _) = game_with_hero();
        let priest = game.actors.insert(Actor {
            name: "priest".to_owned(),
            disposition: crate::model::ActorDisposition(Deity::Odin as u8),
            variant: ActorVariant(6),
            level: 25,
            ..Actor::default()
        });
        game.focus_actor = Some(priest);
        let mut deities = DeityState::default();
        deities.set_favor(Deity::Odin, 99);
        let mut services = Services {
            random: VecDeque::from([20, 1]),
            visible: true,
            pace: 7,
            ..Services::default()
        };

        assert!(update_deity_prayer(
            &mut game,
            &mut deities,
            priest,
            &mut services
        ));
        assert_eq!(deities.controlling, Deity::Odin);
        assert_eq!(deities.favor(Deity::Odin), 100);
        assert_eq!(game.actors.get(priest).stored_moves, 7);
        assert_eq!(services.messages, ["the priest is praying to Odin"]);
    }

    #[test]
    fn prayer_without_sacrifice_updates_favor_and_move_cost() {
        let (mut game, hero) = game_with_hero();
        let mut deities = DeityState::default();
        let mut services = Services {
            random: VecDeque::from([1]),
            keys: VecDeque::from([b'n']),
            pace: 4,
            ..Services::default()
        };

        assert!(pray_or_sacrifice(
            &mut game,
            &mut deities,
            hero,
            &mut services
        ));
        assert_eq!(deities.controlling, Deity::Gaia);
        assert_eq!(deities.favor(Deity::Gaia), 51);
        assert_eq!(game.actors.get(hero).stored_moves, 12);
        assert_eq!(
            services.messages,
            [
                "you kneel and pray to Gaia",
                "sacrifice an item to Gaia? (y/n)"
            ]
        );
    }

    #[test]
    fn campaign_artifact_refuses_sacrifice_and_remains_in_inventory() {
        let (mut game, hero) = game_with_hero();
        let touchstone = game.items.insert(Item {
            quest_role: QuestItemRole::Touchstone,
            ..Item::default()
        });
        game.actors.get_mut(hero).inventory = Some(touchstone);
        let mut deities = DeityState::default();
        let mut services = Services {
            keys: VecDeque::from([b'y']),
            selected_item: Some(touchstone),
            pace: 3,
            ..Services::default()
        };

        assert!(pray_or_sacrifice(
            &mut game,
            &mut deities,
            hero,
            &mut services,
        ));
        assert_eq!(game.actors.get(hero).inventory, Some(touchstone));
        assert_eq!(game.actors.get(hero).stored_moves, 9);
        assert!(services.removed_items.is_empty());
        assert!(services
            .messages
            .iter()
            .any(|message| message == "the Touchstone refuses the sacrifice"));
    }

    #[test]
    fn quiet_deity_tick_decays_rivals_and_selects_the_next_controller() {
        let (mut game, _) = game_with_hero();
        let mut deities = DeityState::default();
        let mut services = Services {
            random: VecDeque::from([20, 1]),
            ..Services::default()
        };

        deity_favor_tick(&mut game, &mut deities, &mut services);
        assert_eq!(deities.favor(Deity::Gaia), 50);
        assert_eq!(deities.favor(Deity::Odin), 49);
        assert_eq!(deities.controlling, Deity::Odin);
        assert!(services.messages.is_empty());
    }

    #[test]
    fn morning_sleep_pass_clears_quarry_and_selects_sleep_mode() {
        let (mut game, hero) = game_with_hero();
        let creature = game.actors.insert(Actor {
            name: "owl".to_owned(),
            kind_index: ActorSpeciesKind::Vampire as u8,
            quarry: Some(hero),
            state_flags: ActorStateFlags(ActorStateFlags::HUNTING | ActorStateFlags::CASTING),
            equipment: Some(EquipmentSlots::default()),
            ..Actor::default()
        });
        game.prepend_creature(creature);
        let mut services = Services {
            visible: true,
            ..Services::default()
        };

        put_matching_actors_to_sleep(&mut game, &mut services);
        let actor = game.actors.get(creature);
        assert_eq!(actor.quarry, None);
        assert_eq!(actor.state_flags.0, ActorStateFlags::ASLEEP);
        assert_eq!(services.messages, ["the owl falls asleep!"]);
    }
}
