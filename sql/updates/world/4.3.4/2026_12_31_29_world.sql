-- Exodus (24438). The parked coach uses the same harness and hitch points as
-- the moving one. Only this spawn carries the clickable carriage (44928).
UPDATE `creature` SET `id` = 43336 WHERE `guid` = 9105004 AND `map` = 654 AND `id` = 44928;

DELETE FROM `vehicle_accessory` WHERE `guid` = 9105004 AND `seat_id` IN (0, 1, 2);
INSERT INTO `vehicle_accessory` (`guid`, `accessory_entry`, `seat_id`, `minion`, `description`) VALUES
(9105004, 43338, 0, 1, 'Greymane Manor - Stagecoach Horse'),
(9105004, 43338, 1, 1, 'Greymane Manor - Stagecoach Horse'),
(9105004, 44928, 2, 1, 'Greymane Manor - Stagecoach Carriage');

-- InstallAccessory uses a ride spell. Only the horses and parked carriage
-- may board the harness. Players still click the carriage to cast 72767.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 43336 AND `spell_id` = 46598;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(43336, 46598, 1, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 43336 AND `SourceEntry` = 46598;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(18, 43336, 46598, 0, 31, 3, 43338, 'Stagecoach Harness - Only Stagecoach Horse'),
(18, 43336, 46598, 1, 31, 3, 44928, 'Stagecoach Harness - Only parked Stagecoach Carriage');
