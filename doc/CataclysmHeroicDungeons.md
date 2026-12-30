# Cataclysm heroic dungeons in build 15595

Start with a level 85 character and an average item level of at least 329. Select **Specific Dungeons** and tick one heroic at a time. This lets you pick a route and check the last boss in each run. The **Random Cataclysm Heroic** pool (301) also includes later dungeons at higher gear levels.

On `playerbots`, use the `port-4.3.4` module with `AiPlayerbot.ApplyInstanceStrategies = 1`. Try a damage role so you can see how a bot tank positions enemies. Bots use the spells they know. Bring an interrupt and be prepared to handle a switch or vehicle yourself. Some achievement attempts need the group to leave enemies alive that bots normally kill.

| Dungeon | Map | Heroic queue | Encounters | Dungeon Finder completion | Heroic achievement |
| --- | --- | --- | --- | --- | --- |
| Blackrock Caverns | 645 | 323 | 5 | Ascendant Lord Obsidius | 5060 |
| Throne of the Tides | 643 | 324 | 4 | Ozumat | 5061 |
| The Stonecore | 725 | 320 | 4 | High Priestess Azil | 5063 |
| The Vortex Pinnacle | 657 | 319 | 3 | Asaad | 5064 |
| Halls of Origination | 644 | 321 | 7 | Rajh | 5065 |
| Lost City of the Tol'vir | 755 | 325 | 4 | Siamat | 5066 |
| Grim Batol | 670 | 322 | 4 | Erudax | 5062 |
| The Deadmines | 36 | 326 | 6 | Vanessa VanCleef | 5083 |
| Shadowfang Keep | 33 | 327 | 5 | Lord Godfrey | 5093 |

## Checks to repeat during a run

- Check [Luck of the Draw](https://worldofwarcraft.blizzard.com/en-us/news/2209011/luck-of-the-draw-buff) after entry and after replacing a member. A solo applicant should see three stacks. A four-player premade matched with one other player should see one stack each. A full premade should have none.
- Wipe during a phase change. Watch the boss, doors, hazards, passengers, party auras and achievement counters on the next pull. Try a burst of damage just before a threshold. Protected phases should end, even if a boss reaches 1 HP.
- After the first boss, try Dungeon Finder's teleport out and back, then disconnect and log back in. Check party membership, shortcuts, doors and completed bosses. With `AiPlayerbot.RandomBotQueueOnly = 1`, release after a full wipe and run back. Once you are alive and out of combat in the same instance, released bots should return through the entrance at half health. Regroup before pulling.
- Check for 70 Justice Points per boss encounter, one heroic equipment drop per ordinary encounter and two plus a Chaos Orb at the end. Allow for currency caps and separate quest, event and mount rolls. Loot Augh after Lockmaw and check the cache after Ozumat.
- For the [seven Archaeology quests](https://warcraft.wiki.gg/wiki/Archaeology_quests), bring 425 skill and the right keystone. Use a Highborne Scroll in Throne, a Dwarf Rune Stone in Blackrock, Stonecore or Grim Batol, and a Tol'vir Hieroglyphic in Vortex, Halls or Lost City. Check that only one keystone is consumed per instance and that late arrivals get the buff.

## Blackrock Caverns

If arriving via Finkle's Mole Machine, check **This Can Only Mean One Thing...** (28732) on arrival. Take Finkle's next quest before each target. After Rom'ogg, follow Raz through the trash and check his appearance on both bridges.

- **Rom'ogg Bonecrusher** pulls the party in at 66% and 33%. Break the chains and run clear of Skullcracker. For **Crushing Bones and Cracking Skulls** (5281), let Skullcracker kill ten Angered Earth elementals.
- **Corla, Herald of Twilight** starts three beams. Cover all lanes, rotate out before 100 stacks and interrupt Dark Command. For [Arrested Development](https://www.wowhead.com/cata/achievement=5282/arrested-development) (5282), instead let all three zealots evolve and kill them before Corla. Bot beam coverage works against this attempt.
- **Karsh Steelbender** should gain Superheated Quicksilver Armor under the molten stream. Watch the tank move him through it and back out. Let the buff expire once to check the fire elementals. For [Too Hot to Handle](https://www.wowhead.com/cata/achievement=5283/too-hot-to-handle) (5283), reach 15 stacks before killing him.
- **Beauty** and her two fighting pups pull together. Keep Runty safe on the first attempt. Killing him should enrage Beauty.
- **Ascendant Lord Obsidius** trades places with a shadow. Pick the boss back up and kite the three shadows. Keep everyone below four stacks of Crepuscular Veil for **Ascendant Descending** (5284). Check Finkle at the exit.

## Throne of the Tides

Check the entrance assignments for your faction. Clear the gauntlet and board the jellyfish together. Watch the bots step onto the curved deck and follow you off at the upper landing. After Lady Naz'jar, use the defense system and test the portal in both directions. Give the party time to follow through.

- **Lady Naz'jar** shields at 60% and 30%. Each wave has two witches and an honor guard. Interrupt the witches, avoid the moving vortices and check that the shield ends on an early clear. For [Old Faithful](https://www.wowhead.com/cata/achievement=5285/old-faithful) (5285), let a geyser deliver the last hit on a weakened add.
- **Commander Ulthok** leaves expanding fissures. Move him around the edge, avoid the impact and heal the player caught in Squeeze.
- **Mindbender Ghur'sha** releases Erunak at half health. Burn a controlled party member below half health before Enslave expires. Check that the party stops attacking the freed player. Dispel Absorb Magic or pause spell damage.
- **Ozumat** retreats at low health. Protect Neptulon, kill the three Sappers, then attack Ozumat during Tidal Surge. For [Prince of Tides](https://www.wowhead.com/cata/achievement=5286/prince-of-tides) (5286), keep the Behemoth alive until the surge and kill it during the buff. Check the cache and completion credit on retreat.

## The Stonecore

If available, turn in **Into the Stonecore** (28866) and take **Twilight Documents** (28815). Pick up the documents after Millhouse's last stand and take **Followers and Leaders** (28814). Check **Wayward Child** (28824) at Ozruk if you brought it from Deepholm.

- **Corborus** should break through the wall. Dodge the barrage, destroy the shards and watch for four charges during a burrow. Rock Borers should arrive steadily without multiplying with party size.
- **Slabhide** drops stalactites while airborne. Stand behind a rock relative to the boss for [Crystal Storm](https://www.wowhead.com/cata/npc=43214/slabhide). Check the combat log for the difference between a sheltered player and an exposed one. After the kill, try the portal back to the entrance and then return with the party.
- **Ozruk** sends three lines of spikes out with Ground Slam. Use the spike shield's bleed or reflect a damage-over-time spell off Elementium Bulwark to break Paralyze. Dispel anyone still stunned and move out before Shatter.
- **High Priestess Azil** alternates between the floor and a shielded phase with three thrown shards. Interrupt Force Grip and kite followers into a Gravity Well. Check that it shrinks and collapses after four kills. Kill 60 followers within ten seconds while Azil is engaged for **Rotten to the Core** (5287).

## The Vortex Pinnacle

Check that all five players can use the slipstreams. Test the rescue after falling and collect five Golden Orbs in one visit for [Extra Credit Bonus Stage](https://warcraft.wiki.gg/wiki/Extra_Credit_Bonus_Stage) (5289). Try the return slipstream after a wipe.

- **Grand Vizier Ertan** pulls the cyclones inward and expands the ring again. Face Lurking Tempests to keep them quiet. Loot the heart for **A Long Way from Home** (28779).
- **Altairus** changes the wind. Stand where the wind reaches you before the dragon. Turn in place and then cross the boss to check the buff changes with position. Dodge the moving twisters.
- **Asaad** casts Static Cling. Jump so you're airborne as each cast finishes for [No Static at All](https://www.wowhead.com/cata/achievement=5288/no-static-at-all) (5288). Enter the completed triangle and stay through the last tick of Supremacy of the Storm. Check **Vengeance for Orsis** (28760).

## Halls of Origination

Take **Penetrating Their Defenses** (28746) from Brann before starting the vault event. On the way, share Charged Shot and watch for the smaller enemies that split from Sun-Touched Servants. After Anraphet, wait for the party to board the Maker's Lift before moving it. Check that everyone rides up and walks off together. Try the last stop after all four upper bosses fall.

- **Temple Guardian Anhuur** shields twice. Send a runner to each beacon at the same time. Protect both ten-second interactions from vipers, then interrupt the hymn on the bridge. Stop each hymn within 15 seconds for [I Hate That Song](https://www.wowhead.com/cata/achievement=5293/i-hate-that-song) (5293).
- **Earthrager Ptah** splits at half health. Clear both horrors and all eight scarabs, then finish the boss. Stay on a camel and avoid Earth Spike, the vortex and quicksand for **Straw That Broke the Camel's Back** (5294).
- **Anraphet** activates after the four wardens. For [Faster Than the Speed of Light](https://www.wowhead.com/cata/achievement=5296/faster-than-the-speed-of-light) (5296), clear the Vault of Lights within five minutes. Move out of persistent Alpha Beam pools. Check Brann's turn-in and take **Doing it the Hard Way** (28753).
- **Isiset** splits twice. Look away from Supernova and focus one image at a time. Watch which abilities survive each split.
- **Ammunae** grows pods that heal him. Kill pods promptly and stay clear of clouds from dead spores.
- **Setesh** opens attackable heroic portals. Kill each portal early to limit reinforcements. Let one last longer to see the add waves.
- **Rajh** spends energy, then returns to the center to recharge. Interrupt the orb and leap and avoid Solar Fire. Kill him before he completes a recharge for [Sun of a....](https://www.wowhead.com/cata/achievement=5295/sun-of-a) (5295). Save Rajh for last to check all four upstairs quest objectives.

## Lost City of the Tol'vir

Take **Targets of Opportunity** (28781) and **The Source of Their Power** (28783) from Captain Hadan. Kill both Oathsworn Captains. After the ground encounters, try the wind tunnels from different sides of the city.

- **General Husam** throws players, lays traps and sends Shockwave in four directions. Check that each mine explodes only once, including during Detonate Traps.
- **Lockmaw and Augh** share a journal encounter. Watch the crocolisks switch to the marked player. Kill 20 within ten seconds for [Acrocalypse Now](https://www.wowhead.com/cata/achievement=5291/acrocalypse-now) (5291). Let Augh finish his entrance, avoid his spin and finish him for the heroic loot and points. Wiping on Augh should let the group retry him.
- **High Prophet Barim** enters Repentance at half health. Watch the phoenix lay a trail of fire, become an egg and revive. For [Kill It With Fire!](https://www.wowhead.com/achievement=5290/kill-it-with-fire) (5290), draw Soul Fragments through fire and defeat three while burning. Kill the Harbinger to return.
- **Siamat** starts shielded. Keep track of the third Servant to spawn. Its death ends the shield. Stand close enough to the dying Servants to gain Lightning Charge. Have three stacks when Siamat dies for [Headed South](https://www.wowhead.com/achievement=5292/headed-south) (5292).

## Grim Batol

Take **Soften them Up** (28852), **Kill the Courier** (28853) and **Closing a Dark Chapter** (28854) as available. Free the five drakes and board together. Check shared kill credit from the bombing run. Watch for packs that survived with reduced health when you return on foot.

- **General Umbriss** summons troggs until Frenzy at 30%. Heal the bleeding tank above 90%, sidestep Ground Siege and get out of the Blitz path. For [Umbrage for Umbriss](https://www.wowhead.com/cata/achievement=5297/umbrage-for-umbriss) (5297), kill a Malignant Trogg near him and finish the boss while Modgud's Malice lasts.
- **Forgemaster Throngus** cycles through shield, swords and mace in random order. Move behind the flaming shield, watch for stacking burns from the swords and kite the mace around the lava patches. Impaling Slam should release its passenger.
- **Drahga Shadowburner** mounts Valiona at 30%. Kill the fixating spirit before it reaches its target and get behind Valiona for Devouring Flames. At 20% health she should retreat. Check that Drahga becomes vulnerable again and drops the quest missive.
- **Erudax** creates a safe eye for Shadow Gale. Stay inside through the last pulse. Slow and kill **both** Faceless Corruptors. For **Don't Need to Break Eggs to Make an Omelet** (5298), stop them before either starts casting Twilight Corruption on an egg. Watch for Shield of Nightmares and interrupt their heal.

## The Deadmines

For Alliance, take **The Foreman** (27756) and keep Horatio's communicator. Watch for offers of **The Carpenter**, **The Machination** and **The Admiral** as you reach the rooms. Check the Horde assignments separately. Try a cannon and free a monkey on the way to the ship.

- **Glubtok** blinks between Fists and moves to the center at half health. Avoid the rotating Fire Wall for [Ready for Raiding](https://www.wowhead.com/cata/achievement=5366/ready-for-raiding) (5366). Check eligibility separately for someone the wall hits.
- **Helix Gearbreaker** rides the Oaf, then the party. Spread for chest bombs. Kill 20 Mine Rats released on crashes for [Rat Pack](https://www.wowhead.com/achievement=5367/rat-pack) (5367). Once the Oaf dies, check that Helix can be killed.
- **Foe Reaper 5000** activates after the four machines. Have a player drive the Prototype Reaper to deal with Molten Slags while the group dodges Harvest and Overdrive. Keep the prototype at or above 90% throughout for [Prototype Prodigy](https://www.wowhead.com/cata/achievement=5368/prototype-prodigy) (5368).
- **Admiral Ripsnarl** vanishes into fog at 75%, 50% and 25%. Kill Vapors before they grow. For [It's Frost Damage](https://www.wowhead.com/cata/achievement=5369/its-frost-damage) (5369), let three complete Coalesce. The party should stay in the dungeon after Ripsnarl dies.
- **"Captain" Cookie** throws good and rotten food. Clear Nauseated with good food and keep your stacks below two for [I'm on a Diet](https://www.wowhead.com/cata/achievement=5370/im-on-a-diet) (5370). Check for the note on the deck. Heroic completion is still pending.
- **Vanessa VanCleef** starts the nightmare sequence from the note. Open all four steam valves, escape the fire, defeat the nightmares, pass the lightning traps and rescue the family. Engage Vanessa within five minutes of Nightmare Elixir for [Vigorous VanCleef Vindicator](https://www.wowhead.com/cata/achievement=5371/vigorous-vancleef-vindicator) (5371). Each player should grab a different rope at 50% and again at 25%. Move away at 1% and let Powder Explosion finish. Check the finder reward and your faction's quest turn-ins on deck.

## Shadowfang Keep

Follow Packleader Ivar Bloodfang for Alliance or Deathstalker Commander Belmont for Horde through four quests. Let each scene finish and check the doors. The [Haunted Stable Hand](https://warcraft.wiki.gg/wiki/Haunted_Stable_Hand) should unlock a shortcut after Silverlaine, Springvale and Walden in turn. Try each destination from the entrance. The bots should approach the stable hand and choose the same option as you. Check the Chapel landing and the gargoyles on the wall walk.

- **Baron Ashbury** brings party members to 1 HP with Asphyxiate. Bots normally let Stay of Execution heal once before interrupting. Interrupt before the first heal yourself for [Pardon Denied](https://www.wowhead.com/cata/achievement=5503/pardon-denied) (5503), with the healer ready. Watch for Dark Archangel Form at 25%.
- **Baron Silverlaine** summons a different spirit at 90%, 60% and 30%. Dispel Cursed Veil and check the wolves when Wolf Master Nandos appears.
- **Commander Springvale** spends three Unholy Power charges on a frontal shield attack or Word of Shame. Fight in the room, move out of Desecration and interrupt every Unholy Empowerment from the adds for [To the Ground!](https://www.wowhead.com/cata/achievement=5504/to-the-ground) (5504).
- **Lord Walden** throws mixtures. Move during green toxin pulses to avoid the stacking slow and stun. Stand still during red pulses at low health. Check whether moving late in a red cloud produces the damage and critical strike buff.
- **Lord Godfrey** summons ghouls and channels Pistol Barrage in a cone. Line up the ghouls in front and move clear. Let the barrage kill 12 ghouls in one pull, then defeat him for [Bullet Time](https://www.wowhead.com/cata/achievement=5505/bullet-time) (5505). Interrupt Cursed Bullets or remove the curse.

## Rewards and repeat runs

- Complete all nine for **Cataclysm Dungeon Hero** (4844). After the 27 encounter achievements, check [Glory of the Cataclysm Hero](https://www.wowhead.com/cata/achievement=4845/glory-of-the-cataclysm-hero) (4845) and one mailed **Reins of the Volcanic Stone Drake** (62900).
- Try a specific heroic, kill a boss, then try the random queue. The [4.3 lockout rule](https://www.wowhead.com/news/4-3-patch-notes-updated-195967) keeps the specific daily save intact. A random match can return you to the same dungeon in a fresh instance. In a mixed group, each player's original selection matters.
- With the standard currency settings, a [random heroic](https://www.bluetracker.gg/wow/topic/us-en/3615104-43-valor-changes/) grants up to 150 Valor toward the weekly 1,000 cap. Check a further run for [150 Justice](https://github.com/The-Cataclysm-Preservation-Project/Cataclysm-Documentations/blob/master/Currencies.md). A specific queue pays the boss rewards only. If Call to Arms is enabled, check the satchel on a solo player assigned the advertised shortage role.
- For a [guild run](https://worldofwarcraft.blizzard.com/en-us/news/2113741/guild-advancement-and-you), bring at least three guild members. Check the guild achievement, Dungeon Challenge count and weekly reset. The default heroic guild XP multiplier is 1.5. An explicit `Guild.XPHeroicDungeonModifier` in the active configuration takes precedence.

## Evidence and checks that need a client

The encounter and item lists come from build 15595's `JournalEncounter`, `JournalEncounterSection`, `JournalEncounterItem` and `DungeonEncounter` tables. Difficulty spells, achievement criteria and queue entries were compared with the 4.3.4 Deadly Boss Mods, LittleWigs, QuestCompletist and Zygor data where available. One exception in the client data is achievement 5294. Its description names Ptah but its map field points to Lost City. The server already corrects that field to Halls of Origination.

Please check visual timing, transport motion, cover and bot movement in particular. The server data leaves some values uncertain, including rare trash drop rates, a few melee multipliers, rat counts per crash, some add cooldowns, the ship crew's positions and the timing of gargoyle pulls. Ozumat's opening follows the add spells and DBM timing, roughly 95 seconds. Rajh's leap uses the spell's 10 energy cost. The journal lists 60 seconds and 20 energy respectively. Reports on [Walden's red toxin](https://www.wowhead.com/cata/npc=46963/lord-walden) differ. The movement check follows the period addon warnings.
