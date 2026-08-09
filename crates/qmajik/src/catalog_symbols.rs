//! Stable enum identities used by the generated native catalogs.
//!
//! Numeric values appear only at this protocol boundary. Most names are
//! confirmed by translated gameplay code or player-facing action text.
//! A variant remains explicitly `Unresolved` only where neither translated
//! gameplay nor the consuming handler proves a narrower meaning.

use crate::model::{ActionDefinitionId, EffectKind, EffectTag, GameWord};

/// Direct effect-record identities present in immutable catalog data.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u16)]
pub(crate) enum EffectKindId {
    /// effect 0: EFFECT_NONE.
    None = 0,
    /// effect 9: EFFECT_FIRE_RESISTANCE / EFFECT_HERO_THIRD_POWER.
    FireResistance = 9,
    /// effect 12: EFFECT_ITEM_CHARGES.
    ItemCharges = 12,
    /// magic missle record kind (13), named by the action definition that creates it.
    MagicMissle = 13,
    /// effect 26: EFFECT_REMOVED_ON_HIT / EFFECT_WANDERING.
    Wandering = 26,
    /// effect 28: EFFECT_ADJECTIVE / EFFECT_FORM_NAME / EFFECT_POISON_VARIANT_MARKER.
    Adjective = 28,
    /// effect 29: EFFECT_GRIP_RESISTANCE.
    GripResistance = 29,
    /// effect 37: EFFECT_CELL_LIGHT.
    CellLight = 37,
    /// blind monster record kind (38), named by the action definition that creates it.
    BlindMonster = 38,
    /// effect 42: EFFECT_FEAR_RESISTANCE.
    FearResistance = 42,
    /// effect 45: EFFECT_SUFFIX.
    Suffix = 45,
    /// charm monster record kind (48), named by the action definition that creates it.
    CharmMonster = 48,
    /// effect 50: EFFECT_POISON_RESISTANCE.
    PoisonResistance = 50,
    /// effect 57: EFFECT_TRUE_SIGHT.
    TrueSight = 57,
    /// effect 60: EFFECT_ITEM_USE_ACTION / EFFECT_SPOILED_ITEM.
    SpoiledItem = 60,
    /// effect 61: EFFECT_POISON_FINISHER.
    PoisonFinisher = 61,
    /// effect 62: EFFECT_POISON_ITEM_COMPANION.
    PoisonItemCompanion = 62,
    /// effect 65: EFFECT_COLD_RESISTANCE / EFFECT_HERO_SECOND_POWER.
    ColdResistance = 65,
    /// effect 66: EFFECT_HAZARD_TRIGGER.
    HazardTrigger = 66,
    /// effect 68: EFFECT_ACID_RESISTANCE.
    AcidResistance = 68,
    /// effect 74: EFFECT_HELPLESS_SECONDARY / EFFECT_STUNNED.
    Stunned = 74,
    /// effect 75: EFFECT_HELPLESS_PRIMARY / EFFECT_PARALYZED.
    Paralyzed = 75,
    /// effect 80: EFFECT_HERO_FIRST_POWER.
    HeroFirstPower = 80,
    /// effect 83: EFFECT_CONTAINER / EFFECT_OPEN_CONTAINER.
    Container = 83,
    /// effect 84: EFFECT_CLOSED_CONTAINER.
    ClosedContainer = 84,
    /// effect 85: EFFECT_CONCEALED_ITEM / EFFECT_SEE_THROUGH_OBSTACLE.
    ConcealedItem = 85,
    /// effect 86: EFFECT_HAZARD.
    Hazard = 86,
    /// effect 87: EFFECT_LOCK.
    Lock = 87,
    /// invisibility record kind (91), named by the action definition that creates it.
    Invisibility = 91,
    /// see invisible record kind (92), named by the action definition that creates it.
    SeeInvisible = 92,
    /// effect 93: EFFECT_WATER_BREATHING.
    WaterBreathing = 93,
    /// effect 94: EFFECT_PARALYSIS_RECOVERY.
    ParalysisRecovery = 94,
    /// resist sleep record kind (98), named by the action definition that creates it.
    ResistSleep = 98,
    /// effect 101: unnamed stable record kind compared directly by gameplay rules.
    Unresolved101 = 101,
    /// strength record kind (110), named by the action definition that creates it.
    Strength = 110,
    /// dexterity record kind (111), named by the action definition that creates it.
    Dexterity = 111,
    /// constitution record kind (112), named by the action definition that creates it.
    Constitution = 112,
    /// intelligence record kind (113), named by the action definition that creates it.
    Intelligence = 113,
    /// wisdom record kind (114), named by the action definition that creates it.
    Wisdom = 114,
    /// charisma record kind (115), named by the action definition that creates it.
    Charisma = 115,
    /// speed record kind (120), named by the action definition that creates it.
    Speed = 120,
    /// effect 125: unnamed stable record kind compared directly by gameplay rules.
    Unresolved125 = 125,
    /// effect 126: EFFECT_REVIVAL.
    Revival = 126,
    /// effect 128: EFFECT_ACTOR_CURSE / EFFECT_CURSED_ITEM / EFFECT_CURSE_INVERSION.
    ActorCurse = 128,
    /// effect 130: EFFECT_CELL_VALUE.
    CellValue = 130,
    /// stuck trap record kind (131), named by the action definition that creates it.
    StuckTrap = 131,
    /// see through walls record kind (133), named by the action definition that creates it.
    SeeThroughWalls = 133,
    /// effect 134: EFFECT_STAT_DRAIN.
    StatDrain = 134,
    /// effect 135: EFFECT_WALL_PASSAGE.
    WallPassage = 135,
    /// effect 137: EFFECT_CONFUSION.
    Confusion = 137,
    /// effect 138: EFFECT_GROUP_TELEPORT.
    GroupTeleport = 138,
    /// effect 139: EFFECT_SPIRIT.
    Spirit = 139,
    /// fly record kind (140), named by the action definition that creates it.
    Fly = 140,
    /// effect 143: EFFECT_AIRBORNE_HIT_PENALTY.
    AirborneHitPenalty = 143,
    /// levitate record kind (144), named by the action definition that creates it.
    Levitate = 144,
    /// effect 145: EFFECT_DOOR_GUARD.
    DoorGuard = 145,
    /// effect 147: EFFECT_ACTIVE_CELL_VALUE.
    ActiveCellValue = 147,
    /// hallucination record kind (150), named by the action definition that creates it.
    Hallucination = 150,
    /// effect 153: EFFECT_TO_HIT_BONUS.
    ToHitBonus = 153,
    /// effect 154: EFFECT_DAMAGE_BONUS.
    DamageBonus = 154,
    /// effect 155: EFFECT_POWER_BONUS.
    PowerBonus = 155,
    /// protect from good record kind (157), named by the action definition that creates it.
    ProtectFromGood = 157,
    /// protect from evil record kind (158), named by the action definition that creates it.
    ProtectFromEvil = 158,
    /// effect 159: unnamed stable record kind compared directly by gameplay rules.
    Unresolved159 = 159,
    /// effect 160: unnamed stable record kind compared directly by gameplay rules.
    Unresolved160 = 160,
    /// shield enemy record kind (161), named by the action definition that creates it.
    ShieldEnemy = 161,
    /// aid enemy record kind (162), named by the action definition that creates it.
    AidEnemy = 162,
    /// vulnerability record kind (163), named by the action definition that creates it.
    Vulnerability = 163,
    /// effect 164: unnamed stable record kind compared directly by gameplay rules.
    Unresolved164 = 164,
    /// rumor source record kind (166), identified by its consuming handler.
    RumorSource = 166,
    /// time telling item record kind (167), identified by its consuming handler.
    TimeTellingItem = 167,
    /// effect 168: EFFECT_KNOWLEDGE / EFFECT_MONSTER_KNOWLEDGE.
    Knowledge = 168,
    /// weakness record kind (170), named by the action definition that creates it.
    Weakness = 170,
    /// clumsiness record kind (171), named by the action definition that creates it.
    Clumsiness = 171,
    /// succuming record kind (172), named by the action definition that creates it.
    Succuming = 172,
    /// stupidity record kind (173), named by the action definition that creates it.
    Stupidity = 173,
    /// irrationality record kind (174), named by the action definition that creates it.
    Irrationality = 174,
    /// ugliness record kind (175), named by the action definition that creates it.
    Ugliness = 175,
    /// slowness record kind (176), named by the action definition that creates it.
    Slowness = 176,
    /// fog cloud record kind (177), named by the action definition that creates it.
    FogCloud = 177,
    /// effect 1085: EFFECT_CREATURE_DISGUISE.
    CreatureDisguise = 1085,
    /// actor regeneration tick record kind (1113), identified by its consuming handler.
    ActorRegenerationTick = 1113,
    /// see in dark record kind (1115), named by the action definition that creates it.
    SeeInDark = 1115,
    /// effect 1116: EFFECT_BLOCKS_CELL.
    BlocksCell = 1116,
    /// closed door collision record kind (1117), identified by its consuming handler.
    ClosedDoorCollision = 1117,
}

impl EffectKindId {
    /// Return the exact word stored in a live effect record.
    pub(crate) const fn id(self) -> EffectKind {
        self as EffectKind
    }
}

/// Stable keys of definitions in the master action catalog.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u16)]
pub(crate) enum ActionId {
    /// Magic Mapping (definition 0).
    MagicMapping = 0,
    /// Detect Item (definition 1).
    DetectItem = 1,
    /// Detect Food (definition 2).
    DetectFood = 2,
    /// Detect Monster (definition 3).
    DetectMonster = 3,
    /// Detect Traps (definition 4).
    DetectTraps = 4,
    /// Magic Missle (definition 5).
    MagicMissle = 5,
    /// Bless (definition 6).
    Bless = 6,
    /// Curse (definition 7).
    Curse = 7,
    /// Die Command (definition 8).
    DieCommand = 8,
    /// Halt Command (definition 9).
    HaltCommand = 9,
    /// Quit Command (definition 10).
    QuitCommand = 10,
    /// Charm Monster (definition 11).
    CharmMonster = 11,
    /// Splash Monsters (definition 12).
    SplashMonsters = 12,
    /// Drown Monster (definition 13).
    DrownMonster = 13,
    /// Create Water (definition 14).
    CreateWater = 14,
    /// Catch Fire (definition 15).
    CatchFire = 15,
    /// Light This Loc (definition 16).
    LightThisLoc = 16,
    /// Darken This Loc (definition 17).
    DarkenThisLoc = 17,
    /// Burning (definition 18).
    Burning = 18,
    /// Smoke (definition 19).
    Smoke = 19,
    /// Freeze (definition 20).
    Freeze = 20,
    /// Accuracy (definition 21).
    Accuracy = 21,
    /// Amplify Damage (definition 22).
    AmplifyDamage = 22,
    /// Protection (definition 23).
    Protection = 23,
    /// Displacement (definition 24).
    Displacement = 24,
    /// Transcription (definition 25).
    Transcription = 25,
    /// Weave Spell (definition 26).
    WeaveSpell = 26,
    /// Mend Item (definition 27).
    MendItem = 27,
    /// Lightning Bolt (definition 28).
    LightningBolt = 28,
    /// Poison (definition 29).
    Poison = 29,
    /// Resist Poison (definition 30).
    ResistPoison = 30,
    /// Stun (definition 31).
    Stun = 31,
    /// Smoke Cloud (definition 32).
    SmokeCloud = 32,
    /// Phase Door (definition 33).
    PhaseDoor = 33,
    /// Spoil Food (definition 34).
    SpoilFood = 34,
    /// Turn Undead (definition 35).
    TurnUndead = 35,
    /// Cure Poison (definition 36).
    CurePoison = 36,
    /// Heal (definition 37).
    Heal = 37,
    /// Fire Bolt (definition 38).
    FireBolt = 38,
    /// Paralyze (definition 39).
    Paralyze = 39,
    /// Make Item Light Source (definition 40).
    MakeItemLightSource = 40,
    /// Make Item Dark Source (definition 41).
    MakeItemDarkSource = 41,
    /// Concussion (definition 42).
    Concussion = 42,
    /// Purify (definition 43).
    Purify = 43,
    /// Unpurify (definition 44).
    Unpurify = 44,
    /// Unmask Monster (definition 45).
    UnmaskMonster = 45,
    /// Silence (definition 46).
    Silence = 46,
    /// Acid (definition 47).
    Acid = 47,
    /// Stink (definition 48).
    Stink = 48,
    /// Holy (definition 49).
    Holy = 49,
    /// Unholy (definition 50).
    Unholy = 50,
    /// Prayer (definition 51).
    Prayer = 51,
    /// Cursed (definition 52).
    Cursed = 52,
    /// Remove Curse (definition 53).
    RemoveCurse = 53,
    /// Identify Item (definition 54).
    IdentifyItem = 54,
    /// Line Of Cold (definition 55).
    LineOfCold = 55,
    /// Line Of Fire (definition 56).
    LineOfFire = 56,
    /// Line Of Lightning (definition 57).
    LineOfLightning = 57,
    /// Detect Evil (definition 58).
    DetectEvil = 58,
    /// Detect Good (definition 59).
    DetectGood = 59,
    /// Tunnelling (definition 60).
    Tunnelling = 60,
    /// Sheet Of Cold (definition 61).
    SheetOfCold = 61,
    /// Sheet Of Fire (definition 62).
    SheetOfFire = 62,
    /// Sheet Of Lightning (definition 63).
    SheetOfLightning = 63,
    /// Teleportation (definition 64).
    Teleportation = 64,
    /// Invisibility (definition 65).
    Invisibility = 65,
    /// See Invisible (definition 66).
    SeeInvisible = 66,
    /// Protect From Evil (definition 67).
    ProtectFromEvil = 67,
    /// Protect From Good (definition 68).
    ProtectFromGood = 68,
    /// Dispell Magic (definition 69).
    DispellMagic = 69,
    /// Paralyze Area (definition 70).
    ParalyzeArea = 70,
    /// Fear (definition 71).
    Fear = 71,
    /// Remove Fear (definition 72).
    RemoveFear = 72,
    /// Acid Cloud (definition 73).
    AcidCloud = 73,
    /// Water Pool (definition 74).
    WaterPool = 74,
    /// Acid Pool (definition 75).
    AcidPool = 75,
    /// See In Dark (definition 76).
    SeeInDark = 76,
    /// Telekinese Object (definition 77).
    TelekineseObject = 77,
    /// Tame Monster (definition 78).
    TameMonster = 78,
    /// Fireball (definition 79).
    Fireball = 79,
    /// Lightning Ball (definition 80).
    LightningBall = 80,
    /// Cold Ball (definition 81).
    ColdBall = 81,
    /// Summon Monster (definition 82).
    SummonMonster = 82,
    /// Cure Blindness (definition 83).
    CureBlindness = 83,
    /// Exorcise (definition 84).
    Exorcise = 84,
    /// Fly (definition 85).
    Fly = 85,
    /// Detect Magic (definition 86).
    DetectMagic = 86,
    /// Levitate (definition 87).
    Levitate = 87,
    /// Teleport Group (definition 88).
    TeleportGroup = 88,
    /// Strike (definition 89).
    Strike = 89,
    /// Claw (definition 90).
    Claw = 90,
    /// Bite (definition 91).
    Bite = 91,
    /// Sting (definition 92).
    Sting = 92,
    /// Slime (definition 93).
    Slime = 93,
    /// Crush (definition 94).
    Crush = 94,
    /// Entangle (definition 95).
    Entangle = 95,
    /// Tentacle Strike (definition 96).
    TentacleStrike = 96,
    /// Move To Target (definition 97).
    MoveToTarget = 97,
    /// Run Away (definition 98).
    RunAway = 98,
    /// Resist Heat (definition 99).
    ResistHeat = 99,
    /// Resist Cold (definition 100).
    ResistCold = 100,
    /// Resist Lightning (definition 101).
    ResistLightning = 101,
    /// Resist Fear (definition 102).
    ResistFear = 102,
    /// Resist Sleep (definition 103).
    ResistSleep = 103,
    /// Trap Door (definition 104).
    TrapDoor = 104,
    /// Speed (definition 105).
    Speed = 105,
    /// Strength (definition 106).
    Strength = 106,
    /// Dexterity (definition 107).
    Dexterity = 107,
    /// Intelligence (definition 108).
    Intelligence = 108,
    /// Wisdom (definition 109).
    Wisdom = 109,
    /// Constitution (definition 110).
    Constitution = 110,
    /// Charisma (definition 111).
    Charisma = 111,
    /// Slowness (definition 112).
    Slowness = 112,
    /// Weakness (definition 113).
    Weakness = 113,
    /// Clumsiness (definition 114).
    Clumsiness = 114,
    /// Stupidity (definition 115).
    Stupidity = 115,
    /// Irrationality (definition 116).
    Irrationality = 116,
    /// Succuming (definition 117).
    Succuming = 117,
    /// Ugliness (definition 118).
    Ugliness = 118,
    /// Random Move (definition 119).
    RandomMove = 119,
    /// Teleport To Me (definition 120).
    TeleportToMe = 120,
    /// Vamptowolf (definition 121).
    Vamptowolf = 121,
    /// Vamptobat (definition 122).
    Vamptobat = 122,
    /// Vampregain (definition 123).
    Vampregain = 123,
    /// Life Suck (definition 124).
    LifeSuck = 124,
    /// Throw Monster (definition 125).
    ThrowMonster = 125,
    /// Summon Demon (definition 126).
    SummonDemon = 126,
    /// Resist Paralyze (definition 127).
    ResistParalyze = 127,
    /// Resist Stun (definition 128).
    ResistStun = 128,
    /// No Operation (definition 129).
    NoOperation = 129,
    /// See Through Walls (definition 130).
    SeeThroughWalls = 130,
    /// Stone Touch (definition 131).
    StoneTouch = 131,
    /// Walk Through Walls (definition 132).
    WalkThroughWalls = 132,
    /// Food (definition 133).
    Food = 133,
    /// Shopkeeper (definition 134).
    Shopkeeper = 134,
    /// Slay Evil (definition 135).
    SlayEvil = 135,
    /// Slay Good (definition 136).
    SlayGood = 136,
    /// Slay Dragon (definition 137).
    SlayDragon = 137,
    /// Blind Monster (definition 138).
    BlindMonster = 138,
    /// Confusion (definition 139).
    Confusion = 139,
    /// Jump To Target (definition 140).
    JumpToTarget = 140,
    /// Teleport Control (definition 141).
    TeleportControl = 141,
    /// Possess Monster (definition 142).
    PossessMonster = 142,
    /// Mastery (definition 143).
    Mastery = 143,
    /// Monster Pray (definition 144).
    MonsterPray = 144,
    /// Steal (definition 145).
    Steal = 145,
    /// Wakeup Area (definition 146).
    WakeupArea = 146,
    /// Throw Item (definition 147).
    ThrowItem = 147,
    /// Summon Undead (definition 148).
    SummonUndead = 148,
    /// Clone Self (definition 149).
    CloneSelf = 149,
    /// Restore Mana (definition 150).
    RestoreMana = 150,
    /// Recharging (definition 151).
    Recharging = 151,
    /// Spray Web (definition 152).
    SprayWeb = 152,
    /// Shield Enemy (definition 153).
    ShieldEnemy = 153,
    /// Aid Enemy (definition 154).
    AidEnemy = 154,
    /// Vulnerability (definition 155).
    Vulnerability = 155,
    /// Hallucination (definition 156).
    Hallucination = 156,
    /// Air Elemental Control (definition 157).
    AirElementalControl = 157,
    /// Water Elemental Control (definition 158).
    WaterElementalControl = 158,
    /// Earth Elemental Control (definition 159).
    EarthElementalControl = 159,
    /// Fire Elemental Control (definition 160).
    FireElementalControl = 160,
    /// Alchemy (definition 161).
    Alchemy = 161,
    /// Breathe Water (definition 162).
    BreatheWater = 162,
    /// Demon Control (definition 163).
    DemonControl = 163,
    /// Enchant To Hit (definition 164).
    EnchantToHit = 164,
    /// Enchant To Dam (definition 165).
    EnchantToDam = 165,
    /// Enchant Armor Class (definition 166).
    EnchantArmorClass = 166,
    /// Monster Fly (definition 167).
    MonsterFly = 167,
    /// Monster Land (definition 168).
    MonsterLand = 168,
    /// Summon Animal (definition 169).
    SummonAnimal = 169,
    /// Knowledge (definition 170).
    Knowledge = 170,
    /// Stone To Flesh (definition 171).
    StoneToFlesh = 171,
    /// Stuck Trap (definition 172).
    StuckTrap = 172,
    /// Fog Cloud (definition 173).
    FogCloud = 173,
    /// Poison Cloud (definition 174).
    PoisonCloud = 174,
    /// Stink Cloud (definition 175).
    StinkCloud = 175,
    /// Make Wall (definition 176).
    MakeWall = 176,
}

impl ActionId {
    /// Return the exact key stored in a live action reference.
    pub(crate) const fn id(self) -> ActionDefinitionId {
        self as ActionDefinitionId
    }

    /// Return the handler-specific word carried by this action's
    /// applicability union, or zero when it carries no such word.
    pub(crate) const fn clear_mask(self) -> GameWord {
        match self {
            Self::CharmMonster => 1022,
            Self::Freeze => 1022,
            Self::Accuracy => 1032,
            Self::AmplifyDamage => 1033,
            Self::Protection => 1034,
            Self::Stun => 1044,
            Self::Paralyze => 1022,
            Self::Holy => 1026,
            Self::Invisibility => 32,
            Self::SeeInvisible => 64,
            Self::ParalyzeArea => 1044,
            Self::SeeInDark => 1040,
            Self::Fly => 16,
            Self::Levitate => 32,
            Self::Speed => 1048,
            Self::Strength => 1030,
            Self::Dexterity => 1054,
            Self::Intelligence => 1051,
            Self::Wisdom => 1120,
            Self::Constitution => 1121,
            Self::Charisma => 1122,
            Self::Slowness => 1048,
            Self::Weakness => 1030,
            Self::Clumsiness => 1054,
            Self::Stupidity => 1051,
            Self::Irrationality => 1120,
            Self::Succuming => 1121,
            Self::Ugliness => 1122,
            Self::SeeThroughWalls => 8,
            Self::StoneTouch => 1022,
            Self::BlindMonster => 128,
            Self::PossessMonster => 1022,
            Self::Mastery => 1047,
            Self::ShieldEnemy => 1032,
            Self::AidEnemy => 1033,
            Self::Vulnerability => 1034,
            Self::Hallucination => 16,
            Self::AirElementalControl => 20,
            Self::WaterElementalControl => 20,
            Self::EarthElementalControl => 20,
            Self::FireElementalControl => 20,
            Self::BreatheWater => 2,
            Self::DemonControl => 7,
            Self::EnchantToHit => 1032,
            Self::EnchantToDam => 1033,
            Self::EnchantArmorClass => 1034,
            Self::StuckTrap => 64,
            _ => 0,
        }
    }
}

/// Equality families used to trigger, query, replace, or stack effects.
///
/// A tag has no behavior by itself. Gameplay code compares it while
/// walking effect chains; the selected handler gives the record behavior.
/// Item adjective and suffix action-name references are absent here:
/// `CatalogRecordTag` represents that separate use of the overloaded
/// live-record word.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u16)]
pub(crate) enum EffectTagId {
    /// reserved family word (1), present only on innate actor grants of effect kinds 125 and 164; no translated rule compares it.
    /// Catalog contexts: unresolved 125, unresolved 164.
    ReservedInnateEffectFamily = 1,
    /// tag 1001: TAG_ON_WEAR.
    /// Catalog contexts: accuracy, aid enemy, amplify damage, blind monster, breathe water, charisma, clumsiness, constitution, dexterity, displacement, fly, hallucination, intelligence, invisibility, irrationality, knowledge, levitate, protection, resist cold, resist fear, resist heat, resist lightning, resist paralyze, resist sleep, resist stun, see invisible, see in dark, see through walls, shield enemy, slowness, speed, strength, stupidity, succuming, teleport control, ugliness, unmask monster, vulnerability, walk through walls, weakness, wisdom, actor curse.
    OnWear = 1001,
    /// tag 1002: TAG_ON_TAKE_OFF.
    /// Catalog contexts: accuracy, aid enemy, amplify damage, blind monster, breathe water, charisma, clumsiness, constitution, dexterity, displacement, fly, hallucination, intelligence, invisibility, irrationality, knowledge, levitate, protection, resist cold, resist fear, resist heat, resist lightning, resist paralyze, resist sleep, resist stun, see invisible, see in dark, see through walls, shield enemy, slowness, speed, strength, stupidity, succuming, teleport control, ugliness, unmask monster, vulnerability, walk through walls, weakness, wisdom, actor curse.
    OnTakeOff = 1002,
    /// tag 1003: TAG_FASTENED_ITEM.
    /// Catalog contexts: accuracy, aid enemy, amplify damage, blind monster, fly, mastery, see through walls, shield enemy, unmask monster, vulnerability, walk through walls, weakness, actor curse.
    FastenedItem = 1003,
    /// tag 1004: TAG_ON_PICK_UP.
    /// Catalog contexts: accuracy, aid enemy, amplify damage, blind monster, fly, make item light source, mastery, see through walls, shield enemy, unmask monster, vulnerability, walk through walls, weakness, actor curse, time telling item.
    OnPickUp = 1004,
    /// tag 1005: TAG_ON_OPERATE.
    /// Catalog contexts: closed door collision, hazard trigger.
    OnOperate = 1005,
    /// tag 1009: TAG_ARRIVAL / TAG_FIELD_CREATURE_EFFECT.
    /// Catalog contexts: active cell value.
    Arrival = 1009,
    /// generated item-property action family (1010).
    /// Catalog contexts: detect item, detect monster, enchant armor class, enchant to dam, enchant to hit, identify item, magic mapping, make item light source, paralyze, recharging, restore mana, summon demon, teleportation, teleport group, rumor source.
    ItemPropertyAction = 1010,
    /// innate actor-action family (1011).
    /// Catalog contexts: acid cloud, alchemy, bite, blind monster, burning, charm monster, claw, clone self, cold ball, concussion, confusion, crush, curse, drown monster, entangle, fear, fireball, fire bolt, fog cloud, hallucination, jump to target, levitate, life suck, lightning ball, lightning bolt, line of cold, magic missle, make item dark source, make item light source, monster fly, monster land, monster pray, move to target, paralyze, phase door, poison, poison cloud, possess monster, random move, run away, shopkeeper, silence, slime, spray web, steal, sting, stink, stink cloud, stone touch, strike, summon demon, summon undead, telekinese object, teleportation, teleport to me, tentacle strike, throw monster, vampregain, vamptobat, vamptowolf, creature disguise, none.
    InnateActorAction = 1011,
    /// tag 1020: TAG_ON_READ.
    /// Catalog contexts: air elemental control, cold ball, confusion, dispell magic, earth elemental control, exorcise, fireball, fire bolt, fire elemental control, fog cloud, heal, invisibility, line of cold, line of fire, line of lightning, make wall, poison cloud, protect from evil, protect from good, purify, remove curse, see invisible, silence, smoke cloud, spray web, stink cloud, summon demon, tame monster, teleportation, teleport group, tunnelling, walk through walls, water elemental control.
    OnRead = 1020,
    /// tag 1022: TAG_PRE_ACTION_PHASE.
    /// Catalog contexts: actor regeneration tick.
    PreActionPhase = 1022,
    /// tag 1023: TAG_ITEM_USE.
    /// Catalog contexts: food, hallucination, invisibility, poison, see invisible, spoiled item.
    ItemUse = 1023,
    /// tag 1026: TAG_ITEM_IMPACT.
    /// Catalog contexts: concussion, fire bolt, heal, lightning bolt, line of cold, paralyze, slay dragon, slay evil, slay good, poison finisher, poison item companion.
    ItemImpact = 1026,
    /// tag 1043: TAG_CONCEALED_ITEM / TAG_FIELD_UPKEEP.
    /// Catalog contexts: active cell value, concealed item, door guard.
    FieldUpkeep = 1043,
    /// tag 1044: TAG_ACTION_PHASE.
    /// Catalog contexts: wandering.
    ActionPhase = 1044,
    /// tag 1047: TAG_TAUGHT_SPELL.
    /// Catalog contexts: demon control, fireball, fire bolt, lightning bolt, line of cold, line of fire, throw item, tunnelling.
    TaughtSpell = 1047,
    /// tag 1052: TAG_ITEM_SHATTER.
    /// Catalog contexts: blind monster, charisma, clumsiness, confusion, constitution, cure blindness, cure poison, detect item, detect monster, dexterity, hallucination, intelligence, irrationality, knowledge, paralyze, poison, resist cold, resist fear, resist heat, resist lightning, resist sleep, see in dark, slowness, speed, strength, stupidity, succuming, ugliness, weakness, wisdom.
    ItemShatter = 1052,
    /// tag 1118: TAG_MAP_FIELD.
    /// Catalog contexts: acid cloud, cold ball, fireball, smoke cloud, teleportation, teleport group, trap door, water pool, active cell value, cell value, hazard.
    MapField = 1118,
    /// tag 1119: TAG_POST_TRIGGER.
    /// Catalog contexts: concussion, trap door, hazard.
    PostTrigger = 1119,
}

impl EffectTagId {
    /// Return the exact family word stored in a live effect record.
    pub(crate) const fn id(self) -> EffectTag {
        self as EffectTag
    }
}
