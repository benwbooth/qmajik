//! Stable enum identities shared by catalogs and live gameplay records.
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
    /// none record kind (0), identified by its consuming handler.
    None = 0,
    /// enchantment record kind (4), identified by its consuming handler.
    Enchantment = 4,
    /// fire resistance record kind (9), identified by its consuming handler.
    FireResistance = 9,
    /// quantity record kind (10), identified by its consuming handler.
    Quantity = 10,
    /// item flight record kind (11), identified by its consuming handler.
    ItemFlight = 11,
    /// item charges record kind (12), identified by its consuming handler.
    ItemCharges = 12,
    /// magic missle record kind (13), identified by its consuming handler.
    MagicMissle = 13,
    /// wandering record kind (26), identified by its consuming handler.
    Wandering = 26,
    /// adjective record kind (28), identified by its consuming handler.
    Adjective = 28,
    /// grip resistance record kind (29), identified by its consuming handler.
    GripResistance = 29,
    /// cell light record kind (37), identified by its consuming handler.
    CellLight = 37,
    /// blind monster record kind (38), identified by its consuming handler.
    BlindMonster = 38,
    /// fear resistance record kind (42), identified by its consuming handler.
    FearResistance = 42,
    /// suffix record kind (45), identified by its consuming handler.
    Suffix = 45,
    /// charm monster record kind (48), identified by its consuming handler.
    CharmMonster = 48,
    /// poison resistance record kind (50), identified by its consuming handler.
    PoisonResistance = 50,
    /// fear record kind (56), identified by its consuming handler.
    Fear = 56,
    /// true sight record kind (57), identified by its consuming handler.
    TrueSight = 57,
    /// spoiled item record kind (60), identified by its consuming handler.
    SpoiledItem = 60,
    /// poison finisher record kind (61), identified by its consuming handler.
    PoisonFinisher = 61,
    /// poison item companion record kind (62), identified by its consuming handler.
    PoisonItemCompanion = 62,
    /// flight target record kind (63), identified by its consuming handler.
    FlightTarget = 63,
    /// cold resistance record kind (65), identified by its consuming handler.
    ColdResistance = 65,
    /// hazard trigger record kind (66), identified by its consuming handler.
    HazardTrigger = 66,
    /// acid resistance record kind (68), identified by its consuming handler.
    AcidResistance = 68,
    /// generated field upkeep record kind (70), identified by its consuming handler.
    GeneratedFieldUpkeep = 70,
    /// field position record kind (71), identified by its consuming handler.
    FieldPosition = 71,
    /// field upkeep record kind (72), identified by its consuming handler.
    FieldUpkeep = 72,
    /// timed hero marker record kind (73), identified by its consuming handler.
    TimedHeroMarker = 73,
    /// stunned record kind (74), identified by its consuming handler.
    Stunned = 74,
    /// paralyzed record kind (75), identified by its consuming handler.
    Paralyzed = 75,
    /// poison record kind (76), identified by its consuming handler.
    Poison = 76,
    /// hero first power record kind (80), identified by its consuming handler.
    HeroFirstPower = 80,
    /// container record kind (83), identified by its consuming handler.
    Container = 83,
    /// closed container record kind (84), identified by its consuming handler.
    ClosedContainer = 84,
    /// concealed item record kind (85), identified by its consuming handler.
    ConcealedItem = 85,
    /// hazard record kind (86), identified by its consuming handler.
    Hazard = 86,
    /// lock record kind (87), identified by its consuming handler.
    Lock = 87,
    /// follower position record kind (88), identified by its consuming handler.
    FollowerPosition = 88,
    /// follower duration record kind (89), identified by its consuming handler.
    FollowerDuration = 89,
    /// invisibility record kind (91), identified by its consuming handler.
    Invisibility = 91,
    /// see invisible record kind (92), identified by its consuming handler.
    SeeInvisible = 92,
    /// water breathing record kind (93), identified by its consuming handler.
    WaterBreathing = 93,
    /// paralysis recovery record kind (94), identified by its consuming handler.
    ParalysisRecovery = 94,
    /// resist sleep record kind (98), identified by its consuming handler.
    ResistSleep = 98,
    /// unresolved101 record kind (101), identified by its consuming handler.
    Unresolved101 = 101,
    /// parley temperament record kind (109), identified by its consuming handler.
    ParleyTemperament = 109,
    /// strength record kind (110), identified by its consuming handler.
    Strength = 110,
    /// dexterity record kind (111), identified by its consuming handler.
    Dexterity = 111,
    /// constitution record kind (112), identified by its consuming handler.
    Constitution = 112,
    /// intelligence record kind (113), identified by its consuming handler.
    Intelligence = 113,
    /// wisdom record kind (114), identified by its consuming handler.
    Wisdom = 114,
    /// charisma record kind (115), identified by its consuming handler.
    Charisma = 115,
    /// speed record kind (120), identified by its consuming handler.
    Speed = 120,
    /// holy aura record kind (125), identified by its consuming handler.
    HolyAura = 125,
    /// revival record kind (126), identified by its consuming handler.
    Revival = 126,
    /// actor blessing record kind (127), identified by its consuming handler.
    ActorBlessing = 127,
    /// actor curse record kind (128), identified by its consuming handler.
    ActorCurse = 128,
    /// follower bond record kind (129), identified by its consuming handler.
    FollowerBond = 129,
    /// cell value record kind (130), identified by its consuming handler.
    CellValue = 130,
    /// stuck trap record kind (131), identified by its consuming handler.
    StuckTrap = 131,
    /// shop credit record kind (132), identified by its consuming handler.
    ShopCredit = 132,
    /// see through walls record kind (133), identified by its consuming handler.
    SeeThroughWalls = 133,
    /// stat drain record kind (134), identified by its consuming handler.
    StatDrain = 134,
    /// wall passage record kind (135), identified by its consuming handler.
    WallPassage = 135,
    /// shopkeeper watch record kind (136), identified by its consuming handler.
    ShopkeeperWatch = 136,
    /// confusion record kind (137), identified by its consuming handler.
    Confusion = 137,
    /// group teleport record kind (138), identified by its consuming handler.
    GroupTeleport = 138,
    /// spirit record kind (139), identified by its consuming handler.
    Spirit = 139,
    /// fly record kind (140), identified by its consuming handler.
    Fly = 140,
    /// corpse identity record kind (141), identified by its consuming handler.
    CorpseIdentity = 141,
    /// broken record kind (142), identified by its consuming handler.
    Broken = 142,
    /// airborne hit penalty record kind (143), identified by its consuming handler.
    AirborneHitPenalty = 143,
    /// levitate record kind (144), identified by its consuming handler.
    Levitate = 144,
    /// door guard record kind (145), identified by its consuming handler.
    DoorGuard = 145,
    /// active cell value record kind (147), identified by its consuming handler.
    ActiveCellValue = 147,
    /// second name override record kind (148), identified by its consuming handler.
    SecondNameOverride = 148,
    /// name slot record kind (149), identified by its consuming handler.
    NameSlot = 149,
    /// hallucination record kind (150), identified by its consuming handler.
    Hallucination = 150,
    /// tired record kind (151), identified by its consuming handler.
    Tired = 151,
    /// silencing field record kind (152), identified by its consuming handler.
    SilencingField = 152,
    /// to hit bonus record kind (153), identified by its consuming handler.
    ToHitBonus = 153,
    /// damage bonus record kind (154), identified by its consuming handler.
    DamageBonus = 154,
    /// power bonus record kind (155), identified by its consuming handler.
    PowerBonus = 155,
    /// silver vulnerability record kind (156), identified by its consuming handler.
    SilverVulnerability = 156,
    /// protect from good record kind (157), identified by its consuming handler.
    ProtectFromGood = 157,
    /// protect from evil record kind (158), identified by its consuming handler.
    ProtectFromEvil = 158,
    /// iron vulnerability record kind (159), identified by its consuming handler.
    IronVulnerability = 159,
    /// wood vulnerability record kind (160), identified by its consuming handler.
    WoodVulnerability = 160,
    /// shield enemy record kind (161), identified by its consuming handler.
    ShieldEnemy = 161,
    /// aid enemy record kind (162), identified by its consuming handler.
    AidEnemy = 162,
    /// vulnerability record kind (163), identified by its consuming handler.
    Vulnerability = 163,
    /// unholy aura record kind (164), identified by its consuming handler.
    UnholyAura = 164,
    /// creature touch record kind (165), identified by its consuming handler.
    CreatureTouch = 165,
    /// rumor source record kind (166), identified by its consuming handler.
    RumorSource = 166,
    /// time telling item record kind (167), identified by its consuming handler.
    TimeTellingItem = 167,
    /// knowledge record kind (168), identified by its consuming handler.
    Knowledge = 168,
    /// flee action record kind (169), identified by its consuming handler.
    FleeAction = 169,
    /// weakness record kind (170), identified by its consuming handler.
    Weakness = 170,
    /// clumsiness record kind (171), identified by its consuming handler.
    Clumsiness = 171,
    /// succuming record kind (172), identified by its consuming handler.
    Succuming = 172,
    /// stupidity record kind (173), identified by its consuming handler.
    Stupidity = 173,
    /// irrationality record kind (174), identified by its consuming handler.
    Irrationality = 174,
    /// ugliness record kind (175), identified by its consuming handler.
    Ugliness = 175,
    /// slowness record kind (176), identified by its consuming handler.
    Slowness = 176,
    /// fog cloud record kind (177), identified by its consuming handler.
    FogCloud = 177,
    /// armour record kind (1034), identified by its consuming handler.
    Armour = 1034,
    /// resistance stat record kind (1051), identified by its consuming handler.
    ResistanceStat = 1051,
    /// map field record kind (1065), identified by its consuming handler.
    MapField = 1065,
    /// creature disguise record kind (1085), identified by its consuming handler.
    CreatureDisguise = 1085,
    /// actor regeneration tick record kind (1113), identified by its consuming handler.
    ActorRegenerationTick = 1113,
    /// see in dark record kind (1115), identified by its consuming handler.
    SeeInDark = 1115,
    /// blocks cell record kind (1116), identified by its consuming handler.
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

    /// Pack this action identity into the high-bit form stored in live effect
    /// records. Catalog data keeps the alternatives separate; this conversion
    /// is only for mutable records that preserve the recovered representation.
    pub(crate) const fn record_kind(self) -> EffectKind {
        (1 << 15) | self.id()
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
    /// tag 0: unnamed stacking/trigger family compared directly by gameplay rules.
    None = 0,
    /// reserved family word (1), present only on innate actor grants of effect kinds 125 and 164; no translated rule compares it.
    /// Catalog contexts: holy aura, unholy aura.
    ReservedInnateEffectFamily = 1,
    /// tag 1001: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: accuracy, aid enemy, amplify damage, blind monster, breathe water, charisma, clumsiness, constitution, dexterity, displacement, fly, hallucination, intelligence, invisibility, irrationality, knowledge, levitate, protection, resist cold, resist fear, resist heat, resist lightning, resist paralyze, resist sleep, resist stun, see invisible, see in dark, see through walls, shield enemy, slowness, speed, strength, stupidity, succuming, teleport control, ugliness, unmask monster, vulnerability, walk through walls, weakness, wisdom, actor curse.
    OnWear = 1001,
    /// tag 1002: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: accuracy, aid enemy, amplify damage, blind monster, breathe water, charisma, clumsiness, constitution, dexterity, displacement, fly, hallucination, intelligence, invisibility, irrationality, knowledge, levitate, protection, resist cold, resist fear, resist heat, resist lightning, resist paralyze, resist sleep, resist stun, see invisible, see in dark, see through walls, shield enemy, slowness, speed, strength, stupidity, succuming, teleport control, ugliness, unmask monster, vulnerability, walk through walls, weakness, wisdom, actor curse.
    OnTakeOff = 1002,
    /// tag 1003: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: accuracy, aid enemy, amplify damage, blind monster, fly, mastery, see through walls, shield enemy, unmask monster, vulnerability, walk through walls, weakness, actor curse.
    FastenedItem = 1003,
    /// tag 1004: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: accuracy, aid enemy, amplify damage, blind monster, fly, make item light source, mastery, see through walls, shield enemy, unmask monster, vulnerability, walk through walls, weakness, actor curse, time telling item.
    OnPickUp = 1004,
    /// tag 1005: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: closed door collision, hazard trigger.
    OnOperate = 1005,
    /// tag 1006: unnamed stacking/trigger family compared directly by gameplay rules.
    Departure = 1006,
    /// tag 1008: unnamed stacking/trigger family compared directly by gameplay rules.
    EntityArrival = 1008,
    /// tag 1009: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: active cell value.
    Arrival = 1009,
    /// generated item-property action family (1010).
    /// Catalog contexts: detect item, detect monster, enchant armor class, enchant to dam, enchant to hit, identify item, magic mapping, make item light source, paralyze, recharging, restore mana, summon demon, teleportation, teleport group, rumor source.
    ItemPropertyAction = 1010,
    /// innate actor-action family (1011).
    /// Catalog contexts: acid cloud, alchemy, bite, blind monster, burning, charm monster, claw, clone self, cold ball, concussion, confusion, crush, curse, drown monster, entangle, fear, fireball, fire bolt, fog cloud, hallucination, jump to target, levitate, life suck, lightning ball, lightning bolt, line of cold, magic missle, make item dark source, make item light source, monster fly, monster land, monster pray, move to target, paralyze, phase door, poison, poison cloud, possess monster, random move, run away, shopkeeper, silence, slime, spray web, steal, sting, stink, stink cloud, stone touch, strike, summon demon, summon undead, telekinese object, teleportation, teleport to me, tentacle strike, throw monster, vampregain, vamptobat, vamptowolf, creature disguise, none.
    InnateActorAction = 1011,
    /// tag 1016: unnamed stacking/trigger family compared directly by gameplay rules.
    ItemOperate = 1016,
    /// tag 1020: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: air elemental control, cold ball, confusion, dispell magic, earth elemental control, exorcise, fireball, fire bolt, fire elemental control, fog cloud, heal, invisibility, line of cold, line of fire, line of lightning, make wall, poison cloud, protect from evil, protect from good, purify, remove curse, see invisible, silence, smoke cloud, spray web, stink cloud, summon demon, tame monster, teleportation, teleport group, tunnelling, walk through walls, water elemental control.
    OnRead = 1020,
    /// tag 1021: unnamed stacking/trigger family compared directly by gameplay rules.
    BeforePickUp = 1021,
    /// tag 1022: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: actor regeneration tick.
    PreActionPhase = 1022,
    /// tag 1023: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: food, hallucination, invisibility, poison, see invisible, spoiled item.
    ItemUse = 1023,
    /// tag 1026: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: concussion, fire bolt, heal, lightning bolt, line of cold, paralyze, slay dragon, slay evil, slay good, poison finisher, poison item companion.
    ItemImpact = 1026,
    /// tag 1029: unnamed stacking/trigger family compared directly by gameplay rules.
    TouchPrimary = 1029,
    /// tag 1030: unnamed stacking/trigger family compared directly by gameplay rules.
    Strength = 1030,
    /// tag 1032: unnamed stacking/trigger family compared directly by gameplay rules.
    ToHitBonus = 1032,
    /// tag 1033: unnamed stacking/trigger family compared directly by gameplay rules.
    DamageBonus = 1033,
    /// tag 1034: unnamed stacking/trigger family compared directly by gameplay rules.
    ArmourOrPower = 1034,
    /// tag 1035: unnamed stacking/trigger family compared directly by gameplay rules.
    TouchSecondary = 1035,
    /// tag 1038: unnamed stacking/trigger family compared directly by gameplay rules.
    TouchResistance = 1038,
    /// tag 1040: unnamed stacking/trigger family compared directly by gameplay rules.
    Seeing = 1040,
    /// tag 1041: unnamed stacking/trigger family compared directly by gameplay rules.
    TargetToHitModifier = 1041,
    /// tag 1042: unnamed stacking/trigger family compared directly by gameplay rules.
    EffectProtection = 1042,
    /// tag 1043: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: active cell value, concealed item, door guard.
    FieldUpkeep = 1043,
    /// tag 1044: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: wandering.
    ActionPhase = 1044,
    /// tag 1047: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: demon control, fireball, fire bolt, lightning bolt, line of cold, line of fire, throw item, tunnelling.
    TaughtSpell = 1047,
    /// tag 1048: unnamed stacking/trigger family compared directly by gameplay rules.
    Pace = 1048,
    /// tag 1049: unnamed stacking/trigger family compared directly by gameplay rules.
    ItemRelease = 1049,
    /// tag 1051: unnamed stacking/trigger family compared directly by gameplay rules.
    Intelligence = 1051,
    /// tag 1052: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: blind monster, charisma, clumsiness, confusion, constitution, cure blindness, cure poison, detect item, detect monster, dexterity, hallucination, intelligence, irrationality, knowledge, paralyze, poison, resist cold, resist fear, resist heat, resist lightning, resist sleep, see in dark, slowness, speed, strength, stupidity, succuming, ugliness, weakness, wisdom.
    ItemShatter = 1052,
    /// tag 1054: unnamed stacking/trigger family compared directly by gameplay rules.
    Dexterity = 1054,
    /// tag 1118: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: acid cloud, cold ball, fireball, smoke cloud, teleportation, teleport group, trap door, water pool, active cell value, cell value, hazard.
    MapField = 1118,
    /// tag 1119: unnamed stacking/trigger family compared directly by gameplay rules.
    /// Catalog contexts: concussion, trap door, hazard.
    PostTrigger = 1119,
    /// tag 1120: unnamed stacking/trigger family compared directly by gameplay rules.
    Wisdom = 1120,
    /// tag 1121: unnamed stacking/trigger family compared directly by gameplay rules.
    Constitution = 1121,
    /// tag 1122: unnamed stacking/trigger family compared directly by gameplay rules.
    Charisma = 1122,
    /// tag 1124: unnamed stacking/trigger family compared directly by gameplay rules.
    SpellLibrary = 1124,
}

impl EffectTagId {
    /// Return the exact family word stored in a live effect record.
    pub(crate) const fn id(self) -> EffectTag {
        self as EffectTag
    }
}
