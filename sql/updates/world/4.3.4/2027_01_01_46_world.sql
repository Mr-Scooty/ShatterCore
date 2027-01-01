-- Fall of Deathwing begins on the Wyrmrest summit. Use the same
-- destination as the summit portal, without completing the first wing.
UPDATE `lfg_dungeon_template` SET `position_x`=-1804.57, `position_y`=-2395.07, `position_z`=341.355, `orientation`=0.0836013 WHERE `dungeonId`=417;
UPDATE `instance_encounters` SET `lastEncounterDungeon`=417 WHERE `entry`=1299 AND `creditEntry`=111533;

-- Both wings use the same reward quests. Keep each wing's weekly
-- completion counter in the dungeon finder, independent of the quest log.
UPDATE `quest_template_addon` SET `SpecialFlags`=`SpecialFlags` | 1 WHERE `ID` IN (30110,30111);
