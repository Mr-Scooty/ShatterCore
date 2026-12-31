-- Well of Eternity (939). Illidan is summoned at the saved checkpoint.
-- Shadowcloak (105915) already supplies vehicle 1856. A second kit on the
-- template causes the server to tear down an installed vehicle on spawn.
UPDATE creature_template SET VehicleId=0 WHERE entry=55500 AND VehicleId=1856;
-- The marchers, Nether portal, departure and epilogue actors are scripted.
DELETE FROM creature WHERE map=939 AND id IN (55500,54500,56087,57117,57913,56102);
UPDATE creature_template SET ScriptName='npc_woe_chromie' WHERE entry=57913;

-- Nozdormu directs the player to Alurmi at the entrance. She also appears
-- at the final cache when the encounter ends.
DELETE FROM creature WHERE map=939 AND id=57864 AND guid=9000900;
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseId,position_x,position_y,position_z,orientation,spawntimesecs)
VALUES (9000900,57864,939,5788,5993,2,169,3235.4,-4989.8,194.177,4.21,7200);

-- Use normal group kill credit, including kills made by pets. Varo'then
-- can be sacrificed by Mannoroth so his archive is handled in the encounter.
UPDATE creature_template SET KillCredit1=57856 WHERE entry IN (55503,54500);
UPDATE creature_template SET KillCredit1=57857 WHERE entry=54645;
DELETE FROM smart_scripts WHERE entryorguid=54645 AND source_type=0 AND event_type=6 AND action_type=33 AND action_param1=57857;

-- The first Legion Demon blocks the entrance. Illidan's escort handles
-- the immunity of the three ward packs separately.
UPDATE creature_template SET unit_flags=unit_flags & ~256 WHERE entry IN (55503,55510,55739);
UPDATE creature_template SET AIName='SmartAI' WHERE entry=55656 AND ScriptName='';
DELETE FROM smart_scripts WHERE entryorguid=55656 AND source_type=0 AND id=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,target_type,comment)
VALUES (55656,0,0,0,100,4500,8000,11000,15000,11,107840,2,'Dreadlord Defender - In combat - Carrion Swarm');

-- The blade uses seat 0. The six accessory strike points use seats 1-6.
DELETE FROM npc_spellclick_spells WHERE npc_entry=54969 AND spell_id=46598;
INSERT INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type) VALUES (54969,46598,1,0);
UPDATE spell_proc SET SpellPhaseMask=0 WHERE SpellId=108124;

-- Comparable heroic melee values for the Hour of Twilight tier. The
-- portal army uses reduced damage because Illidan and Tyrande fight them.
UPDATE creature_template SET DamageModifier=CASE
 WHEN entry IN (55085,54969,55419) THEN 65
 WHEN entry IN (55503,54500,54927,55656,55510) THEN 32
 WHEN entry IN (55739,56001,56002,56073,55519) THEN 6
 ELSE 18 END
WHERE entry IN (55085,54969,55419,55503,54500,54927,55656,55510,55739,56001,56002,56073,55519,55426,55453,56036,54612,54589,56579,54645,55654,54747,54882,54883,54884);

-- JournalEncounterItem 290-292. One item from Peroth'arn, one from the
-- Royal Cache, two different items and the existing Chaos Orb from the Minor Cache.
UPDATE creature_loot_template SET Chance=0, GroupId=1 WHERE Entry=55085 AND Item BETWEEN 72827 AND 72832;
UPDATE creature_template SET lootid=0 WHERE entry IN (54853,54969,55419);
DELETE FROM creature_loot_template WHERE Entry IN (54853,54969,55419);
DELETE FROM reference_loot_template WHERE Entry=93900;
INSERT INTO reference_loot_template (Entry,Item,Chance,GroupId) VALUES
(93900,72839,0,1),(93900,72840,0,1),(93900,72841,0,1),(93900,72842,0,1),
(93900,72843,0,1),(93900,72844,0,1),(93900,72845,0,1),(93900,72846,0,1),
(93900,72847,0,1),(93900,72848,0,1),(93900,72898,0,1),(93900,72899,0,1);
DELETE FROM gameobject_loot_template WHERE Entry=40354 AND (Item BETWEEN 72839 AND 72848 OR Item IN (72898,72899,93900));
INSERT INTO gameobject_loot_template (Entry,Item,Reference,Chance,MaxCount,Comment)
VALUES (40354,93900,93900,100,2,'Minor Cache of the Aspects - two pieces of equipment');

INSERT INTO creature_onkill_reward (creature_id,RewOnKillRepFaction1,MaxStanding1,RewOnKillRepValue1,CurrencyId1,CurrencyCount1) VALUES
(55085,1162,7,250,395,7000),(54853,1162,7,250,395,7000),(54969,1162,7,250,395,7000)
ON DUPLICATE KEY UPDATE RewOnKillRepFaction1=1162, MaxStanding1=7, RewOnKillRepValue1=250, CurrencyId1=395, CurrencyCount1=7000;
-- Areas with entry-based target selection have no implicit player filter.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN (105543,105635,105491);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(13,3,105543,31,3,55085,'Absorb Fel Energy - Peroth''arn'),
(13,1,105635,31,4,0,'Return to the Shadows - players'),
(13,1,105491,31,4,0,'Fel Fireball Aggro - players');
