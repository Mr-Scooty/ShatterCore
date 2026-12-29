# Uldum quest audit for 4.3.4, build 15595

The world database lists 117 quest IDs under Uldum (5034). **112 are playable**. All 112 reached a successful hand-in in server tests. Five records are obsolete or unfinished. The two versions of *Be Prepared* are alternatives for either faction, so a single character can turn in at most 111 different IDs in that category.

The rest of the audit covers quests filed elsewhere that bring a player into Uldum, continue the story, open the dungeons or control a phase. Counts are per database ID. *Fire From the Sky* has a story version and a daily. Faction pairs also have separate IDs.

| Scope | Added | Fixed | Existing | Inactive |
| --- | ---: | ---: | ---: | ---: |
| Uldum (5034) | 52 | 42 | 18 | 5 |
| Three outdoor quests filed under Kalimdor | 3 | 0 | 0 | 0 |
| Optional routes to the caravan | 4 | 14 | 0 | 0 |
| Dungeon introductions and quests | 2 | 4 | 3 | 0 |
| Hidden oasis tracking quest | 1 | 0 | 0 | 0 |
| Obsolete records outside Uldum | 0 | 0 | 0 | 4 |
| **Total** | **62** | **60** | **21** | **9** |

**Added** means a required event, actor, phase or interaction was missing. Many already had quest text and objectives. **Fixed** means a partial implementation needed corrections. **Existing** means the objective and hand-in worked without quest-specific changes. **Inactive** records stay out of the playable chains. The final count is 142 player-facing quests, one hidden tracker and nine inactive records.

The level 49 Tanaris quests about the Antechamber of Uldum, the separate level 85 *Elemental Bonds* campaign and the holiday quests for *Love is in the Air* have their own storylines. They are outside these totals.

## Testing in game

Use a fresh level 83 or higher character who can fly in Kalimdor. Rebuild the server and apply pending world updates using your usual updater. The 68 migrations for this work run from `2026_12_28_07_world.sql` through `2026_12_29_56_world.sql` in [sql/updates/world/4.3.4](../sql/updates/world/4.3.4). Avoid marking quests complete with GM commands during a story run. Several scenes require earlier rewards, items or the normal accept event.

1. Pick up the command board introduction or use the Deepholm route below. Both lead to Adarrah in Tanaris. She also offers *Easy Money* directly. Click Lady Humps. Check the two camera transitions and the cage after the ambush.
2. Escape with Prince Nadun. In Ramkahen the council and Harrison Jones stories can progress alongside one another. The sections below group related quests. They do not prescribe a single route.
3. For the council, obtain all three votes, defend Nahom and complete all three siege preparations. Test letting King Phaoris land the last blow on Tekahn. At the Surveyors' Outpost, loot the communicator and check that both terminal assignments are required.
4. For Harrison, fly down the shaft behind him. Try one *Be Prepared* start per character. Loot the book from an officer at the airfield for *Efficient Excavations*. At Schnottz's Landing, finish both the escape and the captain kills before *Firing Squad*.
5. Complete Sullah's jobs, the Moon chamber and the first artillery quest. Verify the daily with the Weathered Nomad after turning in *See You on the Other Side!*. Continue to the temple, light three flares and open the coffer. Check that the oasis stays flooded after a relog.
6. In a group, compare quest credit and visibility on a character with the quest and one without it. Test skipping a scene, dismounting early, abandoning, accepting again and reconnecting. Check the vehicle controls and camera on an unmodified 15595 client. For a failed step, record the quest ID, last hand-in, group leader, whether anyone skipped, and which character saw the problem.

### Normal Dungeon Finder checks

For a single party to queue for all three, use level 84 or 85 characters with an average item level of at least 305. The outdoor story starts at 83. The levels below come from `LFGDungeons.dbc` and the gear requirements from `lfg_dungeon_template` in the world database. The full story runs entered each dungeon directly. Separate five-player runs used the Dungeon Finder.

| Dungeon | Queue levels | Minimum average item level | Quest checks |
| --- | ---: | ---: | --- |
| The Vortex Pinnacle | 81–85 | 272 | Turn in 28845 at the entrance. Accept 28779 before Ertan for the heart and 28760 before Asaad. |
| Lost City of the Tol’vir | 84–85 | 305 | Turn in 28870. Take 28781 and 28783. Kill both captains for 28781. Check access to Siamat after Husam, Lockmaw and Barim. |
| Halls of Origination | 84–85 | 305 | After Anhuur, turn in 28654 and take 28746 from Brann. Speak to him again after Anraphet for 28753. Defeat all four upper-floor guardians and check the final scene. |

## Evidence and limits

The reference build is the original Cataclysm client. The quest records, broadcast text, spell targets, vehicle seats, area triggers, terrain, models and encounter journal were checked against the supplied data. The supplied 4.3.4 Zygor routes and QuestCompletist list helped identify alternate starts and test the order. The [caravan timing notes](../sql/updates/WIP/uldum%20intro%20docu.txt) informed *Easy Money*. The [Uldum story index](https://warcraft.wiki.gg/wiki/Uldum_storyline) and the linked quest pages provided additional context. Timings and placements unavailable from the original data are estimates.

A human mage and an orc mage each completed the command board route and the Deepholm route on separate runs. Each run covered both outdoor storylines, the side quests and the three normal dungeons. The union of their hand-ins covered all 142 playable IDs. The Uldum achievement (4872) stayed locked at 104 qualifying rewards and unlocked at 105. The temple achievement (4961) followed its quest reward.

| Starting point | Introduction | Uldum IDs | Other outdoor | Dungeon | Total hand-ins |
| --- | ---: | ---: | ---: | ---: | ---: |
| Command board | 1 | 111 | 3 | 9 | 124 |
| Earthcaller Yevaa in Deepholm | 8 | 111 | 3 | 9 | 131 |

The server tests used isolated databases, synthetic characters, accelerated time, controlled movement and damage, extra player health and inventory space. The server processed the quest objectives, drops, accepts, hand-ins and achievements. Separate tests covered group credit, interruptions, failure and retry paths, and selected heroic encounters. Reapplying the 68 migrations to a fresh, updated copy of the world database left all 194 compared tables unchanged.

Additional checks on `main` matched each hand-in to one quest reward message from the server. One run saved and reloaded after 15 outdoor checkpoints. Two further runs, one with a human mage and one with an orc shaman, included the same 15 checkpoints and seven mid-event logouts each. The logouts interrupted the caravan, bomber flight, lion controls, defense of Nahom, Sullah's wagon and both artillery quests. Both characters returned to the expected restart positions, completed all seven events and received all 124 quest rewards.

On `playerbots`, a command board run and separate Dungeon Finder tests used the bot module with automatic logins disabled. The full travel cache exceeded the test host’s memory budget, so the tests limited it to the three dungeon maps.

Each normal dungeon had a separate test with five controlled characters. The test recorded the outdoor prerequisites and checked the queue’s level and gear restrictions. Each character picked up the introduction in Uldum and queued individually at level 85. The server matched one tank, one healer and three damage dealers. All five reached the same instance and the Dungeon Finder marked it complete for everyone. All five looted a heart from the same Ertan kill in The Vortex Pinnacle. In Halls of Origination, all five returned from Brann’s final camera sequence. The character database and outgoing reward messages both confirmed 45 hand-ins across the three parties.

Client camera angles, visual synchronization, autonomous bot behavior, pathfinding and encounter balance still need in-game testing.

## Optional routes to Tanaris

A and H denote Alliance and Horde versions, respectively. The command board is an alternative to the Deepholm route.

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 27952 A / 27953 H | The Explorers / The Reliquary | Fixed | Earthcaller Yevaa's faction introductions now work as optional leads. The outpost also offers the plot directly. |
| 27004 A / 27005 H | The Twilight Plot | Fixed | Tested loot, the Armsman, Crusher and Cryptomancer abilities, and both expedition hand-ins. Rowe now starts the Horde decryption quest. Combat timers are estimated. |
| 27006 A / 27008 H | Fly Over | Added | The Masters' Gate marker checks the flyover and awards the correct objective. Tested the full route from Yevaa to the caravan for both factions at level 83. |
| 27040 A / 27041 H | Decryption Made Easy | Fixed | Six one-time decryption engines use normal game object credit. The remote follow-up stays on the same faction route. |
| 27042 A / 27043 H | Fight Fire and Water and Air with... | Added | Removed duplicate and unkillable spawns. Tested three elemental kills, the five flame patches, Kaul's three deflections, curse and slow. Nearby party credit, unrelated bystander, travel out and back, recovery on the next kill, abandon and hand-in passed. Cast cadence and idle speech timing are estimated. |
| 27058 A / 27059 H | [The Wrong Sequence](https://www.wowhead.com/cata/quest=27058/the-wrong-sequence) | Fixed | Verified the controller gives group credit. All 16 pillar fires stayed hidden before sabotage and for the bystander. Both credited characters received impacts at 18 original trigger positions. The timing is estimated. Horde characters report to Belloc. |
| 28292 A / 28293 H | That's No Pyramid! | Fixed | Both capital reviewers accepted their faction's report and offered the caravan introduction. |
| 28295 A / 28296 H | Meetup with the Caravan | Fixed | Adarrah accepted both faction introductions, and the caravan no longer requires a breadcrumb before Easy Money. |
| 28557 H / 28558 A | Warchief's Command: Uldum! / Hero's Call: Uldum! | Fixed | The command board introductions share the destination with the capital introductions and close once the caravan starts. |

## The Lost City and Ramkahen

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 27003 | Easy Money | Added | Lady Humps starts the private caravan sequence. The ambush, cage, turn-in, lockpick scene and jailer are playable. The server saves the player at a safe restart point during the ride. Tested full playback, a second player exiting early, and separate prisoner visibility. |
| 27922 | [Traitors!](https://www.wowhead.com/cata/quest=27922/traitors) | Added | The frond on the terrace shows Siamat transforming three traitors. The camera releases the player by the frond and grants betrayal credit. |
| 27923 | Smoke in Their Eyes | Fixed | The torch burns nearby hay. Five different bales completed the objective. Casting away from hay or on a burning bale failed. |
| 27924 | Budd's Plan | Fixed | Six added armor objects supplement the sentinels and denizens. Looting all six completed Budd's request. |
| 28105 | Kavem the Callous | Fixed | Kavem retains five abilities. A kill without a key exposed an intermittent stall. Verified a kill from 1 HP, two party members looting and handing in, a third without the quest receiving no key, and a fresh spawn after 23 seconds. Inferred a guaranteed drop for eligible characters and set a 20-second respawn from [a 4.3.4 report](https://www.wowhead.com/cata/quest=28105/kavem-the-callous) of rapid returns. |
| 28112 | Escape From the Lost City | Added | All three prison turn-ins unlock Nadun's escape. Tested both disguises appearing and teleport to Ramkahen. |
| 28134 | Impending Retribution | Fixed | All three question menus lead to the original replies and award individual conversation credit. |
| 28141 | Relics of the Sun King | Existing | Four relics were looted from Wastewander Outriders. |
| 28145 | Venomblood Antidote | Existing | The vial gave one credit per corpse and rejected living or already drained scorpids. |
| 28502 | The Bandit Warlord | Fixed | Only available after both of Asaris's tasks. Warlord Ihsenn died and the kill counted. |
| 28250 | Thieving Little Pluckers | Fixed | The daily now has ten mobile towers. One swing at each credited thirty pygmies in total. |

## Orsis and the High Council

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 28135 | Al'Akir's Vengeance | Existing | The king sends the player to Prince Nadun at the Arsad Trade Post. |
| 27520 | Minions of Al'Akir | Existing | Six scion kills counted for Nadun. |
| 27519 | Under the Choking Sands | Fixed | All eight buried survivors credited at the end of the rescue cast. The later dialogue no longer holds up credit. |
| 27595, 27602 | The Prophet Hadassi / The Prophet's Dying Words | Fixed | Ammantep sends the player to Hadassi. The dying prophet refers the player to the Sand-Covered Hieroglyphs. |
| 27623 | Colossal Guardians | Added | [Both buried colossi](https://www.wowhead.com/cata/quest=27623/colossal-guardians) now rise on click, knock players back and attack. Set both eligible stone drops to 100% based on their single-source group loot and recorded rates above 99.98%. Verified leaving during activation, an invalid target, a wipe, respawn, both kills from 1 HP, both stones and hand-ins for two party members. Check the emergence animation, three-second delay and 20-second respawn in game. |
| 27706 | The Scepter of Orsis | Existing | Looting the Sacred Receptacle yielded the scepter for Ammantep. |
| 27628 | [Send Word to Phaoris](https://www.wowhead.com/cata/quest=27628/send-word-to-phaoris) | Added | Tested the private debate in the palace and Nadun's visibility outside afterwards. |
| 27630 | The High Priest's Vote | Fixed | Nadun offers the High Priest's vote. Amet accepted the introduction in the dam. |
| 27836, 27837 | Stopping the Spread / Trespassers in the Water | Existing | Six eggs and eight slitherers counted. The first turn-in alone did not open the ritual quest. |
| 28611 | The Defilers' Ritual | Fixed | Both dam objectives unlock the encounter with Dark Ritualist Zakahn. His death stopped the ritual. |
| 27838 | The Root of the Corruption | Existing | Slaying Scalemother Hevna counted for Amet's vote. |
| 27629 | The Vizier's Vote | Fixed | Nadun offers the Vizier's vote. Tanotep accepted the introduction. |
| 27632 | Tanotep's Son | Fixed | The guard dropped the map and remote turn-in started the prison quest. |
| 27707 | [Neferset Prison](https://warcraft.wiki.gg/wiki/Neferset_Prison) | Added | Tested a reset after leaving, two enforcer waves, the Overlord and nearby credit for two characters. Remote turn-in started The Pit of Scales. |
| 27738 | [The Pit of Scales](https://warcraft.wiki.gg/wiki/The_Pit_of_Scales_%28quest%29) | Added | Tahet starts the Pit of Scales. Tested a reset, jumping off hatchlings, killing and taming Gorebite, both lieutenants, then killing Caimas by direct damage and by luring him onto respawning eggs. |
| 27631 | The High Commander's Vote | Fixed | High Commander Kamses accepted the third introduction and unlocked both branches of the camp's work. |
| 28201 | Ploughshares to Swords | Fixed | Eight separate laborers replied to the recruitment spell. Repeated clicks gave no extra credit. Speaking to a laborer without the quest left the NPC available. |
| 28200 | The Element of Supplies | Fixed | Looted stacks of two and three from riverbed crocolisks and handed in twenty hides to Sergeant Mehat. |
| 27839 | Ancient Weapons | Added | The horn failed outside the camp. At the guide's approach eight laborers engaged all five smugglers. The player opened the crate without attracting them and returned the horn and armaments. |
| 28198 | The Weakest Link | Added | Salhet trains with the infantry at his quest marker. The sergeant calls three drills and Salhet botches the second. |
| 28210 | [Shaping Up](https://www.wowhead.com/cata/quest=28210/shaping-up) | Added | Salhet joined at the ridge, fought hyenas with his miss aura, caught up after long moves and returned after death. Eight kills counted, including kills without him. |
| 28276 | Salhet's Secret | Added | Salhet on the ridge offered the follow-up and returned when it was abandoned. Tested reacceptance and the handoff to Salhet above the lions. |
| 28277 | [Salhet the Tactician](https://www.wowhead.com/cata/quest=28277/salhet-the-tactician) | Added | Three lions intercepted waves from the left, right and both flanks. Tested movement, three Claw Flurry buffs, four nearby enemies feared, a second player's separate team, dismount and retry with saved kills, all 30 kills and cleanup. Wave pacing, formation and damage need a client playtest. |
| 28291 | Return to Camp | Fixed | Salhet offered the return trip, Kamses accepted it, and the final decision remained unavailable without the other two votes. |
| 28533 | [The High Council's Decision](https://warcraft.wiki.gg/wiki/The_High_Council%27s_Decision) | Added | Two votes kept the council locked. All three allowed the final report. The four council members and envoy appeared. The camera returned the player to the king and Nahom Must Hold opened. |

## Nahom

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 28561 | Nahom Must Hold | Fixed | The king sends the player to Salhet. Restored the sergeant's report and Salhet's replies. |
| 28498 | The Secret of Nahom | Existing | Looting eight fragments completed the objective. Salhet opened the cypher quest. |
| 28499 | Punish the Trespassers | Existing | Ten kills split among raiders, scryers and looters counted through their shared credit. |
| 28500 | The Cypher of Keset | Fixed | Raider Lord Havat dropped the cypher. The existing reward summoned the light, and Salhet now reacts to it. |
| 28501 | [The Defense of Nahom](https://warcraft.wiki.gg/wiki/Quest%3AThe_Defense_of_Nahom) | Added | Tested early exit, loss of the defending force, abandoning and retaking the failed quest, then defeating the Greater Colossus and all waves. All three controls worked. Wave schedule, troop damage, camera position and the estimated 20% Radiance heal per pulse need playtesting. |

## The Surveyors' Outpost

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 27755 | The Curse of the Tombs | Existing | Six digger kills and Mekgineer Mixeltweed completed the quest. The diggers also dropped the portable terminal. |
| 27760 | Artificial Intelligence | Existing | The looted terminal started Artificial Intelligence. The A.I.D.A. Terminal accepted it and offered both follow-ups. |
| 27761 | [A Disarming Distraction](https://warcraft.wiki.gg/wiki/A_Disarming_Distraction) | Added | Each of the three holograms distracted the engineers, ended combat, prompted dialogue and expired. All three bomb clusters credited and four double-clicked bomb bots counted once each. |
| 27777 | Core Access Codes | Added | The three expedition members confronted Twizzleflux and became hostile after the curse. The scrambler stunned him for ten seconds and the access codes dropped on death. Turning in only one of the two quests left the Wibson locked. |
| 27778 | [Hacking the Wibson](https://www.wowhead.com/cata/quest=27778/hacking-the-wibson) | Added | The mainframe rejected a player without the axe from the tools. Tested the animation auras, early exit without credit, successful retry and removal of the axe on turn-in. |
| 27779 | [Gnomebliteration](https://www.wowhead.com/cata/quest=27779/gnomebliteration) | Added | Verified the launch, phase 182, 25 and 75 yards per second, fire, knockback, two trample passengers, a dismount and retry retaining kills, 1,000 credits and turn-in. Tested two drivers, abandonment, water and leaving the route. Pack spacing, visual movement and the warning interval need client testing. |

## The siege of Neferset City

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 28623 | The Push Westward | Existing | Salhet in Nahom sent the player to King Phaoris at the siege camp. The king and Salhet offered all three assault quests. |
| 28480 | Lieutenants of Darkness | Existing | Both lieutenants engaged, died and counted. Namkhare summoned a scorpid. |
| 28483 | Bleeding the Enemy | Fixed | Looted ten insignias from snake charmers and venom keepers. The Fall of Neferset City required all three siege turn-ins. |
| 28486 | [Salhet's Gambit](https://www.wowhead.com/cata/quest=28486/salhets-gambit) | Added | Salhet now stands at the siege camp. Tested the escort after losing the captain, two players clicking to start a single party escort, all four rangers following, ambushes of four, five and eight scouts, and shared credit on the summit. |
| 28520 | [The Fall of Neferset City](https://warcraft.wiki.gg/wiki/The_Fall_of_Neferset_City) | Added | Tekahn had 387,450 health. Phaoris and two Champions joined. Both Watchers erupted, returned to statues after an evade and reactivated. Tested kill credit with Phaoris delivering the final hit. The scene showed Kamses, three falling colossi and four legionnaires, then returned the player to the pyramid. |

## Khartut's Tomb and the Obelisk of the Stars

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 27993 | Take it to 'Em! | Added | Tested Mack's optional introduction and the separate direct route to Harrison after escaping. Approaching the tomb counted for the breadcrumb. |
| 27141 | Premature Explosionation | Added | Interruption left the keg available. Both the full camera sequence and an early exit landed the player at the obelisk with the corpse and disc available. Test the camera motion, chest flight and reconnect on the 4.3.4 client. |
| 27176 | Just the Tip | Fixed | Oogah rode Skarf and both attacked. Killing Skarf left Oogah alive. Looted the Sultan's Staff, used the disc and verified consumption of both components and creation of the shaft. |
| 27179 | Field Work | Fixed | Collected ten fragments from a mix of pygmies and loose tablets. Turning in one quest alone did not allow On to Something. |
| 27187 | Do the World a Favor | Fixed | Both Skarf and a Mangy Hyena started the side quest. An ungrouped bystander received no offer. Twelve further hyenas allowed remote turn-in. |
| 27196 | On to Something | Added | Gossip summoned a private Harrison, awarded credit at the entrance and hid his stationary copy. At the bottom Harrison accepted the turn-in and offered the next quest. The test moved the player to the landing. Fly the shaft on the client to check the route. |
| 27511 | The Thrill of Discovery | Added | Sent area-trigger packets inside each of the five 15595 volumes. The two wall pairs and the mechanism awarded their three objectives. Remote turn-in passed. |
| 27541 | Lessons From the Past | Added | Checked interaction with the feigning scout, both orders of taking the optional journal and spectacles, duplicate prevention, and turn-in. |
| 27517, 28602 | [Be Prepared](https://www.wowhead.com/cata/quest=28602/be-prepared) | Fixed | Accepted from the skeleton during exploration, from an actual dropped starter and from Harrison after the scout. Both versions granted one piece and five more from triggered skeletons completed the quest. Tested mutual exclusion and the gate on Tipping the Balance. |
| 27549 | [By the Light of the Stars](https://www.wowhead.com/cata/quest=27549/by-the-light-of-the-stars) | Added | Accepted from Harrison and the scout. The spectacles revealed lights and extra sentries, including on re-entry. Opened the lights with the chest spell, verified linked traps, aggro, seven pickups and removal of sight. All four Watchers linked to the staff and three camera seats worked. Full and skipped sequences returned to Harrison. The extra sentries and light placements are reconstructed. |
| 27431 | Tipping the Balance | Added | Tested simultaneous players, privacy, early exit, the full climb, three rope effects, all four falls, debris, landing, Rattled, cleanup and turn-in. The six footholds are from the spell destinations. Check the swing, player double, timing and falls on the client. |
| 27624 | [After the Fall](https://www.wowhead.com/cata/quest=27624/after-the-fall) | Fixed | Restored three missing Watcher Heads and removed a guaranteed North Star orb on every turquoise scarab. All four heads were visible, opened through the normal spell at floor height and yielded the correct orb. Checked 16 approach angles per head. Test the head rotations in-game. |
| 27627 | [Just a Fancy Cockroach](https://www.wowhead.com/quest=27627/just-a-fancy-cockroach) | Added | First Amethyst kill produced a personal quest offer and the spectator got none. Accepted the popup, killed five visible scarabs of each color, took the remote reward and verified that the reward spell hid the scarabs. The other three swarms are reconstructed to match the original turquoise group. |
| 27669 | Do the Honors | Added | The orbs failed beside Harrison and worked at each of two approaches to the mechanism. Checked four orbs, four links, camera switch, beam, surface landing, early exit, personal farewell and removal of the source item. Simulated login with the camera phase returned an incomplete player to the chamber without credit. |

## Obelisk of the Sun

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 27899 | That Gleam in his Eye | Added | Adarrah offered the quest after the stars chapter. Restored Harrison, the brawling pair and unconscious trooper, and the parked bomber. Checked visibility and interaction during the quest and the boots and blood after escape. |
| 27900 | I've Got This Guy | Fixed | Killed ten actual Schnottz Air Troopers and turned in to Harrison. Retained their existing shooting, bombs and low-health flee. |
| 27901 | They Don't Know What They've Got Here | Fixed | Tested a coffer without a key, looted officers, used six codes at real coffers and combined all six parts. The existing recipe produced one device. Both airfield quests are needed before Ignition. |
| 28132 | Efficient Excavations | Fixed | The book now requires *Do the Honors*, as described in [Blizzard’s hotfix notes](https://worldofwarcraft.blizzard.com/en-gb/news/9980095/correctifs-pour-cataclysm-derni%C3%A8re-mise-%C3%A0-jour-26-janvier). Tested eligible and ineligible characters, accepting from the dropped book and reporting to Belloc for Eastern Hospitality. The existing 14.87% drop chance means it may take several officers. |
| 27903 | [Ignition](https://www.wowhead.com/cata/quest=27903/ignition) | Added | Verified activation in the chamber, an interrupted channel, reset, a second activation, both eye beams, eruption, adrenaline and five successful meteor returns using click packets. A spectator could not steal a meteor. The killing throw left a lootable lens. Tested the raised marker, full and skipped turn-ins, beam visibility and return to Harrison. In a separate solo test, a level 83 mage in 14 cloth and caster quest rewards kept moving, returned five meteors and looted the lens without attacking, healing or increasing health artificially. The starter-gear mage survived one route and died on a closer pass. Check gaze movement, the clickable marker and estimated timers on the client. |
| 27905 | [Tailgunner!](https://www.wowhead.com/cata/quest=27905/tailgunner) | Added | Checked the full brawl, skip, piloted escape, nested gun control, energy, missiles, leading targets with the machine gun, return fire, killable pursuing planes, landing credit with and without firing and the turn-in. Two flights did not see or hit each other's fighters. Tested abandon, early exit and retry, and simulated login with the flight phase. The route, wave timing and incoming fire are reconstructed. Verified the saved position during the flight. Check actual camera facing, weapon controls, both obelisk passages and reconnect in flight. |

## Schnottz's Landing

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 27926 | Eastern Hospitality | Fixed | The outdoor guests including Laurent were in the wrong phase. Checked all four conversation paths through their closing texts, credit for each speaker and the return to Belloc. |
| 27928 | A Favor for the Furrier | Existing | Kept the quest-only pelt drops. Killed Shaggy Desert Coyotes, looted all five pelts and returned them. |
| 27939 | [The Desert Fox](https://www.wowhead.com/cata/quest=27939/the-desert-fox) | Fixed | Restored the quest giver, the fox's sparkle and capture restrictions. Tested the moving fox and a non-questing clicker. Kept its patrol. The short respawn is estimated. |
| 27940 | Dirty Birds | Fixed | Killed a vulture while a second eligible player watched. Only the killer received the automatic quest. The next eight kills completed it and a self-turn-in packet rewarded it. |
| 27941 | [Fashionism](https://warcraft.wiki.gg/wiki/Fashionism) | Fixed | Added objective sparkles and capture checks. Kept the existing 24 corpses. Matched the stripped models against the four dressed variants. Tested the full ten pickups, repeat clicks, a spectator and Belloc's hand-in. |
| 27942 | Idolatry | Existing | Collected eight separate idols through their kneeling open spell and loot windows. Verified Schnottz accepted the hand-in. |
| 27943 | Angered Spirits | Existing | The cannon rejected a full-health specter. Interrupting a channel left it alive with no reward. Successfully collected five essences after weakening the correct creatures and handed them in. |
| 27950 | [Gobbles!](https://www.wowhead.com/quest=27950/gobbles) | Fixed | Kept existing waypoints, dialogue and timed actions. Repaired visibility of the original camp, removed stranded phases and stopped pending actions when abandoning. Observed all eight idols and the rune, beam, death, credit and camp transition. Staggered two overlapping rituals, tried an immediate turn-in and abandoned mid-scene before retrying. |
| 27969 | [Make Yourself Useful](https://warcraft.wiki.gg/wiki/Make_Yourself_Useful) | Added | Verified the linked uniform appearance and reaction spells, gossip only while disguised, waking sleepers, combat on refusals and working on acceptance. Two grouped characters reached six credits while a nearby third received none. Checked double clicks, turn-in, leaving and abandoning. Response rates follow the four positive and five hostile speech options as an estimate. |
| 28002 | [Crisis Management](https://warcraft.wiki.gg/wiki/Crisis_Management) | Fixed | Restored the missing speakers, Laurent, bystanders, blood trail and visibility of the summoned messenger. Tested all four interviews, the switch to the battle phase and both halves of Belloc's exchange with the returning bodyguard. The crowd and trail use guide positions, quest markers and local terrain. |
| 27990 | [Battlezone](https://www.wowhead.com/cata/quest=27990/battlezone) | Added | Tested the parked tank, controllable gun, two-second firing cadence, 28 hits for seven kills, accelerated return, bunker explosion, phasing and hand-in. Tried an early exit, boarding again and abandonment both on the road and after the blast. Reconstructed the circuit from terrain and the nine buried Watchers. Estimated timings, turret offset, blast positions and nonlethal knockback handling need client review. |
| 28187 | Missed Me By Zhat Much! | Added | Restored the dialogue option, personal walk, seven lines, quest giver and guards. Two simultaneous escorts stayed separate and both heroes could turn in. Also tested abandoning during the walk and immediately starting again. Timing and follow distance are approximate. |
| 28193 | Lockdown! | Added | The hostel visit triggered on the guest floor and left a player on the roof without credit. Verified all six captives, the writer's offer and the return to Schnottz. |
| 28194 | The Great Escape | Added | Restricted uniform drops to the quest. Looted six from the thirteen existing troopers. Verified six private actors, six sailor displays, movement out the back and disappearance. A second character could still visit the original guests. Checked the follow-up stayed locked until this hand-in. |
| 28195 | Sending a Message | Fixed | Restored Captain Cork, the other two captains' visibility and their weapons. Retained the combat scripts. All three were attackable on their ship decks and each kill counted once. |
| 28267 | Firing Squad | Added | The gossip launches a private camera with the original march, confrontation, transformations, rescue and rifle handoff. The full path, manual skip and replay all returned the player to Harrison with one credit. Abandoning during playback restored the start and a second player had separate actors. The March, camera and action timings are reconstructed. Used the visual for 94039 because its spell requires an unrelated brazier. |

## Oasis of Vir'sar and Sullah's Sideshow

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 28269 | Meet Me In Vir'sar | Fixed | Verified Harrison's farewell, run north, disappearance and restoration on abandon, then turn-in at the Oasis. |
| 28273 | Friend of a Friend | Fixed | Restored the detection aura on the player to see Sullah, the wagon and the kodo. Tested hand-in and both factions' eligibility at the Oasis. |
| 28274 | [Two Tents](https://warcraft.wiki.gg/wiki/Two_Tents) | Added | Restored the ride with Sullah, the kodo, all nine lines, four apprentices and 41 camp objects. Checked full playback and simultaneous rides, skip, abandon, restart from an active quest, hand-in and moving between areas. Confirmed none of the 41 objects were visible before arrival and all 41 appeared afterward. Used local collision data, the quest marker and a camp reference for the route and layout. Positions and timing are approximate. Also fixed invisibility flags 32–37 in the core. |
| 28350 | Master Trapper | Fixed | Restored Meat Scrap to the three additional beasts in the client quest item lists. All eleven sources now require the quest. Tested loot with and without it and handed in the quest. |
| 28351 | Unlimited Potential | Added | Restored the warning and cage below 20% health, party credit and tap checks. Verified five captures, rejection at full health or another party's tap, cage duration and hand-in. |
| 28352 | Camel Tow | Added | Restored the 35% warning, capture and three separate followers. Verified mounted flight, abandonment, timed expiry, credit retention and hand-in. The rope visual uses a non-channelled client effect to keep all three visible. |
| 28353 | Jonesy Sent For You | Fixed | Verified that each job independently unlocks the return to Harrison and the other two remain available. Tested each route and the direct visit after Two Tents. |

## Excavation camp and the Chamber of the Moon

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 28271, 28272 | Reduced Productivity / Missing Pieces | Added | Existing kills and sacks worked. Restored the excavation phase and automatic alert after both objectives. Verified 15 kills including overseers, seven looted sacks, both completion orders, Myzerian changing form, skip, abandon and the return to Harrison. Removed two duplicate parked aircraft. Scene timing and movement between client anchors are reconstructed. |
| 28363 | Stirred the Hornet's Nest | Existing | The paired hand-ins unlocked the breadcrumb. Tested acceptance, travel and reward with Sullah on two characters. Confirmed Shroud of the Makers became available. |
| 28367 | Shroud of the Makers | Added | Restored 15 kegs, 33 troopers and the circling dragon. The 4.3.4 item casts for four seconds and lasts 90 seconds. Tested the actual item and seven opens without aggro, expiry and abandonment. Verified all nine explosions, unobstructed dragon flight, burning debris and hand-in. The explosion now changes the camp terrain to map 764. Tested abandoning in Tanaris, returning to the camp, map reload and overlap with the restored oasis. Keg and guard locations are based on terrain, the objective polygon and spell destinations. |
| 28376 | [Myzerian's Head](https://www.wowhead.com/cata/quest=28376/myzerians-head) | Fixed | Myzerian's two warded forms recover from lethal hits. Only the wounded dragon after the explosion is a quest target. Restored the human patrol, the full dragon's detection and stun immunity, Blast Wave and Rupture Line. Saw the delayed hit at two seconds and the slow. Fixed the fresh spawn's impossible loot requirement. Verified the kill at 767,151 starting health, item drop, item acceptance and turn-in, then the natural 120-second respawn and a second kill without a duplicate quest item. Treat spell cadence and patrol waypoints as estimates. |
| 28402 | Schnottz So Fast | Added | Restored the 28 troopers at 33% health with loot eligibility. Paired guardians fall on engagement. Two characters each killed ten, saw Harrison drop in and handed in to him. Verified his route, unobstructed camera, early exit, abandonment and the next quest. |
| 28403 | Bad Datas | Added | Restored the ready option, two independent escorts, the console, all eight lines and Tho'kesh, the stairs and the pool hand-in. Verified abandon, walking away, retry and three successful hand-ins. Used a short jump for the last ledge where the navigation mesh ends. |
| 28404 | [I'll Do It By Hand](https://www.wowhead.com/cata/quest=28404/ill-do-it-by-hand) | Added | Broke the three crystal links with the 35% damage spell and restored lethal damage. Verified solo and shared fights, isolation, ten abandons and retries, reward, both beams and line of sight, skip in the chamber and above the obelisk, and arrival at Sullah. The camera path and timing between client positions are reconstructed. |

## Pilgrim's Precipice and the temple

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 28482 | Sullah's Gift | Added | Both actors meet outside the chamber. Verified Harrison's departure and reappearance after abandonment, flight to the central gun and hand-in. His operator position follows the offsets of the four neighboring gunners. |
| 28497, 28736 | [Fire From the Sky](https://warcraft.wiki.gg/wiki/Fire_From_the_Sky_%28daily%29) | Added | Restored both operators, the spotter and eight shared patrols of ten. Verified 100 kills, both turn-ins and Bombardier with either character firing through the vehicle spell packet. Party credit excluded a third shooter. Tested visibility for late arrivals, exit and abandonment, +250 Ramkahen reputation, same-day lockout and a simulated daily reset. Troop routes and refill times are reconstructed from terrain and the nearby formations. |
| 28613 | See You on the Other Side! | Added | Set the gunner's camera on the aftermath and two runners. Verified both actors visible with clear sight lines at each one-second sample, skip and normal turn-ins, abandoning mid-scene, the next quest and daily. Reconstructed the formation and camera curves between the client's teleport points. Removed six overlapping pairs of permanent landslides. |
| 27748 | [Fortune and Glory](https://www.wowhead.com/cata/quest=27748/fortune-and-glory) | Added | Restored the shared pursuit, dialogue, hot air balloon, riflemen, rockfalls, the Colossus, statues and supplies. Tested concurrent starts, the 90-degree sweep against front and back targets, knockback, riflemen returning to range, repeated storms, both eye beams and drops, 10% health and mana restoration, escape and retry. Verified a player kill, a rifleman finish from 1 HP and both hand-ins. Formation, weapon multipliers, firing pattern and timing are estimates. |
| 28612 | [Harrison Jones and the Temple of Uldum](https://www.wowhead.com/cata/quest=28612/harrison-jones-and-the-temple-of-uldum) | Added | Restored all 21 lines, both terraces, the shield, balloon and dragons, the three beam victims, Brann and the protected hand-in. Verified three seats, actor sight lines, skip, abandonment and achievement 4961 on reward. The camera path between stored views, balloon seat and timing are reconstructed. Private scene dialogue is sent directly to each rider. |

## Cradle of the Ancients

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 28621 | Put That Baby in the Cradle! | Fixed | Restored both ends at the coffer. Two characters accepted, spoke to Harrison and unlocked Three if by Air with the original quest text and rewards. |
| 28622 | [Three if by Air](https://www.wowhead.com/cata/quest=28622/three-if-by-air) | Added | Corrected four destinations on the wrong continent, restored flares by click or quest item, Jock's fly-in, skip and arrival. Verified independent positions, leaving and returning, duplicate clicks, out-of-range use, two abandon cases and a safe hand-in. Chopper approach and fade timing are estimated. |
| 28633 | The Coffer of Promise | Added | Restored both camera seats and eye beams, the private coffer, restart option, loot and Brann hand-in. Verified a second character after the 30-second restock, skip, abandonment before and after activation, returning to the area and the world map swap. The moving view and timing are estimated. |
| 28347 | Coffer of Promise TRACKING QUEST | Added | Hidden tracking flag for the oasis. Water changed from 0 to 546 sampled positions out of 3,660. The change persisted on reward and reverted on abandon. Tested overlapping scenes and a bystander. |

## The Vortex Pinnacle

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 28845 | The Vortex Pinnacle | Fixed | The Vortex Pinnacle introduction became available after rescuing the survivors. The dungeon turn-in gave 10 Ramkahen reputation. |
| 28760 | Vengeance for Orsis | Existing | Verified its offer at the Vortex Pinnacle, all three normal boss kills, Asaad credit, turn-in and 500 Ramkahen reputation. |
| 28779 | A Long Way from Home | Fixed | Grand Vizier Ertan's Heart now checks quest eligibility in normal mode too. Verified both loot templates before accepting, while eligible, after collecting and after the reward. The normal kill, loot and hand-in gave 500 reputation. |

## Lost City of the Tol’vir

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 28870 | Return to the Lost City | Fixed | King Phaoris offered the dungeon follow-up after the siege reward. Acceptance passed in Ramkahen and the dungeon turn-in gave 10 Ramkahen reputation. |
| 28781 | Targets of Opportunity | Existing | The Lost City offered the quest. Two captains and General Husam counted, and the turn-in gave 500 reputation. |
| 28783 | The Source of Their Power | Existing | After the three required bosses died, Siamat's platform opened. His death counted and the turn-in gave 500 reputation. |

## Halls of Origination

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 28654 | The Heart of the Matter | Added | Brann now departs even for mounted players. Two characters saw independent walks and sprints. Leaving immediately, abandon, reacceptance and Halls turn-in all passed. Six lines use local broadcast data. The path and timing are estimated. |
| 28746 | Penetrating Their Defenses | Fixed | Brann's dialogue hid his quest menu. A move command also interrupted his last two waypoints. Tested from the entrance on normal and heroic. Anhuur now clears his immunity flag and resumes fighting after the hymn expires. Tested both shield phases with the four switches, interrupts and a timeout, then the four wardens, Anraphet’s attack cycle, kill credit, the console hand-in and next offer. |
| 28753 | [Doing it the Hard Way](https://www.wowhead.com/cata/quest=28753/doing-it-the-hard-way) | Added | Restored Isiset and Setesh and corrected the Bloodpetal Blossom’s Thorn Slash. Tested six image orders, facing, mana, reflection, portal waves, spell triggers, party credit, failed pulls and retries. Verified both difficulties, all four boss credits, the third-floor turn-in, both faction lines, countdown, eye target, machine states, early exit and reset. Two Horde turn-ins shared an event. The third party member stayed at the console. Dialogue and models use the supplied data. Timing, camera travel and effects are reconstructed. |

## Inactive records

| ID | Quest | Result | Behavior and verification |
| --- | --- | --- | --- |
| 28743 | Tailgunner! | Inactive | An alternate description mentions shooting down 15 aces. It has no quest giver or objective data. The 4.3.4 guide uses 27905 and checks for escape. |
| 28270 | Riding Shotgun! | Inactive | Deprecated Riding Shotgun! has no active starter. Both routes go directly to the Oasis and Harrison's next quest. |
| 28240, 28255 | Tapped Out / Vhat's Next? | Inactive | Development endpoints for Harrison and Commander Schnottz. Both have explicit disable records and neither has a quest giver. |
| 28844, 28851 | [DEPRECATED] Hyena Harvest / [DEPRECATED] Sullah's Sideshow | Inactive | Both are marked deprecated and disabled. The active Hyena capture and the journey to Sullah's camp use 28351 and 28274. |
| 27925 | Efficient Excavations | Inactive | Deprecated duplicate of Efficient Excavations. The client binds item 62768 to 28132, which was tested. |
| 27946 | NYI | Inactive | Disabled placeholder titled NYI, with no objectives or quest giver. |
| 28555 | Expel the Envoys | Inactive | Expel the Envoys contains a development placeholder, two credit IDs, no starter, no hand-in and no map objective. No quest in the chain depends on it. Left unavailable. |
