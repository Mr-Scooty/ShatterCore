-- The Wrong Sequence. Only players who fed the Firelands sequence to
-- the controller should see the fires on the pillars at the Masters' Gate.
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`)
SELECT `guid`,7,1000 FROM `gameobject` WHERE `map`=646 AND `id`=205196
ON DUPLICATE KEY UPDATE `invisibilityType`=7,`invisibilityValue`=1000;

DELETE FROM `spell_area` WHERE `spell`=49416 AND `area`=5394 AND `quest_start` IN (27058,27059);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES
(49416,5394,27058,66,3),
(49416,5394,27059,66,3);
