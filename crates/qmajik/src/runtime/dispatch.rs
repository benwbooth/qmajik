//! Typed replacement for the DOS effect-handler pointer table.
//!
//! The recovered executable used one unprototyped function-pointer table for
//! several distinct call shapes. Native Rust keeps the selector identities
//! but checks the semantic target before entering each translated function.

use crate::display::DisplayBackend;
use crate::model::{Actor, EffectRecord, GameInt, GameState, Id, Item, Position};
use crate::platform::KeyCode;
use crate::typeall::{ActionTarget, TypeGameServices};

use super::NativeRuntime;

/// Number of contiguous slots in the recovered definition-handler table.
const DEFINITION_HANDLER_COUNT: usize = 178;
/// Callback result used by handlers whose work is entirely side effects.
const HANDLER_NO_RESULT: GameInt = 0;
/// Key value meaning that viewport adjustment has no movement direction.
const NO_DIRECTION_KEY: KeyCode = 0;

/// Typed identity for every slot in the recovered definition-handler table.
///
/// Catalog records retain the original signed 16-bit selector because that is
/// part of their data format. Conversion at the dispatch boundary prevents a
/// selector from being mistaken for an action ID, effect kind, tag, or other
/// unrelated integer. The explicit discriminants are the historical table
/// indices and therefore must remain stable.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(i16)]
pub(crate) enum DefinitionHandler {
    // Core spell, collision, status, and field handlers.
    NoOperation = 0,
    ApplyBlessing = 1,
    ApplyActorCurse = 2,
    UpdateParalyzedActor = 3,
    ViewportAdjustmentAbi = 4,
    ApplyDefinitionSpell = 5,
    ProcessFlinch = 6,
    CreateMapField = 7,
    ApplyRangeGatedEffect = 8,
    ResolveActorCast = 9,
    ThrowActorItem = 10,
    ProcessTargetInteraction = 11,
    ConfusedWanderOrPursueTick = 12,
    ApplyFear = 13,
    CreatePoisonEffects = 14,
    GenerateMapField = 15,
    CreateDefinitionField = 16,
    ApplyPoolImmersion = 17,
    UpdateActorSmokeDamage = 18,
    ResolveWeaponImpact = 19,
    ApplyNoxiousGas = 20,
    ApplyScaledEffectOne = 21,
    AddCellLight = 22,
    SubtractCellLight = 23,
    ApplyScaledEffectTwo = 24,
    ApplyLight = 25,
    RelocateActor = 26,
    RelocateFeatureDistant = 27,
    ReduceFear = 28,
    FinishItemPoisoning = 29,
    ApplyActorLinkedEffects = 30,
    PoisonItem = 31,
    CreateRecordEffect = 32,
    CreateActorTouchEffect = 33,
    PhaseActorAway = 34,
    ResolveStrikeDamage = 35,
    ApplyDefinitionEffect = 36,
    PossiblyEscapeCharm = 37,
    ApplyPoisonDamage = 38,
    UpdateActorRevival = 39,
    RemoveItemCurse = 40,
    CreateCurseEffects = 41,
    ApplyActorImpact = 42,
    ProcessCollisionEffect = 43,
    HalveTargetRecord = 44,
    ApplyActorResourceDrain = 45,
    AttachScheduledItemEffect = 46,
    ApplyGuardedEffect = 47,
    UpdateMapDisplayCell = 48,
    RefreshEmptyMapchar = 49,
    RefreshObjectCell = 50,
    ChooseRetreatDirection = 51,
    TameMonster = 52,
    FeedActor = 53,
    RevealHiddenHazard = 54,
    SelectModeSixAndShowText = 55,
    ClearMapHazard = 56,
    ApplyPoison = 57,
    SplitSourceRecordsFirstAlias = 58,
    SplitSourceRecordsSecondAlias = 59,
    SplitSourceRecordsThirdAlias = 60,
    // AI, movement, object, and continuing-effect handlers.
    ChooseRandomAction = 61,
    TeleportActor = 62,
    ChangeFocusGlyphB = 63,
    ChangeFocusGlyphV = 64,
    ChangeFocusGlyphA = 65,
    RegenerateFocusActor = 66,
    DrainExperienceLevel = 67,
    ApplyAgeDisplacement = 68,
    SummonMonsterByName = 69,
    SpawnTimedContextEffect = 70,
    MoveSelectedObject = 71,
    DrainAuraBearer = 72,
    IdentifyItemByLevel = 73,
    DispatchActingItemFailure = 74,
    ApplyPitTrap = 75,
    ShopkeeperTrackCustomer = 76,
    ApplyConditionalDamage = 77,
    ClearBlindnessStatus = 78,
    UpdateActorJump = 79,
    ObjectConfusionEffectTick = 80,
    RemoveSpirit = 81,
    UpdateDeityPrayer = 82,
    CraftItemAttachment = 83,
    ResolveActorTheft = 84,
    WakeOnNoise = 85,
    ApplyActorBoost = 86,
    ApplyRandomFocusAction = 87,
    ApplySourceFocusAction = 88,
    CreateSensitivity = 89,
    ApplyRankGatedFocusLink = 90,
    ApplyProtection = 91,
    TriggerCellTransition = 92,
    ApplyFleeingIfVulnerable = 93,
    CurePoison = 94,
    ApplyHealingOrPain = 95,
    RefreshObjectGlyph = 96,
    AddScaledCharge = 97,
    ProcessChargedWand = 98,
    CreateItemInEmptyCell = 99,
    ApplyEffectIfTypeMatches = 100,
    // Callback adapters and interaction handlers.
    MixCarriedPotions = 101,
    ConsumeEligibleEffect = 102,
    ApplyVisibleImpact = 103,
    ApplyProbabilisticActorDamage = 104,
    UpdateActorDirectedWalk = 105,
    ApplyBoundedArea = 106,
    SpreadMapEffect = 107,
    ApplyEffectAtCompactPosition = 108,
    ApplyPairAtCompactPosition = 109,
    ExecutePositionCallbacks = 110,
    ExecuteItemCallbacks = 111,
    ApplyPositionedChain = 112,
    ExecuteCellPositionCallbacks = 113,
    DispatchKindDescriptor = 114,
    ApplyEffectAtActorPosition = 115,
    ApplyPairAtActorPosition = 116,
    DispatchItemAction = 117,
    HungerProgressionTurn = 118,
    DrawSixLinePanelFirstAlias = 119,
    ShowWallCollisionMessage = 120,
    ShowClosedDoorMessage = 121,
    InspectCurrentCell = 122,
    ApplyActorEffect = 123,
    ShowTriggeredTrapMessage = 124,
    ShowCursedItemMessage = 125,
    DispatchActingItemSuccess = 126,
    ApplyCurrentActionPair = 127,
    DrainPositionedActor = 128,
    ApplyTwoOperations = 129,
    ApplyWebToActor = 130,
    TotalEffectAccumulatorPrimary = 131,
    DispatchActingItemSuccessAlt = 132,
    ApplyEntityPendingCommand = 133,
    ClearFoodAbuse = 134,
    ApplyActorAction = 135,
    ExecuteSelectedAction = 136,
    BeginActorTouch = 137,
    ApplyActorEffectChain = 138,
    ReportLingeringStatus = 139,
    UpdateActorFleeing = 140,
    // Periodic upkeep, UI, transit, and terminal handlers.
    ApplyRandomIntoxication = 141,
    DetachAndFreeEffect = 142,
    DecayRecord = 143,
    TotalEffectAccumulatorSecondary = 144,
    TotalEffectAccumulatorTertiary = 145,
    ReportVisibleEffect = 146,
    ReleaseBoundActor = 147,
    TamedFollowerTurn = 148,
    NpcSeekWanderTick = 149,
    ClearOtherFlags = 150,
    DecayPositionRecord = 151,
    UpdateDecayingRecord = 152,
    AccumulateRecordValue = 153,
    UpdateActiveRecordValue = 154,
    DeityFavorTick = 155,
    ApplyCellSilence = 156,
    TeleportGroupAction = 157,
    DrawSixLinePanelSecondAlias = 158,
    DrawSixLinePanelThirdAlias = 159,
    ShowIfSelectedRecord = 160,
    ShowRumorEvent = 161,
    ApplyPotionToHeldItem = 162,
    TransferSelectedItem = 163,
    ApplyActionAtPosition = 164,
    UpdateActorWandering = 165,
    MoveTowardLinkedActor = 166,
    ObjectTellTimeEffect = 167,
    StartFlying = 168,
    PossiblyLand = 169,
    UpdateFocusedActor = 170,
    RestoreActorResources = 171,
    DrawSixLinePanelFourthAlias = 172,
    SpawnRandomSingleRecord = 173,
    UpdateTimedEffect = 174,
    MarkWallCell = 175,
    WarnAboutFog = 176,
    DrawSixLinePanelFifthAlias = 177,
}

impl DefinitionHandler {
    /// Convert the typed selector back to the catalog-compatible 16-bit ID.
    pub(crate) const fn id(self) -> GameInt {
        self as GameInt
    }
}

impl TryFrom<GameInt> for DefinitionHandler {
    type Error = GameInt;

    fn try_from(value: GameInt) -> Result<Self, Self::Error> {
        // Every discriminant from zero through 177 exists exactly once. The
        // ordered array makes that contiguous-table invariant explicit without
        // an unsafe integer-to-enum conversion or a second list of raw IDs.
        const ALL: [DefinitionHandler; DEFINITION_HANDLER_COUNT] = [
            DefinitionHandler::NoOperation,
            DefinitionHandler::ApplyBlessing,
            DefinitionHandler::ApplyActorCurse,
            DefinitionHandler::UpdateParalyzedActor,
            DefinitionHandler::ViewportAdjustmentAbi,
            DefinitionHandler::ApplyDefinitionSpell,
            DefinitionHandler::ProcessFlinch,
            DefinitionHandler::CreateMapField,
            DefinitionHandler::ApplyRangeGatedEffect,
            DefinitionHandler::ResolveActorCast,
            DefinitionHandler::ThrowActorItem,
            DefinitionHandler::ProcessTargetInteraction,
            DefinitionHandler::ConfusedWanderOrPursueTick,
            DefinitionHandler::ApplyFear,
            DefinitionHandler::CreatePoisonEffects,
            DefinitionHandler::GenerateMapField,
            DefinitionHandler::CreateDefinitionField,
            DefinitionHandler::ApplyPoolImmersion,
            DefinitionHandler::UpdateActorSmokeDamage,
            DefinitionHandler::ResolveWeaponImpact,
            DefinitionHandler::ApplyNoxiousGas,
            DefinitionHandler::ApplyScaledEffectOne,
            DefinitionHandler::AddCellLight,
            DefinitionHandler::SubtractCellLight,
            DefinitionHandler::ApplyScaledEffectTwo,
            DefinitionHandler::ApplyLight,
            DefinitionHandler::RelocateActor,
            DefinitionHandler::RelocateFeatureDistant,
            DefinitionHandler::ReduceFear,
            DefinitionHandler::FinishItemPoisoning,
            DefinitionHandler::ApplyActorLinkedEffects,
            DefinitionHandler::PoisonItem,
            DefinitionHandler::CreateRecordEffect,
            DefinitionHandler::CreateActorTouchEffect,
            DefinitionHandler::PhaseActorAway,
            DefinitionHandler::ResolveStrikeDamage,
            DefinitionHandler::ApplyDefinitionEffect,
            DefinitionHandler::PossiblyEscapeCharm,
            DefinitionHandler::ApplyPoisonDamage,
            DefinitionHandler::UpdateActorRevival,
            DefinitionHandler::RemoveItemCurse,
            DefinitionHandler::CreateCurseEffects,
            DefinitionHandler::ApplyActorImpact,
            DefinitionHandler::ProcessCollisionEffect,
            DefinitionHandler::HalveTargetRecord,
            DefinitionHandler::ApplyActorResourceDrain,
            DefinitionHandler::AttachScheduledItemEffect,
            DefinitionHandler::ApplyGuardedEffect,
            DefinitionHandler::UpdateMapDisplayCell,
            DefinitionHandler::RefreshEmptyMapchar,
            DefinitionHandler::RefreshObjectCell,
            DefinitionHandler::ChooseRetreatDirection,
            DefinitionHandler::TameMonster,
            DefinitionHandler::FeedActor,
            DefinitionHandler::RevealHiddenHazard,
            DefinitionHandler::SelectModeSixAndShowText,
            DefinitionHandler::ClearMapHazard,
            DefinitionHandler::ApplyPoison,
            DefinitionHandler::SplitSourceRecordsFirstAlias,
            DefinitionHandler::SplitSourceRecordsSecondAlias,
            DefinitionHandler::SplitSourceRecordsThirdAlias,
            DefinitionHandler::ChooseRandomAction,
            DefinitionHandler::TeleportActor,
            DefinitionHandler::ChangeFocusGlyphB,
            DefinitionHandler::ChangeFocusGlyphV,
            DefinitionHandler::ChangeFocusGlyphA,
            DefinitionHandler::RegenerateFocusActor,
            DefinitionHandler::DrainExperienceLevel,
            DefinitionHandler::ApplyAgeDisplacement,
            DefinitionHandler::SummonMonsterByName,
            DefinitionHandler::SpawnTimedContextEffect,
            DefinitionHandler::MoveSelectedObject,
            DefinitionHandler::DrainAuraBearer,
            DefinitionHandler::IdentifyItemByLevel,
            DefinitionHandler::DispatchActingItemFailure,
            DefinitionHandler::ApplyPitTrap,
            DefinitionHandler::ShopkeeperTrackCustomer,
            DefinitionHandler::ApplyConditionalDamage,
            DefinitionHandler::ClearBlindnessStatus,
            DefinitionHandler::UpdateActorJump,
            DefinitionHandler::ObjectConfusionEffectTick,
            DefinitionHandler::RemoveSpirit,
            DefinitionHandler::UpdateDeityPrayer,
            DefinitionHandler::CraftItemAttachment,
            DefinitionHandler::ResolveActorTheft,
            DefinitionHandler::WakeOnNoise,
            DefinitionHandler::ApplyActorBoost,
            DefinitionHandler::ApplyRandomFocusAction,
            DefinitionHandler::ApplySourceFocusAction,
            DefinitionHandler::CreateSensitivity,
            DefinitionHandler::ApplyRankGatedFocusLink,
            DefinitionHandler::ApplyProtection,
            DefinitionHandler::TriggerCellTransition,
            DefinitionHandler::ApplyFleeingIfVulnerable,
            DefinitionHandler::CurePoison,
            DefinitionHandler::ApplyHealingOrPain,
            DefinitionHandler::RefreshObjectGlyph,
            DefinitionHandler::AddScaledCharge,
            DefinitionHandler::ProcessChargedWand,
            DefinitionHandler::CreateItemInEmptyCell,
            DefinitionHandler::ApplyEffectIfTypeMatches,
            DefinitionHandler::MixCarriedPotions,
            DefinitionHandler::ConsumeEligibleEffect,
            DefinitionHandler::ApplyVisibleImpact,
            DefinitionHandler::ApplyProbabilisticActorDamage,
            DefinitionHandler::UpdateActorDirectedWalk,
            DefinitionHandler::ApplyBoundedArea,
            DefinitionHandler::SpreadMapEffect,
            DefinitionHandler::ApplyEffectAtCompactPosition,
            DefinitionHandler::ApplyPairAtCompactPosition,
            DefinitionHandler::ExecutePositionCallbacks,
            DefinitionHandler::ExecuteItemCallbacks,
            DefinitionHandler::ApplyPositionedChain,
            DefinitionHandler::ExecuteCellPositionCallbacks,
            DefinitionHandler::DispatchKindDescriptor,
            DefinitionHandler::ApplyEffectAtActorPosition,
            DefinitionHandler::ApplyPairAtActorPosition,
            DefinitionHandler::DispatchItemAction,
            DefinitionHandler::HungerProgressionTurn,
            DefinitionHandler::DrawSixLinePanelFirstAlias,
            DefinitionHandler::ShowWallCollisionMessage,
            DefinitionHandler::ShowClosedDoorMessage,
            DefinitionHandler::InspectCurrentCell,
            DefinitionHandler::ApplyActorEffect,
            DefinitionHandler::ShowTriggeredTrapMessage,
            DefinitionHandler::ShowCursedItemMessage,
            DefinitionHandler::DispatchActingItemSuccess,
            DefinitionHandler::ApplyCurrentActionPair,
            DefinitionHandler::DrainPositionedActor,
            DefinitionHandler::ApplyTwoOperations,
            DefinitionHandler::ApplyWebToActor,
            DefinitionHandler::TotalEffectAccumulatorPrimary,
            DefinitionHandler::DispatchActingItemSuccessAlt,
            DefinitionHandler::ApplyEntityPendingCommand,
            DefinitionHandler::ClearFoodAbuse,
            DefinitionHandler::ApplyActorAction,
            DefinitionHandler::ExecuteSelectedAction,
            DefinitionHandler::BeginActorTouch,
            DefinitionHandler::ApplyActorEffectChain,
            DefinitionHandler::ReportLingeringStatus,
            DefinitionHandler::UpdateActorFleeing,
            DefinitionHandler::ApplyRandomIntoxication,
            DefinitionHandler::DetachAndFreeEffect,
            DefinitionHandler::DecayRecord,
            DefinitionHandler::TotalEffectAccumulatorSecondary,
            DefinitionHandler::TotalEffectAccumulatorTertiary,
            DefinitionHandler::ReportVisibleEffect,
            DefinitionHandler::ReleaseBoundActor,
            DefinitionHandler::TamedFollowerTurn,
            DefinitionHandler::NpcSeekWanderTick,
            DefinitionHandler::ClearOtherFlags,
            DefinitionHandler::DecayPositionRecord,
            DefinitionHandler::UpdateDecayingRecord,
            DefinitionHandler::AccumulateRecordValue,
            DefinitionHandler::UpdateActiveRecordValue,
            DefinitionHandler::DeityFavorTick,
            DefinitionHandler::ApplyCellSilence,
            DefinitionHandler::TeleportGroupAction,
            DefinitionHandler::DrawSixLinePanelSecondAlias,
            DefinitionHandler::DrawSixLinePanelThirdAlias,
            DefinitionHandler::ShowIfSelectedRecord,
            DefinitionHandler::ShowRumorEvent,
            DefinitionHandler::ApplyPotionToHeldItem,
            DefinitionHandler::TransferSelectedItem,
            DefinitionHandler::ApplyActionAtPosition,
            DefinitionHandler::UpdateActorWandering,
            DefinitionHandler::MoveTowardLinkedActor,
            DefinitionHandler::ObjectTellTimeEffect,
            DefinitionHandler::StartFlying,
            DefinitionHandler::PossiblyLand,
            DefinitionHandler::UpdateFocusedActor,
            DefinitionHandler::RestoreActorResources,
            DefinitionHandler::DrawSixLinePanelFourthAlias,
            DefinitionHandler::SpawnRandomSingleRecord,
            DefinitionHandler::UpdateTimedEffect,
            DefinitionHandler::MarkWallCell,
            DefinitionHandler::WarnAboutFog,
            DefinitionHandler::DrawSixLinePanelFifthAlias,
        ];
        usize::try_from(value)
            .ok()
            .and_then(|index| ALL.get(index).copied())
            .ok_or(value)
    }
}

fn actor_target(target: ActionTarget, handler: DefinitionHandler) -> Id<Actor> {
    match target {
        ActionTarget::Actor(actor) => actor,
        other => panic!(
            "handler {} requires an actor target, received {other:?}",
            handler.id()
        ),
    }
}

fn item_target(target: ActionTarget, handler: DefinitionHandler) -> Id<Item> {
    match target {
        ActionTarget::Item(item) => item,
        other => panic!(
            "handler {} requires an item target, received {other:?}",
            handler.id()
        ),
    }
}

fn position_target(target: ActionTarget, handler: DefinitionHandler) -> Position {
    match target {
        ActionTarget::Position(position) => position,
        other => panic!(
            "handler {} requires a position target, received {other:?}",
            handler.id()
        ),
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
        handler: DefinitionHandler,
        target: ActionTarget,
        source: Id<EffectRecord>,
    ) -> GameInt {
        match handler {
            DefinitionHandler::ChooseRandomAction => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(crate::navall::choose_random_action(
                    &mut pool,
                    game,
                    self,
                    actor,
                    Some(source),
                ))
            }
            DefinitionHandler::TeleportActor => result(crate::effacts::teleport_actor(
                game,
                self,
                actor_target(target, handler),
            )),
            DefinitionHandler::ChangeFocusGlyphB => {
                result(self.with_effect_state(|state, services| {
                    crate::effacts::change_focus_glyph_b(state, game, services)
                }))
            }
            DefinitionHandler::ChangeFocusGlyphV => {
                result(self.with_effect_state(|state, services| {
                    crate::effacts::change_focus_glyph_v(state, game, services)
                }))
            }
            DefinitionHandler::ChangeFocusGlyphA => {
                result(self.with_effect_state(|state, services| {
                    crate::effacts::change_focus_glyph_a(state, game, services)
                }))
            }
            DefinitionHandler::RegenerateFocusActor => {
                result(crate::statall::regenerate_focus_actor(game, self))
            }
            DefinitionHandler::DrainExperienceLevel => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::drain_experience_level(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::ApplyAgeDisplacement => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::apply_age_displacement(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::SummonMonsterByName => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::summon_monster_by_name(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::SpawnTimedContextEffect => {
                let item = item_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::spawn_timed_context_effect(state, game, services, item)
                }))
            }
            DefinitionHandler::MoveSelectedObject => {
                result(self.with_fight_state(|state, services| {
                    crate::fightall::move_selected_object(state, game, services)
                }))
            }
            DefinitionHandler::DrainAuraBearer => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::drain_aura_bearer(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::IdentifyItemByLevel => {
                result(crate::itemall::identify_item_by_level(
                    game,
                    self,
                    item_target(target, handler),
                    source,
                ))
            }
            DefinitionHandler::DispatchActingItemFailure => result(
                crate::itemall::dispatch_acting_item_failure(game, self, source),
            ),
            DefinitionHandler::ApplyPitTrap => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    crate::itemall::apply_pit_trap(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::ShopkeeperTrackCustomer => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(crate::navall::shopkeeper_track_customer(
                    &mut pool, game, self, actor,
                ))
            }
            DefinitionHandler::ApplyConditionalDamage => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::apply_conditional_damage(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::ClearBlindnessStatus => result(
                crate::effacts::clear_blindness_status(game, self, actor_target(target, handler)),
            ),
            DefinitionHandler::UpdateActorJump => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(crate::navall::update_actor_jump(
                    &mut pool, game, self, actor,
                ))
            }
            DefinitionHandler::ObjectConfusionEffectTick => {
                result(crate::statall::object_confusion_effect_tick(
                    game,
                    self,
                    actor_target(target, handler),
                ))
            }
            DefinitionHandler::RemoveSpirit => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::remove_spirit(state, game, services, actor)
                }))
            }
            DefinitionHandler::UpdateDeityPrayer => {
                let actor = actor_target(target, handler);
                result(self.with_deity_state(|deities, services| {
                    crate::deitysys::update_deity_prayer(game, deities, actor, services)
                }))
            }
            DefinitionHandler::CraftItemAttachment => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    crate::itemall::craft_item_attachment(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::ResolveActorTheft => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(crate::navall::resolve_actor_theft(
                    &mut pool, game, self, actor,
                ))
            }
            DefinitionHandler::WakeOnNoise => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(crate::navall::wake_on_noise(&mut pool, game, self, actor))
            }
            DefinitionHandler::ApplyActorBoost => {
                let item = item_target(target, handler);
                result(self.with_item_state(|state, services| {
                    crate::itemall::apply_actor_boost(state, game, services, item, source)
                }))
            }
            DefinitionHandler::ApplyRandomFocusAction => {
                let mut pool = self.allocator();
                result(crate::actorsys::apply_random_focus_action(
                    &mut pool, game, self, source,
                ))
            }
            DefinitionHandler::ApplySourceFocusAction => {
                let position = position_target(target, handler);
                let mut pool = self.allocator();
                result(crate::actorsys::apply_source_focus_action(
                    &mut pool, game, self, source, position,
                ))
            }
            DefinitionHandler::CreateSensitivity => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::create_sensitivity(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::ApplyRankGatedFocusLink => {
                result(crate::statall::apply_rank_gated_focus_link(
                    game,
                    self,
                    Some(actor_target(target, handler)),
                    source,
                ))
            }
            DefinitionHandler::ApplyProtection => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_protection(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::TriggerCellTransition => {
                result(crate::itemall::trigger_cell_transition(
                    game,
                    self,
                    position_target(target, handler),
                ))
            }
            DefinitionHandler::ApplyFleeingIfVulnerable => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_fleeing_if_vulnerable(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::CurePoison => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::cure_poison(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::ApplyHealingOrPain => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_healing_or_pain(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::RefreshObjectGlyph => result(crate::fightall::refresh_object_glyph(
                game,
                self,
                position_target(target, handler),
            )),
            DefinitionHandler::AddScaledCharge => result(crate::itemall::add_scaled_charge(
                game,
                self,
                actor_target(target, handler),
                source,
            )),
            DefinitionHandler::ProcessChargedWand => result(crate::itemall::process_charged_wand(
                game,
                self,
                item_target(target, handler),
                source,
            )),
            DefinitionHandler::CreateItemInEmptyCell => {
                result(crate::itemall::create_item_in_empty_cell(
                    game,
                    self,
                    source,
                    position_target(target, handler),
                ))
            }
            DefinitionHandler::ApplyEffectIfTypeMatches => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::apply_effect_if_type_matches(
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
        handler: DefinitionHandler,
        target: ActionTarget,
        source: Id<EffectRecord>,
    ) -> GameInt {
        match handler {
            DefinitionHandler::ApplyRandomIntoxication => {
                result(crate::statall::apply_random_intoxication(
                    game,
                    self,
                    actor_target(target, handler),
                ))
            }
            DefinitionHandler::DetachAndFreeEffect => {
                let actor = actor_target(target, handler);
                result(self.with_game_init_state(|state, services| {
                    crate::gameinit::detach_and_free_effect(
                        state,
                        game,
                        services,
                        actor,
                        Some(source),
                    )
                }))
            }
            DefinitionHandler::DecayRecord => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, _services| {
                    crate::statall::decay_record(state, game, item, source)
                }))
            }
            DefinitionHandler::TotalEffectAccumulatorSecondary
            | DefinitionHandler::TotalEffectAccumulatorTertiary => panic!(
                "handler {} requires the total-effect accumulator ABI",
                handler.id()
            ),
            DefinitionHandler::ReportVisibleEffect => {
                result(crate::statall::report_visible_effect(
                    game,
                    self,
                    Some(item_target(target, handler)),
                    source,
                ))
            }
            DefinitionHandler::ReleaseBoundActor => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::release_bound_actor(state, game, services, actor, Some(source))
                }))
            }
            DefinitionHandler::TamedFollowerTurn => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::tamed_follower_turn(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::NpcSeekWanderTick => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::npc_seek_wander_tick(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::ClearOtherFlags => result(crate::itemall::clear_other_flags(
                game,
                actor_target(target, handler),
                game.effects.get(source).magnitude as u8,
            )),
            DefinitionHandler::DecayPositionRecord => {
                result(self.with_fight_state(|state, services| {
                    crate::fightall::decay_position_record(state, game, services, source)
                }))
            }
            DefinitionHandler::UpdateDecayingRecord => {
                result(self.with_fight_state(|state, services| {
                    crate::fightall::update_decaying_record(state, game, services, source)
                }))
            }
            DefinitionHandler::AccumulateRecordValue => result(
                crate::itemall::accumulate_record_value(game, self, actor_target(target, handler)),
            ),
            DefinitionHandler::UpdateActiveRecordValue => {
                result(crate::itemall::update_active_record_value(
                    game,
                    self,
                    actor_target(target, handler),
                ))
            }
            DefinitionHandler::DeityFavorTick => {
                self.with_deity_state(|deities, services| {
                    crate::deitysys::deity_favor_tick(game, deities, services);
                });
                HANDLER_NO_RESULT
            }
            DefinitionHandler::ApplyCellSilence => {
                let position = position_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_cell_silence(state, game, services, source, position)
                }))
            }
            DefinitionHandler::TeleportGroupAction => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::teleport_group_action(state, game, services, actor)
                }))
            }
            DefinitionHandler::DrawSixLinePanelSecondAlias
            | DefinitionHandler::DrawSixLinePanelThirdAlias => {
                crate::statview::draw_six_line_panel(self)
            }
            DefinitionHandler::ShowIfSelectedRecord => {
                result(crate::effacts::show_if_selected_record(game, self))
            }
            DefinitionHandler::ShowRumorEvent => {
                crate::statview::show_rumor_event(game, self, actor_target(target, handler));
                HANDLER_NO_RESULT
            }
            DefinitionHandler::ApplyPotionToHeldItem => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    crate::itemall::apply_potion_to_held_item(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::TransferSelectedItem => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    crate::itemall::transfer_selected_item(state, game, services, actor)
                }))
            }
            DefinitionHandler::ApplyActionAtPosition => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_action_at_position(state, game, services, item, source)
                }))
            }
            DefinitionHandler::UpdateActorWandering => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(crate::itemcmd::update_actor_wandering(
                    &mut pool, game, self, actor, source,
                ))
            }
            DefinitionHandler::MoveTowardLinkedActor => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(crate::itemcmd::move_toward_linked_actor(
                    &mut pool, game, self, actor, source,
                ))
            }
            DefinitionHandler::ObjectTellTimeEffect => {
                crate::deitysys::object_tell_time_effect(game, self);
                HANDLER_NO_RESULT
            }
            DefinitionHandler::StartFlying => result(crate::navall::start_flying(
                game,
                self,
                actor_target(target, handler),
            )),
            DefinitionHandler::PossiblyLand => result(crate::navall::possibly_land(
                game,
                self,
                actor_target(target, handler),
            )),
            DefinitionHandler::UpdateFocusedActor => {
                let position = position_target(target, handler);
                let mut pool = self.allocator();
                result(crate::actorsys::update_focused_actor(
                    &mut pool, game, self, source, position,
                ))
            }
            DefinitionHandler::RestoreActorResources => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::restore_actor_resources(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::DrawSixLinePanelFourthAlias => {
                crate::statview::draw_six_line_panel(self)
            }
            DefinitionHandler::SpawnRandomSingleRecord => {
                result(self.with_item_state(|state, services| {
                    crate::itemall::spawn_random_single_record(state, game, services)
                }))
            }
            DefinitionHandler::UpdateTimedEffect => {
                let actor = actor_target(target, handler);
                let amount = game.effects.get(source).magnitude;
                result(self.with_item_state(|state, services| {
                    crate::itemall::update_timed_effect(
                        state, game, services, actor, source, amount,
                    )
                }))
            }
            DefinitionHandler::MarkWallCell => result(crate::itemall::mark_wall_cell(
                game,
                self,
                position_target(target, handler),
            )),
            DefinitionHandler::WarnAboutFog => result(crate::itemall::warn_about_fog(
                game,
                self,
                actor_target(target, handler),
                source,
            )),
            DefinitionHandler::DrawSixLinePanelFifthAlias => {
                crate::statview::draw_six_line_panel(self)
            }
            unexpected => panic!(
                "handler {} reached the wrong dispatch partition",
                unexpected.id()
            ),
        }
    }
}

impl NativeRuntime {
    #[allow(clippy::too_many_lines)]
    fn dispatch_definition_handler_upper(
        &mut self,
        game: &mut GameState,
        handler: DefinitionHandler,
        target: ActionTarget,
        source: Id<EffectRecord>,
    ) -> GameInt {
        match handler {
            DefinitionHandler::MixCarriedPotions => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::mix_carried_potions(state, game, services, actor)
                }))
            }
            DefinitionHandler::ConsumeEligibleEffect => {
                let item = item_target(target, handler);
                result(self.with_item_state(|state, services| {
                    crate::itemall::consume_eligible_effect(state, game, services, item, source)
                }))
            }
            DefinitionHandler::ApplyVisibleImpact => {
                let item = item_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::apply_visible_impact(state, game, services, item, source)
                }))
            }
            DefinitionHandler::ApplyProbabilisticActorDamage => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::apply_probabilistic_actor_damage(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::UpdateActorDirectedWalk => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(crate::typeall::update_actor_directed_walk(
                    &mut pool, game, self, actor, source,
                ))
            }
            DefinitionHandler::ApplyBoundedArea => {
                let position = position_target(target, handler);
                let radius = game.effects.get(source).magnitude;
                crate::typeall::apply_bounded_area(game, self, source, radius, position);
                HANDLER_NO_RESULT
            }
            DefinitionHandler::SpreadMapEffect => {
                let position = position_target(target, handler);
                let mut pool = self.allocator();
                crate::typeall::spread_map_effect(&mut pool, game, source, position);
                HANDLER_NO_RESULT
            }
            DefinitionHandler::ApplyEffectAtCompactPosition => {
                crate::typeall::apply_effect_at_compact_position(
                    game,
                    self,
                    item_target(target, handler),
                    source,
                );
                HANDLER_NO_RESULT
            }
            DefinitionHandler::ApplyPairAtCompactPosition => {
                let mut pool = self.allocator();
                crate::typeall::apply_pair_at_compact_position(
                    &mut pool,
                    game,
                    item_target(target, handler),
                    source,
                );
                HANDLER_NO_RESULT
            }
            DefinitionHandler::ExecutePositionCallbacks => {
                crate::typeall::execute_position_callbacks(
                    game,
                    self,
                    item_target(target, handler),
                    source,
                )
            }
            DefinitionHandler::ExecuteItemCallbacks => crate::typeall::execute_item_callbacks(
                game,
                self,
                actor_target(target, handler),
                source,
            ),
            DefinitionHandler::ApplyPositionedChain => {
                crate::typeall::apply_positioned_chain(
                    game,
                    self,
                    item_target(target, handler),
                    Some(source),
                );
                HANDLER_NO_RESULT
            }
            DefinitionHandler::ExecuteCellPositionCallbacks => {
                crate::typeall::execute_cell_position_callbacks(
                    game,
                    self,
                    position_target(target, handler),
                    source,
                )
            }
            DefinitionHandler::DispatchKindDescriptor => {
                result(crate::typeall::dispatch_kind_descriptor(game, self, source))
            }
            DefinitionHandler::ApplyEffectAtActorPosition => {
                result(crate::typeall::apply_effect_at_actor_position(
                    game,
                    self,
                    actor_target(target, handler),
                    source,
                ))
            }
            DefinitionHandler::ApplyPairAtActorPosition => {
                let mut pool = self.allocator();
                result(crate::typeall::apply_pair_at_actor_position(
                    &mut pool,
                    game,
                    actor_target(target, handler),
                    source,
                ))
            }
            DefinitionHandler::DispatchItemAction => crate::typeall::dispatch_item_action(
                game,
                self,
                Some(actor_target(target, handler)),
                source,
            ),
            DefinitionHandler::HungerProgressionTurn => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(crate::itemcmd::hunger_progression_turn(
                    &mut pool, game, self, actor, source,
                ))
            }
            DefinitionHandler::DrawSixLinePanelFirstAlias => {
                crate::statview::draw_six_line_panel(self)
            }
            DefinitionHandler::ShowWallCollisionMessage => {
                crate::mapall::show_wall_collision_message(self);
                HANDLER_NO_RESULT
            }
            DefinitionHandler::ShowClosedDoorMessage => {
                crate::mapall::show_closed_door_message(self);
                HANDLER_NO_RESULT
            }
            DefinitionHandler::InspectCurrentCell => {
                crate::worldsys::inspect_current_cell(
                    game,
                    self,
                    Some(item_target(target, handler)),
                );
                HANDLER_NO_RESULT
            }
            DefinitionHandler::ApplyActorEffect => {
                let item = item_target(target, handler);
                result(self.with_item_state(|state, services| {
                    crate::itemall::apply_actor_effect(state, game, services, item, source)
                }))
            }
            DefinitionHandler::ShowTriggeredTrapMessage => {
                crate::mapall::show_triggered_trap_message(self);
                HANDLER_NO_RESULT
            }
            DefinitionHandler::ShowCursedItemMessage => {
                result(crate::mapall::show_cursed_item_message(self))
            }
            DefinitionHandler::DispatchActingItemSuccess => result(
                crate::statall::dispatch_acting_item_success(game, self, source),
            ),
            DefinitionHandler::ApplyCurrentActionPair => {
                let item = item_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::apply_current_action_pair(state, game, services, item)
                }))
            }
            DefinitionHandler::DrainPositionedActor => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::drain_positioned_actor(state, game, services, item, source)
                }))
            }
            DefinitionHandler::ApplyTwoOperations => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_two_operations(state, game, services, item, source)
                }))
            }
            DefinitionHandler::ApplyWebToActor => result(crate::itemall::apply_web_to_actor(
                game,
                self,
                actor_target(target, handler),
                source,
            )),
            DefinitionHandler::TotalEffectAccumulatorPrimary => panic!(
                "handler {} requires the total-effect accumulator ABI",
                handler.id()
            ),
            DefinitionHandler::DispatchActingItemSuccessAlt => result(
                crate::effacts::dispatch_acting_item_success_alt(game, self, source),
            ),
            DefinitionHandler::ApplyEntityPendingCommand => {
                result(crate::commands::apply_entity_pending_command(
                    game,
                    self,
                    actor_target(target, handler),
                ))
            }
            DefinitionHandler::ClearFoodAbuse => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(crate::itemcmd::clear_food_abuse(
                    &mut pool, game, self, actor,
                ))
            }
            DefinitionHandler::ApplyActorAction => crate::typeall::apply_actor_action(
                game,
                self,
                actor_target(target, handler),
                source,
            ),
            DefinitionHandler::ExecuteSelectedAction => {
                result(crate::typeall::execute_selected_action(
                    game,
                    self,
                    actor_target(target, handler),
                    Some(source),
                ))
            }
            DefinitionHandler::BeginActorTouch => {
                crate::typeall::begin_actor_touch(game, self, actor_target(target, handler), source)
            }
            DefinitionHandler::ApplyActorEffectChain => {
                result(crate::typeall::apply_actor_effect_chain(
                    game,
                    self,
                    actor_target(target, handler),
                    Some(source),
                ))
            }
            DefinitionHandler::ReportLingeringStatus => {
                result(crate::statall::report_lingering_status(
                    game,
                    self,
                    actor_target(target, handler),
                    source,
                ))
            }
            DefinitionHandler::UpdateActorFleeing => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::update_actor_fleeing(state, game, services, actor, source)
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
        let handler = DefinitionHandler::try_from(handler).unwrap_or_else(|unknown| {
            panic!("unknown recovered effect handler selector {unknown}")
        });
        match handler {
            DefinitionHandler::NoOperation => HANDLER_NO_RESULT,
            DefinitionHandler::ApplyBlessing => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_blessing(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::ApplyActorCurse => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_actor_curse(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::UpdateParalyzedActor => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::update_paralyzed_actor(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::ViewportAdjustmentAbi => panic!(
                "handler {} uses the recovered viewport-adjustment ABI and is not a definition handler",
                handler.id()
            ),
            DefinitionHandler::ApplyDefinitionSpell => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_definition_spell(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::ProcessFlinch => result(crate::statall::process_flinch(
                game,
                self,
                actor_target(target, handler),
                source,
            )),
            DefinitionHandler::CreateMapField => {
                let position = position_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::create_map_field(
                        state, game, services, source, position,
                    )
                }))
            }
            DefinitionHandler::ApplyRangeGatedEffect => {
                let item = item_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::apply_range_gated_effect(
                        state, game, services, item, source,
                    )
                }))
            }
            DefinitionHandler::ResolveActorCast => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    crate::itemall::resolve_actor_cast(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::ThrowActorItem => {
                let actor = actor_target(target, handler);
                result(self.with_command_state(|state, services| {
                    crate::commands::throw_actor_item(state, game, services, actor)
                }))
            }
            DefinitionHandler::ProcessTargetInteraction => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::process_target_interaction(
                        state,
                        game,
                        services,
                        actor,
                        Some(source),
                    )
                }))
            }
            DefinitionHandler::ConfusedWanderOrPursueTick => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(crate::navall::confused_wander_or_pursue_tick(
                    &mut pool,
                    game,
                    self,
                    actor,
                    Some(source),
                ))
            }
            DefinitionHandler::ApplyFear => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_fear(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::CreatePoisonEffects => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::create_poison_effects(
                        state, game, services, item, source,
                    )
                }))
            }
            DefinitionHandler::GenerateMapField => {
                let position = position_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::generate_map_field(
                        state, game, services, source, position,
                    )
                }))
            }
            DefinitionHandler::CreateDefinitionField => {
                let position = position_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::create_definition_field(
                        state, game, services, source, position,
                    )
                }))
            }
            DefinitionHandler::ApplyPoolImmersion => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                result(crate::navall::apply_pool_immersion(
                    &mut pool,
                    game,
                    self,
                    actor,
                    source,
                ))
            }
            DefinitionHandler::UpdateActorSmokeDamage => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::update_actor_smoke_damage(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::ResolveWeaponImpact => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::resolve_weapon_impact(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::ApplyNoxiousGas => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::apply_noxious_gas(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::ApplyScaledEffectOne => {
                let position = position_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_scaled_effect_one(
                        state, game, services, source, position,
                    )
                }))
            }
            DefinitionHandler::AddCellLight => {
                let position = position_target(target, handler);
                result(self.with_stat_state(|state, _services| {
                    crate::statall::add_cell_light(state, game, source, position)
                }))
            }
            DefinitionHandler::SubtractCellLight => {
                let position = position_target(target, handler);
                result(self.with_stat_state(|state, _services| {
                    crate::statall::subtract_cell_light(state, game, source, position)
                }))
            }
            DefinitionHandler::ApplyScaledEffectTwo => {
                let position = position_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_scaled_effect_two(
                        state, game, services, source, position,
                    )
                }))
            }
            DefinitionHandler::ApplyLight => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_light(state, game, services, item, source)
                }))
            }
            DefinitionHandler::RelocateActor => result(crate::statall::relocate_actor(
                game,
                self,
                actor_target(target, handler),
            )),
            DefinitionHandler::RelocateFeatureDistant => result(crate::statall::relocate_feature_distant(
                game,
                self,
                item_target(target, handler),
            )),
            DefinitionHandler::ReduceFear => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::reduce_fear(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::FinishItemPoisoning => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, _services| {
                    crate::statall::finish_item_poisoning(state, game, item, source)
                }))
            }
            DefinitionHandler::ApplyActorLinkedEffects => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_actor_linked_effects(
                        state, game, services, item,
                    )
                }))
            }
            DefinitionHandler::PoisonItem => {
                let item = item_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::poison_item(state, game, services, item, source)
                }))
            }
            DefinitionHandler::CreateRecordEffect => result(crate::statall::create_record_effect(
                game,
                item_target(target, handler),
                source,
            )),
            DefinitionHandler::CreateActorTouchEffect => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::create_actor_touch_effect(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::PhaseActorAway => result(crate::statall::phase_actor_away(
                game,
                self,
                actor_target(target, handler),
            )),
            DefinitionHandler::ResolveStrikeDamage => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    crate::itemall::resolve_strike_damage(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::ApplyDefinitionEffect => {
                let actor = actor_target(target, handler);
                result(self.with_item_state(|state, services| {
                    crate::itemall::apply_definition_effect(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::PossiblyEscapeCharm => result(crate::statall::possibly_escape_charm(
                game,
                self,
                actor_target(target, handler),
            )),
            DefinitionHandler::ApplyPoisonDamage => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_poison_damage(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::UpdateActorRevival => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::update_actor_revival(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::RemoveItemCurse => {
                let item = item_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::remove_item_curse(
                        state, game, services, item, source,
                    )
                }))
            }
            DefinitionHandler::CreateCurseEffects => {
                let item = item_target(target, handler);
                result(self.with_effect_state(|state, _services| {
                    crate::effacts::create_curse_effects(state, game, item, source)
                }))
            }
            DefinitionHandler::ApplyActorImpact => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::apply_actor_impact(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::ProcessCollisionEffect => {
                let item = item_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::process_collision_effect(
                        state, game, services, item, source,
                    )
                }))
            }
            DefinitionHandler::HalveTargetRecord => {
                let item = item_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::halve_target_record(
                        state, game, services, item, source,
                    )
                }))
            }
            DefinitionHandler::ApplyActorResourceDrain => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, services| {
                    crate::fightall::apply_actor_resource_drain(
                        state, game, services, actor, source,
                    )
                }))
            }
            DefinitionHandler::AttachScheduledItemEffect => result(crate::fightall::attach_scheduled_item_effect(
                game,
                item_target(target, handler),
                source,
            )),
            DefinitionHandler::ApplyGuardedEffect => {
                let actor = actor_target(target, handler);
                result(self.with_fight_state(|state, _services| {
                    crate::fightall::apply_guarded_effect(state, game, actor, source)
                }))
            }
            DefinitionHandler::UpdateMapDisplayCell => result(crate::fightall::update_map_display_cell(
                game,
                self,
                position_target(target, handler),
            )),
            DefinitionHandler::RefreshEmptyMapchar => result(crate::fightall::refresh_empty_mapchar(
                game,
                self,
                position_target(target, handler),
            )),
            DefinitionHandler::RefreshObjectCell => {
                let position = position_target(target, handler);
                let perception = game.effects.get(source).magnitude;
                result(self.with_fight_state(|state, services| {
                    crate::fightall::refresh_object_cell(
                        state,
                        game,
                        services,
                        perception,
                        position,
                    )
                }))
            }
            DefinitionHandler::ChooseRetreatDirection => {
                let actor = actor_target(target, handler);
                let mut pool = self.allocator();
                crate::navall::choose_retreat_direction(&mut pool, game, self, actor);
                HANDLER_NO_RESULT
            }
            DefinitionHandler::TameMonster => {
                let actor = actor_target(target, handler);
                result(self.with_effect_state(|state, services| {
                    crate::effacts::tame_monster(
                        state,
                        game,
                        services,
                        Some(actor),
                        Some(source),
                    )
                }))
            }
            DefinitionHandler::FeedActor => {
                let mut pool = self.allocator();
                result(crate::itemcmd::feed_actor(
                    &mut pool,
                    game,
                    self,
                    item_target(target, handler),
                ))
            }
            DefinitionHandler::RevealHiddenHazard => result(crate::itemall::reveal_hidden_hazard(
                game,
                self,
                position_target(target, handler),
            )),
            DefinitionHandler::SelectModeSixAndShowText => result(crate::effacts::select_mode_six_and_show_text(self)),
            DefinitionHandler::ClearMapHazard => result(crate::itemall::clear_map_hazard(
                game,
                self,
                position_target(target, handler),
            )),
            DefinitionHandler::ApplyPoison => {
                let actor = actor_target(target, handler);
                result(self.with_stat_state(|state, services| {
                    crate::statall::apply_poison(state, game, services, actor, source)
                }))
            }
            DefinitionHandler::SplitSourceRecordsFirstAlias | DefinitionHandler::SplitSourceRecordsSecondAlias | DefinitionHandler::SplitSourceRecordsThirdAlias => {
                let position = position_target(target, handler);
                result(self.with_item_state(|state, services| {
                    crate::itemall::split_source_records(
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
        let (accepted, position) = crate::menuall::resolve_record_position(game, self, actor);
        accepted.then_some(position)
    }

    fn keyboard_key_ready(&mut self) -> bool {
        self.backend.key_ready()
    }

    fn adjust_scrolling_view(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Option<crate::model::Direction>,
        mode: GameInt,
    ) -> bool {
        // `Direction` deliberately uses the recovered numpad discriminants,
        // so no second direction-to-integer table is needed here.
        let key = direction.map_or(NO_DIRECTION_KEY, |direction| direction as KeyCode);
        crate::gameinit::adjust_scrolling_view(
            game,
            self,
            game.actors.get(actor).position,
            key,
            mode,
        )
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const SELECTOR_BEFORE_TABLE: GameInt = -1;
    const SELECTOR_AFTER_TABLE: GameInt = DEFINITION_HANDLER_COUNT as GameInt;

    #[test]
    fn definition_handler_ids_cover_exactly_the_recovered_table() {
        for index in 0..DEFINITION_HANDLER_COUNT {
            let raw = GameInt::try_from(index).expect("handler table fits the 16-bit ABI");
            let handler = DefinitionHandler::try_from(raw)
                .expect("every recovered handler-table slot has a typed identity");
            assert_eq!(handler.id(), raw);
        }
        assert_eq!(
            DefinitionHandler::try_from(SELECTOR_BEFORE_TABLE),
            Err(SELECTOR_BEFORE_TABLE)
        );
        assert_eq!(
            DefinitionHandler::try_from(SELECTOR_AFTER_TABLE),
            Err(SELECTOR_AFTER_TABLE)
        );
    }
}
