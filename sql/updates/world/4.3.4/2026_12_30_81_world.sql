-- The Restless Earth. Preserve the combat behaviour of spirits which resist.
UPDATE creature_template SET ScriptName='npc_mulgore_agitated_earth_spirit' WHERE entry=36845;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=69453 AND ConditionTypeOrReference=31;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceEntry,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,Comment) VALUES
(17,69453,31,1,3,36845,'Drum of the Soothed Earth - Target an Agitated Earth Spirit');
