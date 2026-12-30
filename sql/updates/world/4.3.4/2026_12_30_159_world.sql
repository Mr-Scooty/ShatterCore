-- The Haunted Stable Hand offers a shortcut to the room of each defeated boss.
-- The Great Hall belongs to Silverlaine (slot 1), not Ashbury (slot 0).
UPDATE `conditions` SET `ConditionValue1` = 1, `Comment` = 'Haunted Stable Hand - Great Hall after Baron Silverlaine'
WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 12669 AND `SourceEntry` = 0
  AND `ConditionTypeOrReference` = 13 AND `ConditionValue1` = 0 AND `ConditionValue2` = 3 AND `ConditionValue3` = 2;

-- Teleport to Chapel, on the nave floor facing Springvale's dais.
DELETE FROM `spell_target_position` WHERE `ID` = 95303 AND `EffectIndex` = 0;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,`VerifiedBuild`) VALUES
(95303,0,33,-239.5,2252.8,100.90,0.387,0);
