-- Call to Arms is a repeatable Dungeon Finder reward. Use the same full-bag
-- Postmaster delivery as the other Dungeon Finder reward quests.
UPDATE `quest_template_addon` SET `SpecialFlags` = `SpecialFlags` | 9 WHERE `ID` = 29339;
