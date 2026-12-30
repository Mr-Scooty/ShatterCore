# The Lost Isles · Cataclysm 4.3.4 (15595)

Start with a goblin finishing **Life Savings** (14126) on Kezan. The island shares map 648 with Kezan. Teleporting a fresh character to the island skips the rewards and phase changes that lead into the rescue.

## Quest coverage

Of 81 records filed under zone 4720, 73 belong to the playable route. Each character can do **71**. A male goblin gets 25203 and 25243, and a female goblin gets 25202 and 25244. Quests 25266 and 25267 take the player onward to Durotar and Orgrimmar and are counted separately.

* 14474 is the playable version of *Goblin Escape Pods*. The old 14001 has no giver or turn-in.
* The unavailable records are 24860, 24935, 24936, 25124, 25225, 25231 and 25903. They do not gate progression.

## In-game checks

The IDs below follow one valid route. Quests handed out together can usually be done in either order.

| Phase | Quest IDs | What to check |
| --- | --- | --- |
| 170 | 14239, 14474, 14014, 14019, 14473, 14248 | Let Doc finish the rescue. Open several pods and check survivor credit. Help Wanted should wait for all three beach jobs. |
| 170 | 14021, 14031, 14233, 14234, 14235, 14236, 14303 | Follow the miner to the end, photograph all four markings, recover the letter, and use the Weed Whacker. Ask Dampwick for a replacement if the escort is lost. |
| 171 | 14237, 14238, 14240 | Check the scout at Kilag, use the Infrared Heat Focals to reveal the assassins, and ride Bastia. Test Kilag's replacement options. |
| 172 | 14241, 14242 | Ride the Gyrochoppa, swim below deck and speak with Thrall. |
| 179 | 14326, 14243, 14445, 14244, 14245 | Use Lightning Strike to defeat 50 sailors. Land by Thrall, use the sling and activate the plunger. The town and turn-in should appear immediately. |
| 180 | 27139, 24671, 24741, 24744, 24816, 24817, 24856, 24858, 24859, 24864, 24868 | Test the chickens, shark controller, banners, hides and hatchlings. Follow Ace's procession to the Faceless encounter. |
| 181 | 24897, 24901, 24924, 24925, 24929 | Defend the town with the cannon. Turn in Free the Captives and Send a Message in either order. Both are required. |
| 182 | 24937, 24940, 24942, 24945, 24946, 24952, 24954, 24958 | Stomp zombies, finish the pygmy and powder jobs and launch from Coach Crosscheck. Credit comes on landing. Check Sassy after Volcanoth. |
| 183 | 25023, 25024, 25093, 25058, 25066, 25098, 25099, 25100 | Fly with Sassy to Warchief's Lookout, repel the paratroopers, recover the heads and detonate the mines. Return to the lookout for the fighter mission and ride Bastia again. |
| 183 | 25109, 25110, 25122, 25123, 25125, 25184 | Give Greely the cola. Take both quests from her following copy. Rescue the prisoners, smash the soulstone and take the northern cart. Check that Greely still offers the tunnel quest after both turn-ins. |
| 184 | 25200, 25202 or 25203, 25201, 25204, 25207, 25213, 25214, 25243 or 25244, 25251 | Finish the oil works and Slave Pits. Check that each cage counts once. Finish both the rescues and the personal quest, then wear the Ultimate Footbomb Uniform and fight Gallywix. He surrenders near 5% and the dialogue plays. |
| 185 and mainland | 25265, 25266, 25267 | Speak with Thrall and Sassy, sail to Durotar and take the battleworg through the Orgrimmar gate. Deliver the message to Garrosh. |

For recovery testing, abandon and retake 14245, 24958 or 25184 before handing it in. The original giver should be available again. In the labor mine, log out after rescuing one friend and check the party on return. With two goblins, verify that replacing the miner or rescuing a named captive leaves the other player's progress alone.

## Evidence and limits

The quest flags, objective and giver tables, area records, spell effects, vehicle seats, quest markers and recorded movement paths in the project are the primary references. The [goblin walkthrough](https://www.tentonhammer.com/guides/wow-cataclysm-goblin-zone-walkthrough) describes the trip into Orgrimmar. The [Kezan and Lost Isles route](https://www.wow-pro.com/source-code-kezan-the-lost-isles/) describes the mine party and quest order. The [Infrared = Infradead quest](https://www.wowhead.com/cata/quest=14238/infrared-infradead) describes how to use the goggles.

Server-side checks used a copy of the world database, simulated characters and accelerated time. Both routes were checked for quest eligibility and phase transitions by setting earlier rewards. Separate scenarios exercised the quest interactions, including two players sharing the mine, all 50 sailor credits, 10 fighter credits, the northern cart, the surrender and the battleworg arrival. Some tests relocated characters or injected damage.

The damage check for [Unload Toxic Assets](https://www.wowhead.com/cata/spell=74000/unload-toxic-assets) uses the level scaling on the periodic aura. Its triggered missile receives that scaled amount. Applying the multiplier on both spells used to destroy a fresh uniform in one tick. The [final encounter](https://warcraft.wiki.gg/wiki/Final_Confrontation) can still damage or destroy the uniform. If ejected, return for another one.

The sling speed and Sassy's exact lookout position are estimates based on the path, turn-in marker and terrain. The client still needs to confirm scene timing, camera movement, vehicle controls and the full journey without skips.
