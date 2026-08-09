# Spell reference

These are all actions present in either the arcane or divine spell lists. Shared spells appear once and show both traditions. The image is the exact travelling or area-effect symbol from the action definition. A black cell is meaningful: that spell has no persistent map glyph and resolves directly or through its handler.

`Level` is the spell's required spell level, `mana` is paid when casting succeeds, and `action cost` feeds the turn scheduler. `Strength` and `duration scale` are definition inputs whose final effect can be modified by caster level, resistance, and the action handler.

| Picture | ID | Spell | Tradition | Level | Mana | Action cost | Effect | Target handling | Duration or gate | Status text |
|---|---:|---|---|---:|---:|---:|---|---|---|---|
| <img src="../assets/player-guide/spells/action-00-magic-mapping.svg" width="60" height="69" alt="magic mapping"> | 0 |  magic mapping | Arcane | 1 | 1 | 1 | Reveals dungeon geography on the map. | cell or self | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-01-detect-item.svg" width="60" height="69" alt="detect item"> | 1 |  detect item | Arcane | 1 | 1 | 1 | Reveals item locations. | cell or self | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-02-detect-food.svg" width="60" height="69" alt="detect food"> | 2 |  detect food | Arcane and divine | 1 | 1 | 1 | Reveals edible items. | cell or self | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-03-detect-monster.svg" width="60" height="69" alt="detect monster"> | 3 |  detect monster | Arcane and divine | 1 | 1 | 1 | Reveals creature locations. | cell or self | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-04-detect-traps.svg" width="60" height="69" alt="detect traps"> | 4 |  detect traps | Arcane and divine | 1 | 1 | 1 | Reveals concealed traps. | cell or self | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-05-magic-missle.svg" width="60" height="69" alt="magic missle"> | 5 |  magic missle | Arcane | 1 | 2 | 1 | Fires a magical projectile at one creature. | creature | duration scale 4 | — |
| <img src="../assets/player-guide/spells/action-06-bless.svg" width="60" height="69" alt="bless"> | 6 |  bless | Divine | 1 | 1 | 1 | Applies the blessed condition. | creature | instant or handler-controlled | blessed |
| <img src="../assets/player-guide/spells/action-07-curse.svg" width="60" height="69" alt="curse"> | 7 |  curse | Divine | 1 | 1 | 1 | Applies the cursed condition. | creature | instant or handler-controlled | cursed |
| <img src="../assets/player-guide/spells/action-08-die-command.svg" width="60" height="69" alt="die command"> | 8 |  die command | Divine | 1 | 1 | 1 | Attempts to kill one creature by command. | creature | duration scale 3 | dead |
| <img src="../assets/player-guide/spells/action-09-halt-command.svg" width="60" height="69" alt="halt command"> | 9 |  halt command | Divine | 1 | 1 | 1 | Attempts to hold one creature in place. | creature | duration scale 10 | held |
| <img src="../assets/player-guide/spells/action-10-quit-command.svg" width="60" height="69" alt="quit command"> | 10 |  quit command | Divine | 1 | 1 | 1 | Suppresses one creature's motivation to act. | creature | duration scale 5 | unmotivated |
| <img src="../assets/player-guide/spells/action-11-charm-monster.svg" width="60" height="69" alt="charm monster"> | 11 |  charm monster | Divine | 1 | 2 | 1 | Temporarily charms one creature. | creature | duration scale 500 | charmed |
| <img src="../assets/player-guide/spells/action-14-create-water.svg" width="60" height="69" alt="create water"> | 14 |  create water | Divine | 1 | 1 | 1 | Creates water at the chosen location. | cell or self | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-20-freeze.svg" width="60" height="69" alt="freeze"> | 20 |  freeze | Divine | 1 | 2 | 2 | Freezes a creature or item. | creature or item | duration scale 10 | frozen |
| <img src="../assets/player-guide/spells/action-21-accuracy.svg" width="60" height="69" alt="accuracy"> | 21 |  accuracy | Arcane | 2 | 3 | 3 | Temporarily improves accuracy. | creature | duration scale 10 | accurate |
| <img src="../assets/player-guide/spells/action-22-amplify-damage.svg" width="60" height="69" alt="amplify damage"> | 22 |  amplify damage | Arcane | 2 | 3 | 3 | Temporarily improves damage. | creature | duration scale 10 | lethal |
| <img src="../assets/player-guide/spells/action-23-protection.svg" width="60" height="69" alt="protection"> | 23 |  protection | Arcane | 2 | 3 | 3 | Temporarily improves protection. | creature | duration scale 10 | protected |
| <img src="../assets/player-guide/spells/action-24-displacement.svg" width="60" height="69" alt="displacement"> | 24 |  displacement | Arcane | 2 | 3 | 3 | Makes a creature harder to hit. | creature | duration scale 10 | elusive |
| <img src="../assets/player-guide/spells/action-25-transcription.svg" width="60" height="69" alt="transcription"> | 25 |  transcription | Arcane and divine | 2 | 7 | 7 | Copies a spell into a spellbook page. | creature | duration scale 10 | — |
| <img src="../assets/player-guide/spells/action-26-weave-spell.svg" width="60" height="69" alt="weave spell"> | 26 |  weave spell | Arcane and divine | 2 | 10 | 7 | Combines spell effects through the spell-weaving system. | creature | duration scale 20 | — |
| <img src="../assets/player-guide/spells/action-27-mend-item.svg" width="60" height="69" alt="mend item"> | 27 |  mend item | Arcane | 2 | 7 | 9 | Repairs an item's condition. | item | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-28-lightning-bolt.svg" width="60" height="69" alt="lightning bolt"> | 28 |  lightning bolt | Arcane | 2 | 3 | 3 | Fires a lightning projectile. | creature | duration scale 6 | — |
| <img src="../assets/player-guide/spells/action-29-poison.svg" width="60" height="69" alt="poison"> | 29 |  poison | Divine | 2 | 5 | 3 | Poisons a creature or item. | creature or item | instant or handler-controlled | poisoned |
| <img src="../assets/player-guide/spells/action-30-resist-poison.svg" width="60" height="69" alt="resist poison"> | 30 |  resist poison | Arcane and divine | 2 | 3 | 3 | Grants temporary poison resistance. | creature | duration scale 20 | poison resistant |
| <img src="../assets/player-guide/spells/action-31-stun.svg" width="60" height="69" alt="stun"> | 31 |  stun | Arcane and divine | 2 | 3 | 3 | Stuns one creature. | creature | duration scale 5 | stunned |
| <img src="../assets/player-guide/spells/action-32-smoke-cloud.svg" width="60" height="69" alt="smoke cloud"> | 32 |  smoke cloud | Arcane and divine | 2 | 4 | 3 | Creates an obscuring, harmful smoke field. | creature and cell | duration scale 10 | — |
| <img src="../assets/player-guide/spells/action-33-phase-door.svg" width="60" height="69" alt="phase door"> | 33 |  phase door | Arcane | 2 | 4 | 3 | Moves the target through intervening terrain. | creature | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-34-spoil-food.svg" width="60" height="69" alt="spoil food"> | 34 |  spoil food | Divine | 2 | 3 | 3 | Spoils edible food. | item | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-35-turn-undead.svg" width="60" height="69" alt="turn undead"> | 35 |  turn undead | Divine | 2 | 3 | 3 | Repels or harms undead creatures. | creature | duration scale 8 | — |
| <img src="../assets/player-guide/spells/action-36-cure-poison.svg" width="60" height="69" alt="cure poison"> | 36 |  cure poison | Divine | 2 | 7 | 3 | Removes poison. | creature | duration scale 8 | — |
| <img src="../assets/player-guide/spells/action-37-heal.svg" width="60" height="69" alt="heal"> | 37 |  heal | Divine | 2 | 5 | 5 | Restores hit points. | creature | duration scale 8 | — |
| <img src="../assets/player-guide/spells/action-38-fire-bolt.svg" width="60" height="69" alt="fire bolt"> | 38 |  fire bolt | Arcane | 3 | 6 | 5 | Fires a bolt of flame. | creature | duration scale 8 | — |
| <img src="../assets/player-guide/spells/action-39-paralyze.svg" width="60" height="69" alt="paralyze"> | 39 |  paralyze | Arcane and divine | 3 | 6 | 5 | Paralyzes one creature. | creature | duration scale 5 | paralyzed |
| <img src="../assets/player-guide/spells/action-40-make-item-light-source.svg" width="60" height="69" alt="make item light source"> | 40 |  make item light source | Arcane and divine | 3 | 4 | 5 | Turns an item into a light source. | item and cell | duration scale 1500 | increase |
| <img src="../assets/player-guide/spells/action-41-make-item-dark-source.svg" width="60" height="69" alt="make item dark source"> | 41 |  make item dark source | Arcane and divine | 3 | 4 | 5 | Turns an item into a darkness source. | item and cell | duration scale 1000 | dim |
| <img src="../assets/player-guide/spells/action-43-purify.svg" width="60" height="69" alt="purify"> | 43 |  purify | Divine | 3 | 4 | 5 | Purifies an item. | item | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-44-unpurify.svg" width="60" height="69" alt="unpurify"> | 44 |  unpurify | Divine | 3 | 4 | 5 | Makes an item impure. | item | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-45-unmask-monster.svg" width="60" height="69" alt="unmask monster"> | 45 |  unmask monster | Arcane and divine | 3 | 6 | 5 | Reveals a creature's disguised form. | creature | duration scale 20 | incisive |
| <img src="../assets/player-guide/spells/action-46-silence.svg" width="60" height="69" alt="silence"> | 46 |  silence | Arcane | 3 | 4 | 5 | Creates a field in which spells and speech fail. | cell or self | duration scale 10 | silenced |
| <img src="../assets/player-guide/spells/action-49-holy.svg" width="60" height="69" alt="holy"> | 49 |  holy | Divine | 4 | 6 | 7 | Makes a target holy. | creature or item | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-50-unholy.svg" width="60" height="69" alt="unholy"> | 50 |  unholy | Divine | 4 | 6 | 7 | Makes a target unholy. | item | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-51-prayer.svg" width="60" height="69" alt="prayer"> | 51 |  prayer | Divine | 4 | 7 | 7 | Invokes a divine prayer effect. | creature | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-52-cursed.svg" width="60" height="69" alt="cursed'"> | 52 |  cursed' | Divine | 4 | 6 | 7 | Places a curse on the target. | item | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-53-remove-curse.svg" width="60" height="69" alt="remove curse"> | 53 |  remove curse | Divine | 4 | 7 | 7 | Removes a curse. | item | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-54-identify-item.svg" width="60" height="69" alt="identify item"> | 54 |  identify item | Arcane | 4 | 7 | 7 | Identifies an item's true properties. | item | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-55-line-of-cold.svg" width="60" height="69" alt="line of cold"> | 55 |  line of cold | Arcane | 4 | 9 | 9 | Projects cold through a line of cells. | creature | duration scale 8 | — |
| <img src="../assets/player-guide/spells/action-56-line-of-fire.svg" width="60" height="69" alt="line of fire"> | 56 |  line of fire | Arcane | 4 | 9 | 9 | Projects fire through a line of cells. | creature or item | duration scale 8 | — |
| <img src="../assets/player-guide/spells/action-57-line-of-lightning.svg" width="60" height="69" alt="line of lightning"> | 57 |  line of lightning | Arcane | 4 | 9 | 9 | Projects lightning through a line of cells. | creature | duration scale 8 | — |
| <img src="../assets/player-guide/spells/action-58-detect-evil.svg" width="60" height="69" alt="detect evil"> | 58 |  detect evil | Divine | 4 | 7 | 9 | Reveals evil-aligned creatures or effects. | creature | duration scale 10 | evil |
| <img src="../assets/player-guide/spells/action-59-detect-good.svg" width="60" height="69" alt="detect good"> | 59 |  detect good | Divine | 4 | 7 | 9 | Reveals good-aligned creatures or effects. | creature | duration scale 10 | good |
| <img src="../assets/player-guide/spells/action-60-tunnelling.svg" width="60" height="69" alt="tunnelling"> | 60 |  tunnelling | Arcane | 4 | 5 | 9 | Excavates a path through diggable terrain. | cell or self | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-64-teleportation.svg" width="60" height="69" alt="teleportation"> | 64 |  teleportation | Arcane | 5 | 10 | 9 | Teleports one target. | creature or item | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-65-invisibility.svg" width="60" height="69" alt="invisibility"> | 65 |  invisibility | Arcane | 5 | 10 | 9 | Makes a creature invisible. | creature | duration scale 20 | invisible |
| <img src="../assets/player-guide/spells/action-66-see-invisible.svg" width="60" height="69" alt="see invisible"> | 66 |  see invisible | Arcane and divine | 5 | 10 | 9 | Allows a creature to see invisible targets. | creature | duration scale 20 | able to see invisible |
| <img src="../assets/player-guide/spells/action-67-protect-from-evil.svg" width="60" height="69" alt="protect from evil"> | 67 |  protect from evil | Divine | 5 | 7 | 9 | Protects against evil opponents or effects. | creature | duration scale 10 | — |
| <img src="../assets/player-guide/spells/action-68-protect-from-good.svg" width="60" height="69" alt="protect from good"> | 68 |  protect from good | Divine | 5 | 7 | 9 | Protects against good opponents or effects. | creature | duration scale 10 | — |
| <img src="../assets/player-guide/spells/action-69-dispell-magic.svg" width="60" height="69" alt="dispell magic"> | 69 |  dispell magic | Arcane | 5 | 7 | 9 | Dispels active magic. | item | duration scale 10 | — |
| <img src="../assets/player-guide/spells/action-70-paralyze-area.svg" width="60" height="69" alt="paralyze area"> | 70 |  paralyze area | Arcane and divine | 6 | 12 | 10 | Paralyzes creatures in an area. | creature | duration scale 10 | paralyzed |
| <img src="../assets/player-guide/spells/action-72-remove-fear.svg" width="60" height="69" alt="remove fear"> | 72 |  remove fear | Arcane and divine | 6 | 10 | 10 | Removes fear. | creature | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-74-water-pool.svg" width="60" height="69" alt="water pool"> | 74 |  water pool | Divine | 6 | 10 | 10 | Creates a persistent pool of water. | creature and cell | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-76-see-in-dark.svg" width="60" height="69" alt="see in dark"> | 76 |  see in dark | Arcane and divine | 6 | 10 | 10 | Grants sight in darkness. | creature | duration scale 300 | infra-sensitive |
| <img src="../assets/player-guide/spells/action-77-telekinese-object.svg" width="60" height="69" alt="telekinese object"> | 77 |  telekinese object | Arcane | 6 | 10 | 10 | Moves an item without carrying it. | handler-defined | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-78-tame-monster.svg" width="60" height="69" alt="tame monster"> | 78 |  tame monster | Arcane and divine | 7 | 12 | 15 | Attempts to make a creature a follower. | creature | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-79-fireball.svg" width="60" height="69" alt="fireball"> | 79 |  fireball | Arcane | 7 | 12 | 15 | Creates an expanding ball of fire. | cell or self | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-80-lightning-ball.svg" width="60" height="69" alt="lightning ball"> | 80 |  lightning ball | Arcane | 7 | 12 | 15 | Creates an expanding ball of lightning. | cell or self | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-81-cold-ball.svg" width="60" height="69" alt="cold ball"> | 81 |  cold ball | Arcane | 7 | 12 | 15 | Creates an expanding ball of cold. | cell or self | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-82-summon-monster.svg" width="60" height="69" alt="summon monster"> | 82 |  summon monster | Arcane | 7 | 16 | 20 | Summons a monster. | handler-defined | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-83-cure-blindness.svg" width="60" height="69" alt="cure blindness"> | 83 |  cure blindness | Divine | 7 | 10 | 15 | Removes blindness. | creature | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-84-exorcise.svg" width="60" height="69" alt="exorcise"> | 84 |  exorcise | Divine | 7 | 12 | 20 | Expels hostile spiritual influence. | creature | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-85-fly.svg" width="60" height="69" alt="fly"> | 85 |  fly | Arcane | 7 | 10 | 15 | Grants flight. | creature | duration scale 20 | airborne |
| <img src="../assets/player-guide/spells/action-86-detect-magic.svg" width="60" height="69" alt="detect magic"> | 86 |  detect magic | Arcane and divine | 7 | 9 | 15 | Reveals magical items or effects. | cell or self | instant or handler-controlled | — |
| <img src="../assets/player-guide/spells/action-87-levitate.svg" width="60" height="69" alt="levitate"> | 87 |  levitate | Arcane | 7 | 9 | 15 | Grants levitation. | creature | duration scale 20 | buoyant |
| <img src="../assets/player-guide/spells/action-88-teleport-group.svg" width="60" height="69" alt="teleport group"> | 88 |  teleport group | Arcane and divine | 7 | 12 | 15 | Teleports the caster's group. | handler-defined | instant or handler-controlled | — |

## Tradition order

The spellbook menus preserve the following original ordering.

### Arcane

1. magic mapping (action 0)
2. detect item (action 1)
3. detect food (action 2)
4. detect monster (action 3)
5. detect traps (action 4)
6. magic missle (action 5)
7. accuracy (action 21)
8. amplify damage (action 22)
9. protection (action 23)
10. displacement (action 24)
11. transcription (action 25)
12. weave spell (action 26)
13. mend item (action 27)
14. lightning bolt (action 28)
15. resist poison (action 30)
16. stun (action 31)
17. smoke cloud (action 32)
18. phase door (action 33)
19. fire bolt (action 38)
20. paralyze (action 39)
21. make item light source (action 40)
22. make item dark source (action 41)
23. unmask monster (action 45)
24. silence (action 46)
25. identify item (action 54)
26. line of cold (action 55)
27. line of fire (action 56)
28. line of lightning (action 57)
29. tunnelling (action 60)
30. teleportation (action 64)
31. invisibility (action 65)
32. see invisible (action 66)
33. dispell magic (action 69)
34. paralyze area (action 70)
35. remove fear (action 72)
36. see in dark (action 76)
37. telekinese object (action 77)
38. tame monster (action 78)
39. fireball (action 79)
40. lightning ball (action 80)
41. cold ball (action 81)
42. summon monster (action 82)
43. fly (action 85)
44. detect magic (action 86)
45. levitate (action 87)
46. teleport group (action 88)

### Divine

1. detect monster (action 3)
2. detect traps (action 4)
3. detect food (action 2)
4. bless (action 6)
5. curse (action 7)
6. die command (action 8)
7. halt command (action 9)
8. quit command (action 10)
9. charm monster (action 11)
10. create water (action 14)
11. freeze (action 20)
12. transcription (action 25)
13. weave spell (action 26)
14. resist poison (action 30)
15. stun (action 31)
16. smoke cloud (action 32)
17. spoil food (action 34)
18. turn undead (action 35)
19. poison (action 29)
20. cure poison (action 36)
21. heal (action 37)
22. paralyze (action 39)
23. make item light source (action 40)
24. make item dark source (action 41)
25. unmask monster (action 45)
26. purify (action 43)
27. unpurify (action 44)
28. holy (action 49)
29. unholy (action 50)
30. prayer (action 51)
31. cursed' (action 52)
32. remove curse (action 53)
33. detect evil (action 58)
34. detect good (action 59)
35. see invisible (action 66)
36. protect from evil (action 67)
37. protect from good (action 68)
38. paralyze area (action 70)
39. remove fear (action 72)
40. water pool (action 74)
41. see in dark (action 76)
42. tame monster (action 78)
43. detect magic (action 86)
44. cure blindness (action 83)
45. exorcise (action 84)
46. teleport group (action 88)
