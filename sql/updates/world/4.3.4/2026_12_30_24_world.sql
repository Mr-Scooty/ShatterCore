-- Exodus. Use the parked carriage's existing spellclick to start a personal ride.
DELETE FROM creature WHERE guid=9105004 AND id=44928 AND map=654;
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) VALUES
(9105004,44928,654,4714,4817,1,194,-1670.20,2519.60,97.95,4.08,30);
UPDATE creature_template SET npcflag=npcflag|16777216 WHERE entry=44928;
UPDATE creature_template SET ScriptName='npc_gilneas_stagecoach' WHERE entry=43336;
DELETE FROM spell_script_names WHERE spell_id=72767 AND ScriptName='spell_gilneas_summon_carriage';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (72767,'spell_gilneas_summon_carriage');
DELETE FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=44928 AND SourceEntry=72767;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(18,44928,72767,47,24438,10,'Stagecoach Carriage - Exodus in quest log');

-- Flank the Forsaken. Activate Hewell's existing ride option at Tempest's Reach.
UPDATE creature_template SET npcflag=npcflag|1, AIName='SmartAI' WHERE entry=38764;
UPDATE creature_template SET ScriptName='npc_gilneas_stout_mountain_horse' WHERE entry=38765;
UPDATE gossip_menu_option SET OptionType=1,OptionNpcFlag=1 WHERE MenuID=11079 AND OptionID=0;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=11079 AND SourceEntry=0;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(15,11079,0,47,24677,10,'Lord Hewell - offer a ride during Flank the Forsaken');
DELETE FROM smart_scripts WHERE entryorguid=38764 AND source_type=0 AND id IN (0,1);
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_param1,event_param2,action_type,action_param1,action_param2,target_type,comment) VALUES
(38764,0,0,1,62,100,11079,0,72,0,0,7,'Lord Hewell - On selecting ride - Close gossip'),
(38764,0,1,0,61,100,0,0,85,72772,2,7,'Lord Hewell - Player summons Stout Mountain Horse');
