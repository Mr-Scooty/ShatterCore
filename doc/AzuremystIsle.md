# Azuremyst Isle testing guide for 4.3.4 (15595)

Start a Draenei with GM mode off. This route covers 80 quest IDs across Ammen Vale, Azure Watch, the southern islands, Stillpine Hold and the Exodar. One character takes one class path. The count includes the alternate opening, the warrior challenge and the later riding letter. It excludes seasonal events, unrelated quests offered worldwide and the Bloodmyst campaign.

The comparison uses [AzerothCore's zone scripts](https://github.com/azerothcore/azerothcore-wotlk/blob/ce7116172cc1/src/server/scripts/Kalimdor/zone_azuremyst_isle.cpp) and [world tables](https://github.com/azerothcore/azerothcore-wotlk/tree/ce7116172cc1/data/sql/base/db_world) alongside the 15595 client data, quest text and Cataclysm leveling route. The class lessons and Azure Watch flight route differ from Wrath. See the [Azuremyst storyline](https://warcraft.wiki.gg/wiki/Azuremyst_Isle_storyline) for the main quest chains.

## Ammen Vale

| Stop | Quests | What to check |
| --- | --- | --- |
| Crash Site | 9279, 9280, 9369, 9409 | Speak to Megelon, collect six vials and deliver the bundle to Zalduun. On a visiting human, dwarf, gnome or night elf, Proenitus should offer 9369 directly. Only one moth quest should be available. |
| [Rescue the Survivors!](https://warcraft.wiki.gg/wiki/Rescue_the_Survivors%21) | 9283 | Take the quest from Zalduun, cast Gift of the Naaru on a Draenei Survivor and wait for the reply and credit. |
| Botanists | 9371, 10302, 9293, 9799, 9294 | Follow the introduction or speak to Taerix directly. Kill the mutations, collect samples and flowers, then use the neutralizing agent at the lake crystal. |
| Nestlewood | 9305, 10304, 9303 | Recover the four spare parts. After Healing the Lake, follow the [Vindicator Aldar introduction](https://www.wowhead.com/cata/quest%3D10304/vindicator-aldar) or take [Inoculation](https://warcraft.wiki.gg/wiki/Inoculation) directly. Cancel the first channel, then retry. Each completed inoculation should change one owlkin and credit nearby party members. |
| Shadow Ridge | 9309, 10303, 9311, 9798, 9312 | After Inoculation, find Tolaan, clear the blood elves, kill Surveyor Candress and start the quest from the plans. Return to Aldar and Technician Zhanaa. |
| Leaving the vale | 9313, 9314 | Follow the road toward Azure Watch. Speak with Technician Dyvuun and Caregiver Chellan. |

### Class lessons at level 3

Pick up the matching introduction at the Crash Site. Train the ability, then perform the lesson. Check that other classes' lessons stay hidden.

| Class | Introduction | Lesson | Objective |
| --- | --- | --- | --- |
| Warrior | 9289 | 26958 | Charge a training dummy from range. |
| Hunter | 9288 | 26963 | Fire five Steady Shots. |
| Shaman | 9421 | 26969 | Use Primal Strike three times. |
| Priest | 9291 | 26970 | Cast Flash Heal five times on Injured Draenei. Check that the patients recover their injured pose and health after a short interval. |
| Paladin | 9287 | [26966](https://www.wowhead.com/cata/quest%3D26966/the-lights-power) | Activate Seal of Righteousness and use Judgement. Verify both objectives. |
| Mage | 9290 | 26968 | Trigger Arcane Missiles and use it twice. |

## Azure Watch and the Exodar

| Stop | Quests | What to check |
| --- | --- | --- |
| River and Acteon | 9452, 9453, 9454, 10324 | Cast the net at schools until you have ten red snapper. A failed catch can summon an Angry Murloc. Return the net, deliver the crate, then hunt stags and bucks in order. |
| Local wildlife | 9455, 9456, 9463, 9473 | Start Strange Findings from the glowing crystal. Hunt infected runts, collect Root Trapper Vines and gather Snapdragon Bulbs. |
| Inn and hippogryphs | 9603, 9604, 9605, 9606 | Buy supplies and bind at Chellan's inn. Take the list to Zaldaan, fly to the Exodar, speak to Nurguni and Stephanos, then fly back to Chellan. The public flight map should use nodes 624 and 94, including on a fresh level 5. |
| [A Hearty Thanks!](https://www.wowhead.com/cata/quest%3D9612/a-hearty-thanks) | 9612 | Near 42, 58, draw a hostile beast to the Draenei Youngling. Wait until the youngling fights and takes damage. Use Gift of the Naaru before the opponent dies. Accept the quest within a minute and report to Exarch Menelaous. |
| [Bandits!](https://warcraft.wiki.gg/wiki/Blood_Elf_Bandit) | 9616 | Watch for a stealthed Blood Elf Bandit along the roads. Loot the communication and take it to the exarch. The pool uses the existing 30 possible positions with one active bandit. The 35-second respawn is an estimate from player reports. |
| [Strength of One](https://warcraft.wiki.gg/wiki/Strength_of_One) | 9582, 10350 | At level 10 on a warrior, take Ruada's key to the northeastern shore. Open the cage, kill the Death Ravager, return to Ruada and choose a weapon from Behomat. Check that both turn-ins leave the warrior’s trained spells unchanged. |
| Riding letter | 14082 | At level 20, open the mailed pamphlet and visit Aalun outside the Exodar. |

## Odesyus’ Landing and Silvermyst Isle

| Stop | Quests | What to check |
| --- | --- | --- |
| The landing | 9505, 9506, 9512 | Follow [The Prophecy of Velen](https://www.wowhead.com/cata/quest%3D9505/the-prophecy-of-velen) or go directly to Odesyus. Recover the compass and map. The Venture Co. Saboteurs should cast Thorns. Collect crawler meat for Cookie. |
| Wrathscale Point | 9513, 9523, 9514, 9515 | Finish A Small Start and Cookie's Jumbo Gumbo. Hunt all three naga types, gather relics, read the dropped tablet and confront Warlord Sriss'tiz. |
| Traitor's Cove | 9530, 9531, 9537, 9602 | Gather the tree and leaves. Test losing the disguise kit and getting one replacement from Odesyus. Use it by the flag and stay disguised through the meeting. Try two observers and an undisguised bystander. Check the flag returns, then challenge Spark at the landing, loot the communication and deliver it to the exarch. |
| Silvermyst Isle | 10428, 9527, 9528 | Find Cowlen, recover the remains and escort Magwin. Stay close through combat stops and the reunion. Turn in at Cowlen. |

## Stillpine and the road north

| Stop | Quests | What to check |
| --- | --- | --- |
| Ancestors | 9538, 9539, 9540, 9541, 9542 | Read Aurren's primer. Follow Akida, Coo, Tikti, Yor and Vark. Check the ghost walk, swimming effect and cat form on the player who summoned each guide. A nearby spectator should stay unchanged. |
| Bristlelimb Village | 9544, 9559 | Collect keys and open eight cages. Wait for each captive to get clear. Only nearby party members should share credit. Return to Arugoo, then meet High Chief Stillpine. |
| Outside the hold | 9560, 9562, 9564 | Gather eight Ravager Hides and five sacks of grain. Loot Gurf's Dignity from Murgurgula and use it to begin the return quest. |
| Inside the hold | 9565, 9566, 9573 | After the hunt, investigate the Blood Crystal, accept the follow-up from it and return to the chief. Kill Oomooroo and nine Crazed Wildkin. Watch for the Stillpine raiders after turning in the chieftain quest. |
| [The Kurken](https://warcraft.wiki.gg/wiki/The_Kurken_is_Lurkin%27) | 9570, 9571, 9622 | After Blood Crystals, accept the hunt from Kurz. Kill the Kurken, take its hide to Kurz, then bring the hide to Moordo. Return to the exarch with the chief's warning. |
| Bloodmyst handoff | 9623 | Deliver the orders to Torallius outside the Exodar. Check that Elekks Are Serious Business is available for the onward journey. |
