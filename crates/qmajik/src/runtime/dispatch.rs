//! Typed replacement for the DOS effect-handler pointer table.
//!
//! The recovered executable used one unprototyped function-pointer table for
//! several distinct call shapes. Native Rust keeps the selector identities
//! but checks the semantic target before entering each translated function.

use qmajik_game::display::DisplayBackend;
use qmajik_game::model::{Actor, EffectRecord, GameInt, GameState, Id, Item, Position};
use qmajik_game::typeall::{ActionTarget, TypeGameServices};

use super::NativeRuntime;

fn actor_target(target: ActionTarget, handler: GameInt) -> Id<Actor> {
    match target {
        ActionTarget::Actor(actor) => actor,
        other => panic!("handler {handler} requires an actor target, received {other:?}"),
    }
}

fn item_target(target: ActionTarget, handler: GameInt) -> Id<Item> {
    match target {
        ActionTarget::Item(item) => item,
        other => panic!("handler {handler} requires an item target, received {other:?}"),
    }
}

fn position_target(target: ActionTarget, handler: GameInt) -> Position {
    match target {
        ActionTarget::Position(position) => position,
        other => panic!("handler {handler} requires a position target, received {other:?}"),
    }
}

fn result(value: bool) -> GameInt {
    GameInt::from(value)
}

impl NativeRuntime {
    #[allow(clippy::too_many_lines)]
    fn dispatch_definition_handler_high(
        &mut self,
        game: &mut GameState,
        handler: GameInt,
        target: ActionTarget,
        source: Id<EffectRecord>,
    ) -> GameInt {
        match handler {
            61 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::navall::choose_random_action(
                    &mut pool,
                    game,
                    self,
                    actor,
                    Some(source),
                ))
            }
            62 => result(qmajik_game::effacts::teleport_actor(
                game,
                self,
                actor_target(target, handler),
            )),
            63 => result(self.with_effect_state(|state, services| {
                qmajik_game::effacts::change_focus_glyph_b(state, game, services)
            })),
            64 => result(self.with_effect_state(|state, services| {
                qmajik_game::effacts::change_focus_glyph_v(state, game, services)
            })),
            65 => result(self.with_effect_state(|state, services| {
                qmajik_game::effacts::change_focus_glyph_a(state, game, services)
            })),
            66 => result(qmajik_game::statall::regenerate_focus_actor(game, self)),
            67 => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::drain_experience_level(
                        state, game, services, actor, source,
                    )
                }))
            }
            68 => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::apply_age_displacement(
                        state, game, services, actor, source,
                    )
                }))
            }
            69 => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::summon_monster_by_name(
                        state, game, services, actor, source,
                    )
                }))
            }
            70 => {
                let item = item_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::spawn_timed_context_effect(state, game, services, item)
                }))
            }
            71 => result(self.with_fight_state(|state, services| {
                qmajik_game::fightall::move_selected_object(state, game, services)
            })),
            72 => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::drain_aura_bearer(state, game, services, actor, source)
                }))
            }
            73 => result(qmajik_game::itemall::identify_item_by_level(
                game,
                self,
                item_target(target, handler),
                source,
            )),
            74 => result(qmajik_game::itemall::dispatch_acting_item_failure(
                game, self, source,
            )),
            75 => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    qmajik_game::itemall::apply_pit_trap(state, game, services, actor, source)
                }))
            }
            76 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::navall::shopkeeper_track_customer(
                    &mut pool, game, self, actor,
                ))
            }
            77 => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::apply_conditional_damage(
                        state, game, services, actor, source,
                    )
                }))
            }
            78 => result(qmajik_game::effacts::clear_blindness_status(
                game,
                self,
                actor_target(target, handler),
            )),
            79 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::navall::update_actor_jump(
                    &mut pool, game, self, actor,
                ))
            }
            80 => result(qmajik_game::statall::object_confusion_effect_tick(
                game,
                self,
                actor_target(target, handler),
            )),
            81 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::remove_spirit(state, game, services, actor)
                }))
            }
            82 => {
                let actor = actor_target(target, handler);
                result(self.with_deity_state(|deities, services| {
                    qmajik_game::deitysys::update_deity_prayer(game, deities, actor, services)
                }))
            }
            83 => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    qmajik_game::itemall::craft_item_attachment(
                        state, game, services, actor, source,
                    )
                }))
            }
            84 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::navall::resolve_actor_theft(
                    &mut pool, game, self, actor,
                ))
            }
            85 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::navall::wake_on_noise(
                    &mut pool, game, self, actor,
                ))
            }
            86 => {
                let item = item_target(target, handler);
                result(self.with_item_state(|state, services| {
                    qmajik_game::itemall::apply_actor_boost(state, game, services, item, source)
                }))
            }
            87 => {
                let mut pool = self.allocator();
                result(qmajik_game::actorsys::apply_random_focus_action(
                    &mut pool, game, self, source,
                ))
            }
            88 => {
                let position = position_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::actorsys::apply_source_focus_action(
                    &mut pool, game, self, source, position,
                ))
            }
            89 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::create_sensitivity(state, game, services, actor, source)
                }))
            }
            90 => result(qmajik_game::statall::apply_rank_gated_focus_link(
                game,
                self,
                Some(actor_target(target, handler)),
                source,
            )),
            91 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_protection(state, game, services, actor, source)
                }))
            }
            92 => result(qmajik_game::itemall::trigger_cell_transition(
                game,
                self,
                position_target(target, handler),
            )),
            93 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_fleeing_if_vulnerable(
                        state, game, services, actor, source,
                    )
                }))
            }
            94 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::cure_poison(state, game, services, actor, source)
                }))
            }
            95 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_healing_or_pain(
                        state, game, services, actor, source,
                    )
                }))
            }
            96 => result(qmajik_game::fightall::refresh_object_glyph(
                game,
                self,
                position_target(target, handler),
            )),
            97 => result(qmajik_game::itemall::add_scaled_charge(
                game,
                self,
                actor_target(target, handler),
                source,
            )),
            98 => result(qmajik_game::itemall::process_charged_wand(
                game,
                self,
                item_target(target, handler),
                source,
            )),
            99 => result(qmajik_game::itemall::create_item_in_empty_cell(
                game,
                self,
                source,
                position_target(target, handler),
            )),
            100 => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::apply_effect_if_type_matches(
                        state, game, services, actor, source,
                    )
                }))
            }
            _ => self.dispatch_definition_handler_upper(game, handler, target, source),
        }
    }
}

impl NativeRuntime {
    #[allow(clippy::too_many_lines)]
    fn dispatch_definition_handler_top(
        &mut self,
        game: &mut GameState,
        handler: GameInt,
        target: ActionTarget,
        source: Id<EffectRecord>,
    ) -> GameInt {
        match handler {
            141 => result(qmajik_game::statall::apply_random_intoxication(
                game,
                self,
                actor_target(target, handler),
            )),
            142 => {
                let actor = actor_target(target, handler);
                result(self.with_game_init_state(|state, services| {
                    qmajik_game::gameinit::detach_and_free_effect(
                        state,
                        game,
                        services,
                        actor,
                        Some(source),
                    )
                }))
            }
            143 => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, _services| {
                    qmajik_game::statall::decay_record(state, game, item, source)
                }))
            }
            144 | 145 => panic!("handler {handler} requires the total-effect accumulator ABI"),
            146 => result(qmajik_game::statall::report_visible_effect(
                game,
                self,
                Some(item_target(target, handler)),
                source,
            )),
            147 => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::release_bound_actor(
                        state,
                        game,
                        services,
                        actor,
                        Some(source),
                    )
                }))
            }
            148 => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::tamed_follower_turn(state, game, services, actor, source)
                }))
            }
            149 => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::npc_seek_wander_tick(state, game, services, actor, source)
                }))
            }
            150 => result(qmajik_game::itemall::clear_other_flags(
                game,
                actor_target(target, handler),
                game.effects.get(source).magnitude as u8,
            )),
            151 => result(self.with_fight_state(|state, services| {
                qmajik_game::fightall::decay_position_record(state, game, services, source)
            })),
            152 => result(self.with_fight_state(|state, services| {
                qmajik_game::fightall::update_decaying_record(state, game, services, source)
            })),
            153 => result(qmajik_game::itemall::accumulate_record_value(
                game,
                self,
                actor_target(target, handler),
            )),
            154 => result(qmajik_game::itemall::update_active_record_value(
                game,
                self,
                actor_target(target, handler),
            )),
            155 => {
                self.with_deity_state(|deities, services| {
                    qmajik_game::deitysys::deity_favor_tick(game, deities, services);
                });
                0
            }
            156 => {
                let position = position_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_cell_silence(
                        state, game, services, source, position,
                    )
                }))
            }
            157 => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::teleport_group_action(state, game, services, actor)
                }))
            }
            158 | 159 => qmajik_game::statview::draw_six_line_panel(self),
            160 => result(qmajik_game::effacts::show_if_selected_record(game, self)),
            161 => {
                qmajik_game::statview::show_rumor_event(game, self, actor_target(target, handler));
                0
            }
            162 => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    qmajik_game::itemall::apply_potion_to_held_item(
                        state, game, services, actor, source,
                    )
                }))
            }
            163 => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    qmajik_game::itemall::transfer_selected_item(state, game, services, actor)
                }))
            }
            164 => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_action_at_position(
                        state, game, services, item, source,
                    )
                }))
            }
            165 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::itemcmd::update_actor_wandering(
                    &mut pool, game, self, actor, source,
                ))
            }
            166 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::itemcmd::move_toward_linked_actor(
                    &mut pool, game, self, actor, source,
                ))
            }
            167 => {
                qmajik_game::deitysys::object_tell_time_effect(game, self);
                0
            }
            168 => result(qmajik_game::navall::start_flying(
                game,
                self,
                actor_target(target, handler),
            )),
            169 => result(qmajik_game::navall::possibly_land(
                game,
                self,
                actor_target(target, handler),
            )),
            170 => {
                let position = position_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::actorsys::update_focused_actor(
                    &mut pool, game, self, source, position,
                ))
            }
            171 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::restore_actor_resources(
                        state, game, services, actor, source,
                    )
                }))
            }
            172 => qmajik_game::statview::draw_six_line_panel(self),
            173 => result(self.with_item_state(|state, services| {
                qmajik_game::itemall::spawn_random_single_record(state, game, services)
            })),
            174 => {
                let actor = actor_target(target, handler);
                let amount = game.effects.get(source).magnitude;
                result(self.with_item_state(|state, services| {
                    qmajik_game::itemall::update_timed_effect(
                        state, game, services, actor, source, amount,
                    )
                }))
            }
            175 => result(qmajik_game::itemall::mark_wall_cell(
                game,
                self,
                position_target(target, handler),
            )),
            176 => result(qmajik_game::itemall::warn_about_fog(
                game,
                self,
                actor_target(target, handler),
                source,
            )),
            177 => qmajik_game::statview::draw_six_line_panel(self),
            _ => panic!("unknown recovered effect handler selector {handler}"),
        }
    }
}

impl NativeRuntime {
    #[allow(clippy::too_many_lines)]
    fn dispatch_definition_handler_upper(
        &mut self,
        game: &mut GameState,
        handler: GameInt,
        target: ActionTarget,
        source: Id<EffectRecord>,
    ) -> GameInt {
        match handler {
            101 => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::mix_carried_potions(state, game, services, actor)
                }))
            }
            102 => {
                let item = item_target(target, handler);
                result(self.with_item_state(|state, services| {
                    qmajik_game::itemall::consume_eligible_effect(
                        state, game, services, item, source,
                    )
                }))
            }
            103 => {
                let item = item_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::apply_visible_impact(state, game, services, item, source)
                }))
            }
            104 => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::apply_probabilistic_actor_damage(
                        state, game, services, actor, source,
                    )
                }))
            }
            105 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::typeall::update_actor_directed_walk(
                    &mut pool, game, self, actor, source,
                ))
            }
            106 => {
                let position = position_target(target, handler);
                let radius = game.effects.get(source).magnitude;
                qmajik_game::typeall::apply_bounded_area(game, self, source, radius, position);
                0
            }
            107 => {
                let position = position_target(target, handler);
                let mut pool = self.allocator();
                qmajik_game::typeall::spread_map_effect(&mut pool, game, source, position);
                0
            }
            108 => {
                qmajik_game::typeall::apply_effect_at_compact_position(
                    game,
                    self,
                    item_target(target, handler),
                    source,
                );
                0
            }
            109 => {
                let mut pool = self.allocator();
                qmajik_game::typeall::apply_pair_at_compact_position(
                    &mut pool,
                    game,
                    item_target(target, handler),
                    source,
                );
                0
            }
            110 => qmajik_game::typeall::execute_position_callbacks(
                game,
                self,
                item_target(target, handler),
                source,
            ),
            111 => qmajik_game::typeall::execute_item_callbacks(
                game,
                self,
                actor_target(target, handler),
                source,
            ),
            112 => {
                qmajik_game::typeall::apply_positioned_chain(
                    game,
                    self,
                    item_target(target, handler),
                    Some(source),
                );
                0
            }
            113 => qmajik_game::typeall::execute_cell_position_callbacks(
                game,
                self,
                position_target(target, handler),
                source,
            ),
            114 => result(qmajik_game::typeall::dispatch_kind_descriptor(
                game, self, source,
            )),
            115 => result(qmajik_game::typeall::apply_effect_at_actor_position(
                game,
                self,
                actor_target(target, handler),
                source,
            )),
            116 => {
                let mut pool = self.allocator();
                result(qmajik_game::typeall::apply_pair_at_actor_position(
                    &mut pool,
                    game,
                    actor_target(target, handler),
                    source,
                ))
            }
            117 => qmajik_game::typeall::dispatch_item_action(
                game,
                self,
                Some(actor_target(target, handler)),
                source,
            ),
            118 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::itemcmd::hunger_progression_turn(
                    &mut pool, game, self, actor, source,
                ))
            }
            119 => qmajik_game::statview::draw_six_line_panel(self),
            120 => {
                qmajik_game::mapall::show_wall_collision_message(self);
                0
            }
            121 => {
                qmajik_game::mapall::show_closed_door_message(self);
                0
            }
            122 => {
                qmajik_game::worldsys::inspect_current_cell(
                    game,
                    self,
                    Some(item_target(target, handler)),
                );
                0
            }
            123 => {
                let item = item_target(target, handler);
                result(self.with_item_state(|state, services| {
                    qmajik_game::itemall::apply_actor_effect(state, game, services, item, source)
                }))
            }
            124 => {
                qmajik_game::mapall::show_triggered_trap_message(self);
                0
            }
            125 => result(qmajik_game::mapall::show_cursed_item_message(self)),
            126 => result(qmajik_game::statall::dispatch_acting_item_success(
                game, self, source,
            )),
            127 => {
                let item = item_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::apply_current_action_pair(state, game, services, item)
                }))
            }
            128 => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::drain_positioned_actor(
                        state, game, services, item, source,
                    )
                }))
            }
            129 => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_two_operations(state, game, services, item, source)
                }))
            }
            130 => result(qmajik_game::itemall::apply_web_to_actor(
                game,
                self,
                actor_target(target, handler),
                source,
            )),
            131 => panic!("handler 131 requires the total-effect accumulator ABI"),
            132 => result(qmajik_game::effacts::dispatch_acting_item_success_alt(
                game, self, source,
            )),
            133 => result(qmajik_game::commands::apply_entity_pending_command(
                game,
                self,
                actor_target(target, handler),
            )),
            134 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::itemcmd::clear_food_abuse(
                    &mut pool, game, self, actor,
                ))
            }
            135 => qmajik_game::typeall::apply_actor_action(
                game,
                self,
                actor_target(target, handler),
                source,
            ),
            136 => result(qmajik_game::typeall::execute_selected_action(
                game,
                self,
                actor_target(target, handler),
                Some(source),
            )),
            137 => qmajik_game::typeall::begin_actor_touch(
                game,
                self,
                actor_target(target, handler),
                source,
            ),
            138 => result(qmajik_game::typeall::apply_actor_effect_chain(
                game,
                self,
                actor_target(target, handler),
                Some(source),
            )),
            139 => result(qmajik_game::statall::report_lingering_status(
                game,
                self,
                actor_target(target, handler),
                source,
            )),
            140 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::update_actor_fleeing(state, game, services, actor, source)
                }))
            }
            _ => self.dispatch_definition_handler_top(game, handler, target, source),
        }
    }
}

impl TypeGameServices for NativeRuntime {
    #[allow(clippy::too_many_lines)]
    fn dispatch_definition_handler(
        &mut self,
        game: &mut GameState,
        handler: GameInt,
        target: ActionTarget,
        source: Id<EffectRecord>,
    ) -> GameInt {
        match handler {
            0 => 0,
            1 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_blessing(state, game, services, actor, source)
                }))
            }
            2 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_actor_curse(state, game, services, actor, source)
                }))
            }
            3 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::update_paralyzed_actor(
                        state, game, services, actor, source,
                    )
                }))
            }
            4 => panic!(
                "handler 4 uses the recovered viewport-adjustment ABI and is not a definition handler"
            ),
            5 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_definition_spell(
                        state, game, services, actor, source,
                    )
                }))
            }
            6 => result(qmajik_game::statall::process_flinch(
                game,
                self,
                actor_target(target, handler),
                source,
            )),
            7 => {
                let position = position_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::create_map_field(
                        state, game, services, source, position,
                    )
                }))
            }
            8 => {
                let item = item_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::apply_range_gated_effect(
                        state, game, services, item, source,
                    )
                }))
            }
            9 => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    qmajik_game::itemall::resolve_actor_cast(
                        state, game, services, actor, source,
                    )
                }))
            }
            10 => {
                let actor = actor_target(target, handler);
                result(self.with_command_state(|state, services| {
                    qmajik_game::commands::throw_actor_item(state, game, services, actor)
                }))
            }
            11 => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::process_target_interaction(
                        state,
                        game,
                        services,
                        actor,
                        Some(source),
                    )
                }))
            }
            12 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::navall::confused_wander_or_pursue_tick(
                    &mut pool,
                    game,
                    self,
                    actor,
                    Some(source),
                ))
            }
            13 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_fear(state, game, services, actor, source)
                }))
            }
            14 => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::create_poison_effects(
                        state, game, services, item, source,
                    )
                }))
            }
            15 => {
                let position = position_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::generate_map_field(
                        state, game, services, source, position,
                    )
                }))
            }
            16 => {
                let position = position_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::create_definition_field(
                        state, game, services, source, position,
                    )
                }))
            }
            17 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(qmajik_game::navall::apply_pool_immersion(
                    &mut pool,
                    game,
                    self,
                    actor,
                    source,
                ))
            }
            18 => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::update_actor_smoke_damage(
                        state, game, services, actor, source,
                    )
                }))
            }
            19 => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::resolve_weapon_impact(
                        state, game, services, actor, source,
                    )
                }))
            }
            20 => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::apply_noxious_gas(
                        state, game, services, actor, source,
                    )
                }))
            }
            21 => {
                let position = position_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_scaled_effect_one(
                        state, game, services, source, position,
                    )
                }))
            }
            22 => {
                let position = position_target(target, handler);
                result(self.with_stat_state(|state, _services| {
                    qmajik_game::statall::add_cell_light(state, game, source, position)
                }))
            }
            23 => {
                let position = position_target(target, handler);
                result(self.with_stat_state(|state, _services| {
                    qmajik_game::statall::subtract_cell_light(state, game, source, position)
                }))
            }
            24 => {
                let position = position_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_scaled_effect_two(
                        state, game, services, source, position,
                    )
                }))
            }
            25 => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_light(state, game, services, item, source)
                }))
            }
            26 => result(qmajik_game::statall::relocate_actor(
                game,
                self,
                actor_target(target, handler),
            )),
            27 => result(qmajik_game::statall::relocate_feature_distant(
                game,
                self,
                item_target(target, handler),
            )),
            28 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::reduce_fear(state, game, services, actor, source)
                }))
            }
            29 => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, _services| {
                    qmajik_game::statall::finish_item_poisoning(state, game, item, source)
                }))
            }
            30 => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_actor_linked_effects(
                        state, game, services, item,
                    )
                }))
            }
            31 => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::poison_item(state, game, services, item, source)
                }))
            }
            32 => result(qmajik_game::statall::create_record_effect(
                game,
                item_target(target, handler),
                source,
            )),
            33 => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::create_actor_touch_effect(
                        state, game, services, actor, source,
                    )
                }))
            }
            34 => result(qmajik_game::statall::phase_actor_away(
                game,
                self,
                actor_target(target, handler),
            )),
            35 => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    qmajik_game::itemall::resolve_strike_damage(
                        state, game, services, actor, source,
                    )
                }))
            }
            36 => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    qmajik_game::itemall::apply_definition_effect(
                        state, game, services, actor, source,
                    )
                }))
            }
            37 => result(qmajik_game::statall::possibly_escape_charm(
                game,
                self,
                actor_target(target, handler),
            )),
            38 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_poison_damage(
                        state, game, services, actor, source,
                    )
                }))
            }
            39 => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::update_actor_revival(
                        state, game, services, actor, source,
                    )
                }))
            }
            40 => {
                let item = item_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::remove_item_curse(
                        state, game, services, item, source,
                    )
                }))
            }
            41 => {
                let item = item_target(target, handler);
                result(self.with_effect_state(|state, _services| {
                    qmajik_game::effacts::create_curse_effects(state, game, item, source)
                }))
            }
            42 => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::apply_actor_impact(
                        state, game, services, actor, source,
                    )
                }))
            }
            43 => {
                let item = item_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::process_collision_effect(
                        state, game, services, item, source,
                    )
                }))
            }
            44 => {
                let item = item_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::halve_target_record(
                        state, game, services, item, source,
                    )
                }))
            }
            45 => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::apply_actor_resource_drain(
                        state, game, services, actor, source,
                    )
                }))
            }
            46 => result(qmajik_game::fightall::attach_scheduled_item_effect(
                game,
                item_target(target, handler),
                source,
            )),
            47 => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, _services| {
                    qmajik_game::fightall::apply_guarded_effect(state, game, actor, source)
                }))
            }
            48 => result(qmajik_game::fightall::update_map_display_cell(
                game,
                self,
                position_target(target, handler),
            )),
            49 => result(qmajik_game::fightall::refresh_empty_mapchar(
                game,
                self,
                position_target(target, handler),
            )),
            50 => {
                let position = position_target(target, handler);
                let perception = game.effects.get(source).magnitude;
                result(self.with_fight_state(|state, services| {
                    qmajik_game::fightall::refresh_object_cell(
                        state,
                        game,
                        services,
                        perception,
                        position,
                    )
                }))
            }
            51 => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                qmajik_game::navall::choose_retreat_direction(&mut pool, game, self, actor);
                0
            }
            52 => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    qmajik_game::effacts::tame_monster(
                        state,
                        game,
                        services,
                        Some(actor),
                        Some(source),
                    )
                }))
            }
            53 => {
                let mut pool = self.allocator();
                result(qmajik_game::itemcmd::feed_actor(
                    &mut pool,
                    game,
                    self,
                    item_target(target, handler),
                ))
            }
            54 => result(qmajik_game::itemall::reveal_hidden_hazard(
                game,
                self,
                position_target(target, handler),
            )),
            55 => result(qmajik_game::effacts::select_mode_six_and_show_text(self)),
            56 => result(qmajik_game::itemall::clear_map_hazard(
                game,
                self,
                position_target(target, handler),
            )),
            57 => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    qmajik_game::statall::apply_poison(state, game, services, actor, source)
                }))
            }
            58..=60 => {
                let position = position_target(target, handler);
                result(self.with_item_state(|state, services| {
                    qmajik_game::itemall::split_source_records(
                        state, game, services, source, position,
                    )
                }))
            }
            _ => self.dispatch_definition_handler_high(game, handler, target, source),
        }
    }

    fn draw_effect_glyph(&mut self, game: &GameState, position: Position, glyph: u8) {
        self.flash_map_glyph(game, position, glyph, self.display.effect_glyph_colour);
    }

    fn resolve_record_position(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
    ) -> Option<Position> {
        let (accepted, position) = qmajik_game::menuall::resolve_record_position(game, self, actor);
        accepted.then_some(position)
    }

    fn keyboard_key_ready(&mut self) -> bool {
        self.backend.key_ready()
    }

    fn adjust_scrolling_view(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Option<qmajik_game::model::Direction>,
        mode: GameInt,
    ) -> bool {
        let key = direction.map_or(0, |direction| match direction {
            qmajik_game::model::Direction::SouthWest => 1,
            qmajik_game::model::Direction::South => 2,
            qmajik_game::model::Direction::SouthEast => 3,
            qmajik_game::model::Direction::West => 4,
            qmajik_game::model::Direction::East => 6,
            qmajik_game::model::Direction::NorthWest => 7,
            qmajik_game::model::Direction::North => 8,
            qmajik_game::model::Direction::NorthEast => 9,
        });
        qmajik_game::gameinit::adjust_scrolling_view(
            game,
            self,
            game.actors.get(actor).position,
            key,
            mode,
        )
    }
}
