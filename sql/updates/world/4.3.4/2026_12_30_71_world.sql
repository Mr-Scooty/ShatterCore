-- Brill, Garren's Haunt and Agamand Mills. Preserve the parallel errands
-- at the haunt and the mills. The return trips require both tasks.
UPDATE quest_template_addon SET PrevQuestID=24983 WHERE ID=24988;
UPDATE quest_template_addon SET PrevQuestID=24988 WHERE ID=24989;
UPDATE quest_template_addon SET PrevQuestID=24991 WHERE ID IN (24994,24997);
UPDATE quest_template_addon SET PrevQuestID=24994 WHERE ID=24999;
UPDATE quest_template_addon SET PrevQuestID=24995 WHERE ID=25031;
UPDATE quest_template_addon SET PrevQuestID=25003 WHERE ID IN (25004,25029);
UPDATE quest_template_addon SET PrevQuestID=25004 WHERE ID=25005;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=19 AND ConditionTypeOrReference=8
 AND ((SourceEntry=25031 AND ConditionValue1=24999) OR (SourceEntry=25005 AND ConditionValue1=25029));
INSERT INTO conditions (SourceTypeOrReferenceId,SourceEntry,ConditionTypeOrReference,ConditionValue1,Comment) VALUES
(19,25031,8,24999,'Head for the Mills - Finish Planting the Seed of Fear'),
(19,25005,8,25029,'Speak with Sevren - Finish Deaths in the Family');

-- The Truth of the Grave requires the player to show Lilian the mirror.
UPDATE smart_scripts SET target_type=7,target_param1=0,target_param2=0
WHERE source_type=9 AND entryorguid IN (3891000,3891001) AND id=2 AND action_type=33 AND action_param1=38910;
-- Begin the conversation with the rescue offer at the Scarlet Palisade.
UPDATE creature_template SET gossip_menu_id=11135 WHERE entry=38999;
-- Take to the Skies is a delivery. It can already be complete at the Bulwark.
UPDATE conditions SET ConditionTypeOrReference=47,ConditionValue2=10
WHERE SourceTypeOrReferenceId=15 AND SourceGroup=11152 AND SourceEntry=1 AND ConditionValue1=25012;
UPDATE smart_scripts SET event_param2=1 WHERE entryorguid=37915 AND source_type=0 AND event_type=62 AND event_param1=11152 AND id=0;
UPDATE smart_scripts SET action_type=85,action_param2=2 WHERE entryorguid=3791500 AND source_type=9 AND action_param1=73442;
