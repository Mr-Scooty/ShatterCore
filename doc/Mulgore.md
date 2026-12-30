# Mulgore testing guide for 4.3.4 (15595)

Start a Tauren with GM mode off. Follow the [Mulgore storyline](https://warcraft.wiki.gg/wiki/Mulgore_storyline) at normal experience rates. The checklist covers 56 quest IDs, including all six class paths, the trip to Orgrimmar and the later riding letter. A single character takes one class path. The seasonal quests, legacy mount exchanges and subsequent Barrens quests are outside this route.

## Camp Narache and Red Cloud Mesa

| Stop | Quest IDs | What to check |
| --- | --- | --- |
| Chief Hawkwind and Grull | 14449, 14452, 24852, 14458 | Follow the path east. Kill six Bristleback Invaders, then open four cages. Each brave should leave the cage, talk and run away. Check a cage again with another character after it resets. Report to Adana. |
| Adana Thunderhorn | 14456, 14455 | Recover seven rifles and kill seven Thorncallers. Turn in just one objective first. The next pair should open after both turn-ins. At level 3, collect the class note from Rohaku Stonehoof. |
| Battleboar Pen | 14459, 14461, 14460 | Kill ten battleboars and burn all three troughs with Adana's Torch. After both quests, defeat Chief Squealer Thornmantle, loot his mane and return to Chief Hawkwind. |
| Greatmother Hawkwind | 24861 | Listen to the funeral speech. Use the Ceremonial Offering beside the grave and verify credit. |
| Fargaze Mesa | 23733, 24215 | Find Dyami Windsoar, drink the Water of Vision and follow the eagle ride through automatic dismount. Turn in at Ahmo Thunderhorn in Bloodhoof Village. |

### Class lessons

Open the trainer menu, learn the spell and try it on the indicated target. For the paladin, also try learning the spells before accepting the lesson. For both healers, stand within sight of a wounded brave.

| Class | Note | Lesson | Objective |
| --- | --- | --- | --- |
| Warrior | 3091 | 27020 | Charge a dummy from range. |
| Hunter | 3092 | 27021 | Land five Steady Shots on a dummy. |
| Shaman | 3093 | 27027 | Hit a dummy with Primal Strike three times. |
| Priest | 27014 | 27066 | Cast Flash Heal on wounded braves five times. |
| Paladin | 27015 | 27023 | Learn Seal of Righteousness and Judgement. Activate the seal and use Judgement on a dummy. Check both counters. |
| Druid | 3094 | 27067 | Cast Rejuvenation on a wounded brave. |

## Bloodhoof Village

Check the guards' directions, including the class trainer submenus. At Innkeeper Kauth, set your hearthstone, browse the shop and ask about the inn. Check the trade skill menu at Lalum Darkmane.

| Stop | Quest IDs | What to check |
| --- | --- | --- |
| Palemane Rock | 14438, 14491 | Kill 15 Palemane gnolls. Use the drum on individual spirits for [The Restless Earth](https://www.wowhead.com/quest%3D14491/the-restless-earth). Six calmed spirits count. A displeased spirit should fight. |
| The first well | 20440, 24440 | Bring six paws and four talons to Mull Thunderhorn. Only then should he offer the Winterhoof totem. Use it at the pump. |
| Village hunts | 761, 743, 26188 | Collect eight swoop quills, eight Windfury talons and a Flatland Cougar femur. |
| Ahab Wheathoof | 11129 | Collect Tender Strider Meat from an Adult Plainstrider. Feed Kyle while he runs through the village and let the whole sequence finish. |
| Morin Cloudstalker | 24459, 749, 751 | Follow Ahmo's [optional introduction](https://warcraft.wiki.gg/wiki/Morin_Cloudstalker_%28quest%29) or go directly to Morin. At the caravan the supply crate both finishes the first quest and starts the second. Return the documents to Morin. |
| Venture Co. Mine | 26179, 26180 | Kill seven workers and loot the clipboard from one Supervisor Fizsprocket. Morin should no longer offer the old versions 764 and 765. Existing copies may still be turned in. |
| Wind riders | 6361, 6362, 6363, 6364 | Take Varg's hides to Tak. Fly to Thunder Bluff, deliver them to Ahanu, then take the leather goods to Tal. Use the regular flight map to return to Varg. |
| Thunderhorn and the tribal fire | 24441, 24456, 24457, 20441 | Turn in six stalker and six cougar claws. Cleanse the second well, visit Zarlman Two-Moons and drink at the tribal fire for [Rite of Vision](https://warcraft.wiki.gg/wiki/Rite_of_Vision_%285%29). Watch the wolf cross the bridge and dismount near Una Wildmane. |

## Camp Sungraze and Thunder Bluff

| Stop | Quest IDs | What to check |
| --- | --- | --- |
| Northern hunting grounds | 24523, 861, 744 | Take Una's, Skorn's and Eyahn's quests. Hunt Prairie Wolf Alphas and Flatland Prowlers for four teeth and four claws. Collect six feathers of each color from Windfury Sorceresses and Matriarchs. |
| Red Rocks | 773, 833 | Pick up both quests from Lorekeeper Raintotem. Turn in [Rite of Wisdom](https://www.wowhead.com/cata/quest%3D773/rite-of-wisdom) at the Ancestral Spirit. Kill eight Bristleback Interlopers and return to camp. |
| Ghost Howl | 770 | If you find the rare wolf and get the Demon Scarred Cloak, start its quest and take it to Skorn Whitecloud. |
| Wildmane | 24524, 24550 | Use the final totem by the pump, return to Una and meet Baine in Thunder Bluff. |
| Stonetalon Pass | 24540 | Start [War Dance](https://warcraft.wiki.gg/wiki/War_Dance) at about 37, 12 in Mulgore. Damage Orno until Baine intervenes. Two ambushers should attack Baine. Watch the stomp, charge, knockback, kill credit and closing lines. On a separate attempt leave during the scene, then return and retry. |
| Orgrimmar | 26397 | At level 10 after War Dance, get the Mark of Bloodhoof from Baine. Tal should offer the [quest flight](https://warcraft.wiki.gg/wiki/Walk_With_The_Earth_Mother) alongside normal flights. Deliver the mark to Garrosh. |
| Riding | 14087 | At level 20, open the riding letter and take the pamphlet to Kar Stormsinger in Bloodhoof Village. |

## Evidence and limits

The route uses the supplied 4.3.4 leveling guide, quest text, spell data, quest map areas and extracted terrain. Northern spawn positions use surviving sites from the supplied AzerothCore data checked against build 15595. Some camp positions, patrol radii, the wolf's route and speed, and dialogue delays are reconstructed. The [period account of War Dance](https://www.wowhead.com/quest%3D24540/war-dance) puts Baine's arrival near 80% health. The drum's one-in-three resistance chance is an estimate.

The server checks use an isolated database and simulated players. The route check supplies objective items and credits to test quest dependencies. Separate interaction checks exercise the trainers, cages, troughs, offering, drum, wells, Kyle, spirit rides, caravan, Red Rocks, village services, wind riders and finale. Check visual placement, sound timing, natural drop rates and pacing in the client.
