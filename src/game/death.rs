use crate::game::sound::{OriginalSoundEffect, PLAYER_DEATH_SOUND_SELECTOR};

pub const ACTOR_DEATH_DISABLED_FLAG: u8 = 0x80;
pub const ACTOR_DEATH_ESCAPE_KEY: u16 = 0x1b;
pub const ACTOR_DEATH_DOS_RETURN: i16 = 0;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorDeathMessage {
    PlayerDied,
    PressEscapeKey,
    PetMistreatment,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PlayerDeathPromptPlan {
    pub initial_message: ActorDeathMessage,
    pub sound_effect: OriginalSoundEffect,
    pub repeated_prompt: ActorDeathMessage,
    pub exit_key: u16,
    pub calls_game_exit: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathExperienceAward {
    pub player_actor_record_index: usize,
    pub defeated_actor_record_index: usize,
    pub experience_award: u32,
    pub player_experience_before: u32,
    pub player_experience_after: u32,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathPlayerAdvancementCall {
    pub player_actor_record_index: usize,
    pub current_actor_record_index: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathEntryContext {
    pub defeated_actor_record_index: usize,
    pub player_actor_record_index: usize,
    pub acting_actor_record_index: usize,
    /// Original defeated actor byte `+2d`.
    pub defeated_actor_state_flags_2d: u8,
    /// Original defeated actor target pair at words `+0c/+0e`.
    pub defeated_actor_pending_target_record_index: Option<usize>,
    /// Original defeated actor body longword `+14/+16`.
    pub defeated_actor_experience_award: u32,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ActorDeathEntryPlan {
    pub skipped_disabled_actor: bool,
    pub player_death_prompt: Option<PlayerDeathPromptPlan>,
    pub experience_award: Option<ActorDeathExperienceAward>,
    pub refresh_player_experience_display: Option<usize>,
    pub player_advancement_call: Option<ActorDeathPlayerAdvancementCall>,
    pub message: Option<ActorDeathMessage>,
    pub dos_return: i16,
}

/// Recovered from the entry slice of `0f48:1a4b`.
///
/// The original routine exits immediately for actors already carrying the
/// disabled flag, runs the player-death prompt when the defeated actor is the
/// player, and only awards defeated-actor experience when the acting actor is
/// the player and the defeated actor is not tied to a pending tamed target.
pub fn plan_actor_death_entry(
    context: ActorDeathEntryContext,
    player_experience: &mut u32,
) -> ActorDeathEntryPlan {
    if context.defeated_actor_state_flags_2d & ACTOR_DEATH_DISABLED_FLAG != 0 {
        return ActorDeathEntryPlan {
            skipped_disabled_actor: true,
            player_death_prompt: None,
            experience_award: None,
            refresh_player_experience_display: None,
            player_advancement_call: None,
            message: None,
            dos_return: ACTOR_DEATH_DOS_RETURN,
        };
    }

    let player_death_prompt = (context.defeated_actor_record_index
        == context.player_actor_record_index)
        .then(|| PlayerDeathPromptPlan {
            initial_message: ActorDeathMessage::PlayerDied,
            sound_effect: OriginalSoundEffect::from_selector(PLAYER_DEATH_SOUND_SELECTOR)
                .expect("selector 20 is the recovered player death PC speaker effect"),
            repeated_prompt: ActorDeathMessage::PressEscapeKey,
            exit_key: ACTOR_DEATH_ESCAPE_KEY,
            calls_game_exit: true,
        });

    let mut experience_award = None;
    let mut refresh_player_experience_display = None;
    let mut player_advancement_call = None;
    let mut message = None;

    if context.acting_actor_record_index == context.player_actor_record_index {
        if context.defeated_actor_pending_target_record_index.is_none() {
            let player_experience_before = *player_experience;
            *player_experience =
                player_experience_before.wrapping_add(context.defeated_actor_experience_award);
            experience_award = Some(ActorDeathExperienceAward {
                player_actor_record_index: context.player_actor_record_index,
                defeated_actor_record_index: context.defeated_actor_record_index,
                experience_award: context.defeated_actor_experience_award,
                player_experience_before,
                player_experience_after: *player_experience,
            });
            refresh_player_experience_display = Some(context.player_actor_record_index);
            player_advancement_call = Some(ActorDeathPlayerAdvancementCall {
                player_actor_record_index: context.player_actor_record_index,
                current_actor_record_index: context.player_actor_record_index,
            });
        } else {
            message = Some(ActorDeathMessage::PetMistreatment);
        }
    }

    ActorDeathEntryPlan {
        skipped_disabled_actor: false,
        player_death_prompt,
        experience_award,
        refresh_player_experience_display,
        player_advancement_call,
        message,
        dos_return: ACTOR_DEATH_DOS_RETURN,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn death_context() -> ActorDeathEntryContext {
        ActorDeathEntryContext {
            defeated_actor_record_index: 7,
            player_actor_record_index: 1,
            acting_actor_record_index: 1,
            defeated_actor_state_flags_2d: 0,
            defeated_actor_pending_target_record_index: None,
            defeated_actor_experience_award: 250,
        }
    }

    #[test]
    fn actor_death_entry_exits_immediately_for_disabled_actor() {
        let mut player_experience = 10_000;
        let plan = plan_actor_death_entry(
            ActorDeathEntryContext {
                defeated_actor_state_flags_2d: ACTOR_DEATH_DISABLED_FLAG,
                ..death_context()
            },
            &mut player_experience,
        );

        assert_eq!(player_experience, 10_000);
        assert_eq!(
            plan,
            ActorDeathEntryPlan {
                skipped_disabled_actor: true,
                player_death_prompt: None,
                experience_award: None,
                refresh_player_experience_display: None,
                player_advancement_call: None,
                message: None,
                dos_return: ACTOR_DEATH_DOS_RETURN,
            }
        );
    }

    #[test]
    fn actor_death_entry_plans_player_death_prompt() {
        let mut player_experience = 100;
        let plan = plan_actor_death_entry(
            ActorDeathEntryContext {
                defeated_actor_record_index: 1,
                acting_actor_record_index: 2,
                ..death_context()
            },
            &mut player_experience,
        );

        assert_eq!(player_experience, 100);
        assert_eq!(
            plan.player_death_prompt,
            Some(PlayerDeathPromptPlan {
                initial_message: ActorDeathMessage::PlayerDied,
                sound_effect: OriginalSoundEffect::InterruptibleDeepPulseSequence,
                repeated_prompt: ActorDeathMessage::PressEscapeKey,
                exit_key: ACTOR_DEATH_ESCAPE_KEY,
                calls_game_exit: true,
            })
        );
        assert_eq!(plan.experience_award, None);
        assert_eq!(plan.dos_return, ACTOR_DEATH_DOS_RETURN);
    }

    #[test]
    fn actor_death_entry_awards_experience_when_player_defeats_untamed_actor() {
        let mut player_experience = 1_000;
        let plan = plan_actor_death_entry(death_context(), &mut player_experience);

        assert_eq!(player_experience, 1_250);
        assert_eq!(
            plan.experience_award,
            Some(ActorDeathExperienceAward {
                player_actor_record_index: 1,
                defeated_actor_record_index: 7,
                experience_award: 250,
                player_experience_before: 1_000,
                player_experience_after: 1_250,
            })
        );
        assert_eq!(plan.refresh_player_experience_display, Some(1));
        assert_eq!(
            plan.player_advancement_call,
            Some(ActorDeathPlayerAdvancementCall {
                player_actor_record_index: 1,
                current_actor_record_index: 1,
            })
        );
        assert_eq!(plan.message, None);
    }

    #[test]
    fn actor_death_entry_uses_wrapping_experience_award() {
        let mut player_experience = u32::MAX - 5;
        let plan = plan_actor_death_entry(death_context(), &mut player_experience);

        assert_eq!(player_experience, 244);
        assert_eq!(
            plan.experience_award
                .map(|award| award.player_experience_after),
            Some(244)
        );
    }

    #[test]
    fn actor_death_entry_warns_when_player_defeats_tamed_actor() {
        let mut player_experience = 1_000;
        let plan = plan_actor_death_entry(
            ActorDeathEntryContext {
                defeated_actor_pending_target_record_index: Some(1),
                ..death_context()
            },
            &mut player_experience,
        );

        assert_eq!(player_experience, 1_000);
        assert_eq!(plan.experience_award, None);
        assert_eq!(plan.refresh_player_experience_display, None);
        assert_eq!(plan.player_advancement_call, None);
        assert_eq!(plan.message, Some(ActorDeathMessage::PetMistreatment));
    }

    #[test]
    fn actor_death_entry_skips_player_award_when_non_player_actor_defeats_target() {
        let mut player_experience = 1_000;
        let plan = plan_actor_death_entry(
            ActorDeathEntryContext {
                acting_actor_record_index: 2,
                ..death_context()
            },
            &mut player_experience,
        );

        assert_eq!(player_experience, 1_000);
        assert_eq!(plan.experience_award, None);
        assert_eq!(plan.refresh_player_experience_display, None);
        assert_eq!(plan.player_advancement_call, None);
        assert_eq!(plan.message, None);
    }
}
