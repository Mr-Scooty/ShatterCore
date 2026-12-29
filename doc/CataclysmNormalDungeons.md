# Five normal Cataclysm dungeons in build 15595

Queue for each dungeon on normal. At level 84 or 85, an average item level of 305 covers all five. Try playing damage with a bot tank. Keep `AiPlayerbot.ApplyInstanceStrategies = 1` on the playerbots branch. Bots use their assigned roles and learned spells. Be ready to help with interrupts or switches.

| Dungeon | Levels | Minimum item level | Map | Completion boss |
| --- | --- | --- | --- | --- |
| The Stonecore | 81–85 | 272 | 725 | High Priestess Azil |
| The Vortex Pinnacle | 81–85 | 272 | 657 | Asaad |
| Halls of Origination | 84–85 | 305 | 644 | Rajh |
| Lost City of the Tol'vir | 84–85 | 305 | 755 | Siamat |
| Grim Batol | 84–85 | 305 | 670 | Erudax |

Check that each boss can die once its protected phases end, including at 1 HP. Expect one roll from the normal equipment pool, or two from the completion boss. Quest items, rare mounts and Darkmoon artifacts have separate conditions. Try a wipe during a phase change, then check the room, doors, adds and auras on the next pull. Finish the quests before leaving the group.

## The Stonecore

From level 82, take **Twilight Documents** (28815) from Earthwarden Yrsa. Pick up the documents after Millhouse's last stand and take **Followers and Leaders** (28814) before clearing the last room. If you have **Wayward Child** (28824) from Therazane, check Ozruk credit.

- **Corborus** should break through the wall, burrow and charge across the room. Check that the bots dodge the barrage and turn to the borers while he is underground.
- **Slabhide** should take flight, drop rocks and land. Check that bots leave rock shadows and lava. Check the shortcut after the kill.
- **Ozruk** should cast Ground Slam and Shatter. Bots should back out before the spikes explode. They can also jump Quake and target sentries in the tunnel.
- **High Priestess Azil** should lift her victim with Force Grip unless interrupted. Watch for three shard throws during the shield phase. Check credit for Azil and all 101 followers.

## The Vortex Pinnacle

From level 82, speak to Itesh. Hand in 28845 if you have it. Take **A Long Way from Home** (28779) before Ertan and **Vengeance for Orsis** (28760) before Asaad. Take the slipstreams first so the bots can follow.

- **Grand Vizier Ertan** should draw the cyclones in and send them back out. Loot the heart. On the bridge, a bot with a ranged attack can quiet each Howling Gale.
- **Altairus** should change the wind direction. Compare the visual wind with the upwind buff and watch for bots moving as it changes. Check both [anti-magic pyramid pulls](https://glowberry.wordpress.com/dungeon-guides/the-vortex-pinnacle/) on the next stretch. A bot tank should pull the pack back towards the cleared ramp.
- **Asaad** should mark a triangle. Step inside before Supremacy of the Storm. Check that the bots shelter too and that the Skyfall Stars can die.

## Halls of Origination

Bring **The Heart of the Matter** (28654) from the [Uldum story](Uldum.md). After Anhuur, turn it in to Brann and accept 28746 before starting the vault event. Let the bots step onto the lift before selecting a floor.

- **Temple Guardian Anhuur** shields twice. Damage bots should jump down and use the two beacons. Interrupt the hymn once both are off.
- **Earthrager Ptah** should scatter into scarabs and horrors at half health. Kill the wave to bring him back. Try a camel on this pull.
- **Anraphet** should activate after Brann's event and the four elemental wardens. Check the water bubble and the beam patches. Wait for Brann in the control room, then pick up 28753.
- **Isiset** should split twice. Bots should look away from Supernova and concentrate on one image per split.
- **Ammunae** should grow pods. Kill them promptly and avoid clouds left by dead spores.
- **Setesh** should open portals. Watch the tank take the sentinel and damage bots switch to seekers and wurms.
- **Rajh** should spend energy and recharge in the middle. Interrupt his orb and leap when possible. Save him for last to check all four kills for Brann, then visit the top floor.

## Lost City of the Tol'vir

Take 28781 and 28783 from Captain Hadan. Kill both Oathsworn Captains. The three ground encounters can be done in different orders.

- **General Husam** should throw players, place traps and send out Shockwaves. A tank returning to melee near a pillar should keep the fight going.
- **Lockmaw** should call crocolisks to the marked player. Avoid Augh's whirlwind. Augh retreats on normal.
- **High Prophet Barim** should pull the party into Repentance at half health. Kill the Harbinger of Darkness and check that everyone returns together.
- **Siamat** becomes accessible after all three ground encounters. Enter a wind tunnel first. Kill all three Servants, then check that the party stays on the platform during Wailing Winds and can reach Siamat again.

## Grim Batol

Take 28852, 28853 and 28854 at the entrance. For the bombing run, break the nets and board a freed red drake. The bots should join, bomb packs and land with you. Check shared credit for 30 troggs and 15 Twilight troops. Skipping the flight should still allow the four encounters.

- **General Umbriss** should aim Blitz and Ground Siege. Watch the bots dodge, kill troggs and switch back for Frenzy.
- **Forgemaster Throngus** uses three weapons in random order. Check flanking during shield, kiting during mace and avoidance of falling rocks.
- **Drahga Shadowburner** should mount Valiona at 30%. Kite the fixated spirit. Attack Valiona until she retreats, then finish Drahga and loot the missive.
- **Erudax** should create a safe eye for Shadow Gale. Afterward, slow and kill the single Faceless Corruptor before it reaches the eggs. Interrupt its heal if it survives.

## Evidence and open checks

Queue levels come from `LFGDungeons.dbc`, gear limits from `lfg_dungeon_template` and boss loot from `JournalEncounterItem.dbc`. The following decisions are worth checking against any surviving logs from the original client.

- The [contemporary quest report](https://www.wowhead.com/cata/quest=28760/vengeance-for-orsis) describes receiving 28760 by sharing without visiting Uldum. The implementation also allows direct pickup from Itesh. The [Minister of Air report](https://www.wowhead.com/npc=45930/minister-of-air) describes targets changing during Lightning Lash. Each pulse currently selects one engaged enemy.
- Rajh's leap spends 10 energy per spell 87653. The journal says 20. Ammunae's pods increase damage and attack speed (75657). The journal marks the heal (89123 and 89124) as heroic.
- The [4.0.6 notes](https://www.wowhead.com/news/patch-4-0-6-now-available-on-live-servers-182117?page=2) list 30 Justice Points. Umbriss uses 35 to match the other 14 normal bosses in the level 84 queue tier and the [Cataclysm preservation records](https://github.com/The-Cataclysm-Preservation-Project/Cataclysm-Documentations/blob/master/Currencies.md).
- Some pack cooldowns and add delays are estimates. To report a discrepancy, include the NPC entry, party roles, location, phase and whether the group had wiped or rejoined. Client visuals, vehicle controls and live party movement need in-game checks.
