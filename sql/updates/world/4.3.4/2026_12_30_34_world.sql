-- Restore the cave-in when returning to Hands after A Trip to Ironforge.
-- Pack Your Bags removes detection as Milo flies the player to Kharanos.
DELETE FROM `spell_area` WHERE `spell`=70042 AND `area` IN (132,800) AND `quest_start`=24490;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`flags`,`quest_start_status`,`quest_end_status`) VALUES
(70042,132,24490,24492,3,64,11),
(70042,800,24490,24492,3,64,11);
