-- Signal Flare summons the tracker next to Matis. The tracker previously
-- notified itself, so Matis ignored it until attacked by the player.
UPDATE smart_scripts SET target_type=19,target_param1=17664,target_param2=30 WHERE source_type=0 AND entryorguid=17853 AND id=4;
UPDATE smart_scripts SET target_param2=30 WHERE source_type=0 AND ((entryorguid=17853 AND target_type=19 AND target_param1=17664)
 OR (entryorguid=17664 AND target_type=19 AND target_param1=17853));
UPDATE smart_scripts SET action_param2=2, comment='Matis the Cruel - On surrender - Cast Matis Captured' WHERE source_type=0 AND entryorguid=17664 AND id=3;

-- A blow that crosses the surrender threshold must still allow the tracker
-- to take him alive. SmartAI checks the health floor just after event 32.
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=17664 AND id IN (12,13);
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_param1,event_param2,action_type,action_param1,target_type,comment) VALUES
(17664,0,12,32,100,0,4294967295,42,0,1,'Matis the Cruel - On damage without a tracker - Clear health floor'),
(17664,0,13,32,100,0,4294967295,42,1,1,'Matis the Cruel - On damage near a tracker - Allow capture');
DELETE FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=17664 AND SourceGroup IN (13,14);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,NegativeCondition,Comment) VALUES
(22,13,17664,29,1,17853,15,1,'Matis - No tracker within capture range'),
(22,14,17664,29,1,17853,15,0,'Matis - Tracker within capture range');
