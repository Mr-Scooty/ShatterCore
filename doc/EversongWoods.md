# Eversong Woods testing guide for 4.3.4 (15595)

Use a fresh blood elf with GM mode off. Allow the world updater to apply the Eversong Woods updates before logging in. A priest or paladin makes a good first pass through the new training checks.

## Sunstrider Isle

- Start with Magistrix Erona. Reclaiming Sunstrider Isle (8325) should finish at six Mana Wyrms. Follow Unfortunate Measures (8326) through Report to Lanthan Perilon (8327).
- Use Arcane Torrent near a Mana Wyrm for Thirst Unending (8346). Read the Shrine of Dath'Remar (8345), collect Solanian's three belongings and check the Tainted Arcane Sliver drop.
- At level 3, check the introduction for your class and use the trainer at the Sunspire. Test the following lessons across separate characters.

| Class | Introduction | Practice | Expected result |
| --- | --- | --- | --- |
| Warrior | 8329 | 27091 | Charge a dummy from range once. |
| Hunter | 9393 | 10070 | Land five Steady Shots. |
| Rogue | 9392 | 10071 | Build combo points and use Eviscerate three times. |
| Priest | 8564 | 10072 | Cast Flash Heal five times on a Wounded Outrunner. |
| Paladin | 9676 | 10069 | Activate a seal and land Judgement. Check both objectives even if you learned Judgement early. |
| Mage | 8328 | 10068 | Cast Arcane Missiles twice when available. |
| Warlock | 8563 | 10073 | Cast Immolate five times. |

Finish Aggression and Felendren the Banished. Follow Aiding the Outrunners through the Slain Outrunner, Package Recovery and Completing the Delivery. Confirm the handoff to Falconwing Square.

## Falconwing Square and the sanctums

- Buy a drink and set your hearthstone with Innkeeper Delaniel. Ordinary binding should never apply the Trick or Treat cooldown. During Hallow's End check the separate holiday choice.
- Check Thaelis's wanted notice and loot the quest item from him. Visit the North and West Sanctums for the malfunction chain.
- Take Incriminating Documents to Aeldon Sunbrand. Speak with Prospector Anvilward, follow him up the tower and wait for his attack before collecting his head. Aeldon should offer Fairbreeze Village (9256) after The Dwarven Spy (8483).
- On the way south, look for Plaguebone Pillagers along the Dead Scar. Near Ranger Sareyn, watch for a Rotlimb Cannibal and two Pillagers charging the ranger line. Subsequent attacks are several minutes apart.

## Fairbreeze and the coast

- Bind at Marniel Amberlight's inn. Take Goods from Silvermoon City from Sathiel to Skymaster Brightdawn. Fly to Silvermoon, visit Sathren Azuredawn and Skymistress Gloaming and fly back to Sathiel.
- Check the Grimscale murlocs, the captain's rutters and the Sunsail Anchorage objectives. Ranger Degolien should offer Farstrider Retreat (9359) after Situation at Sunsail Anchorage (8892).
- Complete The Wayward Apprentice and Corrupted Soil (8487). Give Mirveda time to inspect the samples before taking Unexpected Results (8488). Kill the three attackers, then turn in and take Research Notes. Repeat with a party member on the quest nearby and a third member far away. Only participants within group reward distance should receive shared credit.
- Turn in Defending Fairbreeze Village (9252) before collecting Runewarden Deryan (9253). Activate the Infused Crystal at the Eastern Runestone for Powering our Defenses (8490) and protect it for one minute.
- Start The Party Never Ends at Saltheril's Haven. Buy the reserve in Silvermoon, appetizers at Farstrider Retreat and fireworks in Fairbreeze. Watch for a guest walking between tables and a seated guest. Other partygoers should drink, dance and launch rockets.
- Take Old Whitebark's Pendant to Larianna Riverwind. For Whitebark's Memory, summon the spirit at the Scorched Grove runestone, fight until it surrenders and turn in directly to the spirit.

## Farstrider Retreat, Duskwither and the border

- Work through the Amani camps and check the hammer, Zul'Marosh and the item that begins Amani Invasion. Follow the missing armaments and ringleader quests.
- At Duskwither Spire, walk up to an orb while alive. It should wait for a click, then transport you after the cast. Disable all three power sources and read the journal. Test the return orb at the top. As a ghost, walk into either orb to use it automatically.
- Complete the roadside apprentice sequence and use the rod on both targets for Swift Discipline. On a level 10 mage, also try Fetch!, The Purest Water at Elrendar Falls and Recently Living.
- Follow Missing in the Ghostlands (9144), The Fallen Courier (9147) and Delivery to Tranquillien (9148) into the next zone. The level 20 riding invitation (14081) is a separate return trip.

## Comparison and coverage

The review used AzerothCore WotLK at `ce7116172cc1`, the supplied QuestCompletist and Zygor Horde guides and the extracted build 15595 data. The zone retains its Burning Crusade geography. Two differences matter when comparing quest routes. [Reclaiming Sunstrider Isle](https://warcraft.wiki.gg/wiki/Quest%3AReclaiming_Sunstrider_Isle) went from eight kills to six in 4.0.3a, and [Goods from Silvermoon City](https://warcraft.wiki.gg/wiki/Goods_from_Silvermoon_City) moved to Fairbreeze. Zygor's older eight-kill step and the Wrath flight origin do not apply here.

The quest inventory covers 54 Eversong Woods entries, 22 Sunstrider Isle entries, six additional class introductions filed under their classes, three mage quests and three Ghostlands handoffs. The total of 88 spans multiple classes. Six retired zone IDs (8337, 8478, 8489, 8547, 8896 and 9357) remain disabled. Seasonal events, Silvermoon city content and the rest of the Ghostlands chain are outside this count.

The server tests exercise quest prerequisites and rewards with some items and objective credits supplied by the test harness. Focused tests use actual trainer, spell, item, gossip, flight, combat and area-trigger handlers. Check client presentation, travel, loot frequency, encounter difficulty and group play in game.
