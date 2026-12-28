-- Ragefire Chasm (389). SMART_EVENT_FRIENDLY_HEALTH_PCT passes the injured
-- unit as the invoker. Target 9 with no range discards that selection.
UPDATE `smart_scripts` SET `event_param3`=40, `target_type`=7
WHERE `entryorguid`=11319 AND `source_type`=0 AND `event_type`=74 AND `action_param1`=11986;

-- Bazzalan uses the melee NPC poison, not a rogue's weapon proc.
UPDATE `smart_scripts` SET `action_param1`=744, `comment`='Bazzalan - In Combat - Cast Poison'
WHERE `entryorguid`=11519 AND `source_type`=0 AND `id`=1;

-- Constrain Curse of Weakness to spell range. Fire Nova already selects
-- enemies around its caster; casting once per threat entry interrupts itself.
UPDATE `smart_scripts` SET `target_param1`=30
WHERE `entryorguid`=11518 AND `source_type`=0 AND `action_param1`=11980;
UPDATE `smart_scripts` SET `target_type`=2, `comment`='Taragaman the Hungerer - In Combat - Uppercut victim'
WHERE `entryorguid`=11520 AND `source_type`=0 AND `action_param1`=18072;
UPDATE `smart_scripts` SET `target_type`=1, `comment`='Taragaman the Hungerer - In Combat - Cast Fire Nova'
WHERE `entryorguid`=11520 AND `source_type`=0 AND `action_param1`=11970;

-- SMART_ACTION_SET_INST_DATA, type 1 (SetBossState). Slots are RCDataTypes,
-- independent of DungeonEncounter.dbc bits and the final LFG kill (11520).
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (11517,11518,11519,11520) AND `id` BETWEEN 2 AND 4;
INSERT INTO `smart_scripts` (`entryorguid`,`id`,`event_type`,`event_flags`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`target_type`,`comment`) VALUES
(11517,2,4,2,34,0,1,1,1,'Oggleflint - On Aggro - Encounter in progress'),
(11517,3,7,2,34,0,2,1,1,'Oggleflint - On Evade - Encounter failed'),
(11517,4,6,2,34,0,3,1,1,'Oggleflint - On Death - Encounter done'),
(11518,2,4,2,34,1,1,1,1,'Jergosh the Invoker - On Aggro - Encounter in progress'),
(11518,3,7,2,34,1,2,1,1,'Jergosh the Invoker - On Evade - Encounter failed'),
(11518,4,6,2,34,1,3,1,1,'Jergosh the Invoker - On Death - Encounter done'),
(11519,2,4,2,34,2,1,1,1,'Bazzalan - On Aggro - Encounter in progress'),
(11519,3,7,2,34,2,2,1,1,'Bazzalan - On Evade - Encounter failed'),
(11519,4,6,2,34,2,3,1,1,'Bazzalan - On Death - Encounter done'),
(11520,2,4,2,34,3,1,1,1,'Taragaman the Hungerer - On Aggro - Encounter in progress'),
(11520,3,7,2,34,3,2,1,1,'Taragaman the Hungerer - On Evade - Encounter failed'),
(11520,4,6,2,34,3,3,1,1,'Taragaman the Hungerer - On Death - Encounter done');
