# Dragon Soul Raid Finder test route

Use the Raid Finder on client build 15595 with a level 85 character and average item level 372 or higher. Select **Siege of Wyrmrest Temple** first. Walking into map 967 on 25 normal uses a separate ruleset. The [original Raid Finder guide](https://www.wowhead.com/guide/guide-to-dragon-soul-lfr-difficulty-621) and [Blizzard's 4.3 hotfixes](https://worldofwarcraft.blizzard.com/en-us/news/4023884) describe the two wings.

## Queue and recovery

- [ ] Check that **Fall of Deathwing** unlocks with the Siege achievement (6106). Check again after logout.
- [ ] Queue with a mix of roles. Expect two tanks, six healers and 17 damage dealers. The tanks should have assistant or leader permissions.
- [ ] With queue-only bots enabled, check that the reserve characters enter the raid and can return after a wipe. Only fresh Siege recruits receive raid gear. Existing gear, faction, level and achievement checks apply to each applicant. A second-wing queue needs eligible characters who have completed Siege.
- [ ] After a disconnect, wipe or replacement, check the party, instance ID, portals and previously defeated encounters. A fresh Fall group starts on the summit and should have no kills or new loot locks for the first four bosses. Check that Lord Afrasastrasz cannot change the difficulty buff in Raid Finder.

## Encounter checks

| Encounter | What to check |
| --- | --- |
| Morchok | One boss. Stack for Stomp, split Resonating Crystal damage, then use the pillars to hide from Black Blood. Confirm the drakes open after the kill. |
| [Warlord Zon'ozz](https://www.icy-veins.com/wow/warlord-zon-ozz-strategy-guide-normal-heroic) | Dispel Disrupting Shadows without the knockback. Let the Void bounce and check its return, the removal of Focused Anger and the end of Black Blood. |
| [Yor'sahj](https://www.icy-veins.com/wow/yor-sahj-the-unsleeping-strategy-guide-normal-heroic) | Three globules. Digestive Acid hits a single target. Each absorbed blue globule summons one Mana Void, including when paired with yellow. Check mana restoration and Deep Corruption. |
| [Hagara](https://www.icy-veins.com/wow/hagara-the-stormbinder-strategy-guide-normal-heroic) | Clear the iris event. Check four binding crystals, slower walls and four conductors. Neither Ice Tomb nor Collapsing Icicle should appear. Confirm wing completion. |
| [Ultraxion](https://www.icy-veins.com/wow/ultraxion-strategy-guide-normal-heroic) | Finish the summit event. Everyone can use Heroic Will for Hour of Twilight. Fading Light targets the active tank. Check two crystals of each colour and watch for the six-minute enrage. |
| [Warmaster Blackhorn](https://www.icy-veins.com/wow/warmaster-blackhorn-strategy-guide-normal-heroic) | Defend the Skyfire, kill six assault drakes and check the elite adds. No sappers. Vengeance should reach 25% at half health. |
| [Spine](https://www.icy-veins.com/wow/spine-of-deathwing-strategy-guide-normal-heroic) | Check the absence of Fiery Grip and Searing Plasma. Use nine absorbed bloods to expose each tendon, remove all three plates, then check the cache and passage to the Maelstrom. |
| [Madness](https://www.icy-veins.com/wow/madness-of-deathwing-strategy-guide-normal-heroic) | Use the launch pads, kill all four limbs and finish the head. Verify the final cache and completion of Fall. |

## Loot and rewards

- [ ] Check level 384 equipment and tier tokens for bosses one through six, then level 390 gear on Spine and weapons on Madness. Check that no Essence of Destruction, legendary quest drops or decoder ring appear. Verify that normal and heroic runs still have their own loot.
- [ ] Check the [+100 Need bonus for the assigned role](https://www.bluetracker.gg/wow/topic/gb-en/2793451473-raid-finder-loot-rules-update/). A winner loses the bonus on the next copy from that kill under [patch 4.3.2](https://worldofwarcraft.blizzard.com/en-us/news/4389517). Repeat the boss with an eligible player. Only the eligible player should be able to win, pick up or receive that loot.
- [ ] Check [250 Valor per wing per week](https://worldofwarcraft.blizzard.com/en-us/news/3615104/43-valor-changes), subject to the character's weekly cap. Repeat one wing before doing the other. The repeat should award Justice and leave the other wing's Valor available.

## Tuning to verify in game

The period guides report rounded health values and disagree on Zon'ozz and Hagara. Those two bosses keep the existing health settings. The server still uses its 70% damage profile where an LFR value is unavailable. The Void return uses five to seven bounces with an eleven-stack fallback. The loot model uses five equipment and token draws per kill based on the existing Madness cache, with estimated weights for uncommon drops. Role eligibility uses item restrictions, stats and proc-specific rules. These are reconstruction choices. Record combat numbers, timestamps, assigned roles and item IDs when reporting differences.
