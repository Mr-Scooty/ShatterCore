# Ghostlands testing guide for 4.3.4 (15595)

Let the world updater apply `2026_12_30_112_world.sql` through `2026_12_30_117_world.sql`. Use a character with GM mode off. A blood elf mage can check the extra Tranquillien quests. Use another Horde race for the alternate handoff.

## Arriving in Tranquillien

- From Fairbreeze Village, follow Missing in the Ghostlands (9144), The Fallen Courier (9147) and Delivery to Tranquillien (9148). Check the Horde command board on a separate character at level 10.
- Arcanist Vandril offers The Forsaken (9327 for blood elves or 9329 for other Horde). After picking it up, check that the board has stopped offering Ghostlands (28560). Return via High Executor Mavren to unlock the village quests.
- Check Innkeeper Kalarin's trade and hearthstone options. The extra Trick or Treat! option should appear only during Hallow's End while eligible. Check your class trainer and Skymaster Sunwing's connections to Silvermoon and Fairbreeze.
- Check Suncrown Village, Goldenmist Village and Windrunner Village. Kill Anok'suten (9315) and collect both heads for Wanted: Knucklerot and Luzran (9156). The Lady's Necklace (9175) starts from a drop at Windrunner Spire and leads to Journey to Undercity (9180).
- At level 15, test the two repeatable handoffs for Rotting Hearts and Spinal Dust (9216–9219) and check your Tranquillien reputation at Provisioner Vredigar. A blood elf mage can also check Arcane Reavers (9487) and A Simple Robe (9488).

## Sentinels and the Farstriders

- Explore An'daroth and kill 12 Sentinel Spies (9160). Watch the leader stop to question sentries. Collect all three sets of plans (9163). Turn in Deliver the Plans to An'telas (9166) to Magister Sylastor. He should warn you and two night elves should attack you.
- At An'owyn, watch the infiltrators stop to salute the sentries. Loot a Crystal Controlling Orb and use it on the Night Elf Moon Crystal (9169). Check the altar summon for Vanquishing Aquantion (9174) and poison all three food racks at Zeb'Nowa (9275). Clear nearby enemies to avoid interrupted casts.
- Enter the Amani Catacombs and burn ten separate remains (9193). For Escape from the Catacombs (9212), have two group members take the quest. Stay with Lilatha through the cage, the two attackers and the run to safety. Check credit for both nearby players and listen for Captain Helios to answer her report. On a separate attempt, her death should fail the escort.

## Deatholme and the handoffs

- Go directly to Ranger Vynna at level 15 or take The Farstrider Enclave (9282) from Kaendris first. Starting The Traitor's Shadow (9161) should retire that introduction. Read the journal at Dawnstar Spire, return it to Vynna and bring it to Kaendris. Recover the stones from both ziggurats (9176).
- At level 17, follow The Sanctum of the Sun (9151) and War on Deatholme (9220). Check that Janeda offers A Restorative Draught (9877) after the war quest. Renzithen can replace a lost draught during Captives at Deatholme (9164). Rescue Varnis, Enith and Vedoran. Kill all four lieutenants for 9170. Look for Borgoth at (32.7, 90.5) or (40.9, 83.1) and Masophet at (35.8, 89.1) or (29.3, 88.9). Each should occupy just one of his two sites.
- Loot Dar'Khan's head and turn in The Traitor's Destruction (9167). Only then should Kaendris offer Hero of the Sin'dorei (9328) to blood elves or Friend of the Sin'dorei (9811) to other Horde. Deliver the head to Lor'themar. Blood elves follow 9621, 9626 and 9627. Other Horde, including goblins, follow 9812 and 9813.

## Hatchet Hills

Fly to Zul'Aman with a known route or approach the outdoor camp on foot. Check for Kiz Coilspanner, the Darkspears, Farstriders and Silver Covenant. Budd's expedition and the two old raid quests should be gone. Watch the Silvermoon messenger approach Vereesa, Halduron and Vol'jin, salute and deliver the message. The council should finish before the messenger returns up the road.

## Reference and test limits

The comparison used AzerothCore's Ghostlands script and world tables, QuestCompletist, the 4.3.4 Zygor Horde leveling and dungeon guides, and the local client data. [Hatchet Hills](https://warcraft.wiki.gg/wiki/Hatchet_Hills) documents the change of occupants. The [Silvermoon Messenger transcript](https://warcraft.wiki.gg/wiki/Silvermoon_Messenger) gives the speaker order. The route covers 59 active Ghostlands quests, two mage quests, the necklace handoff and five follow-ups outside the zone. It excludes seasonal events and the instance itself.

The messenger's dialogue and emotes use broadcasts 51668–51687. The pauses and approach path are estimates. For Shadowpine Oracles, Dark Offering uses the base 180-health sacrifice because the calculated 396-health charge exceeds their maximum health. Check the pacing of the council and the escort, combat difficulty and visual effects in the client.
