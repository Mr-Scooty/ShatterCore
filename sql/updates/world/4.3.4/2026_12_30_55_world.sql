-- Northshire has a separate introduction for Alliance visitors, without the human class trainer detour.
UPDATE `quest_template_addon` SET `AllowableClasses` = 0, `AllowableRaces` = 2098252 WHERE `ID` IN (29078, 29079, 29080, 29081, 29082, 29083);
UPDATE `spell_area` SET `racemask` = 2098253 WHERE `spell` = 80209 AND `quest_start` = 26391 AND `area` IN (9, 59);

-- Each version of The Rear is Clear should enable Milly's quest once.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 19 AND `SourceGroup` = 0 AND `SourceEntry` = 26391 AND `ElseGroup` = 4 AND `ConditionTypeOrReference` = 8 AND `ConditionValue1` = 28819;

-- McBride sends players to kill Kurtok. Bartlett at Goldshire offers the flight to Stormwind.
DELETE FROM `creature_queststarter` WHERE (`id` = 42938 AND `quest` = 26390) OR (`id` = 43000 AND `quest` = 26394);
UPDATE `creature_template` SET `npcflag` = `npcflag` & ~2 WHERE `entry` IN (42938, 42940);
