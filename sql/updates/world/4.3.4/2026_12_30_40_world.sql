-- Sen'jin Village. The three local chains converge before Gadrin
-- sends the player to Razor Hill. Leave the racial breadcrumbs optional.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=25171 AND ConditionTypeOrReference=8 AND ConditionValue1 IN (25165,25169);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceEntry,ConditionTypeOrReference,ConditionValue1) VALUES (19,25171,8,25165),(19,25171,8,25169);
UPDATE creature_template SET AIName='NullCreatureAI' WHERE entry=39251;
UPDATE gameobject_template SET Data1=25169 WHERE entry IN (3189,3190,3192);

-- Warn when the cast begins. Award the sample on hit if the player
-- has effect 1 of Poison Extraction Totem at that point.
UPDATE smart_scripts SET link=3 WHERE entryorguid=3125 AND source_type=0 AND id=1;
DELETE FROM smart_scripts WHERE entryorguid=3125 AND source_type=0 AND id=3;
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,action_type,action_param1,target_type,comment)
VALUES (3125,0,3,61,1,0,2,'Clattering Scorpid - Envenom - Warn victim to place the totem');

-- Loss Reduction starts with an injured grunt on the beach.
DELETE FROM creature_queststarter WHERE id=39270 AND quest=25179;
INSERT INTO creature_queststarter (id,quest) VALUES (39270,25179);
UPDATE creature_template SET npcflag=npcflag | 3, AIName='', ScriptName='npc_injured_razor_hill_grunt' WHERE entry=39270;
DELETE FROM smart_scripts WHERE entryorguid=39270 AND source_type=0;

-- The old Barrens version used Zargh and Devrak. This version runs
-- between Grimtak, Burok, Gryshka and Doras.
DELETE FROM creature_queststarter WHERE (id=3489 AND quest=6365) OR (id=3615 AND quest=6384);
DELETE FROM creature_questender WHERE (id=3615 AND quest=6365) OR (id=3489 AND quest=6386);
