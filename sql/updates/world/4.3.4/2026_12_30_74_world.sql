-- Trigger the ambush on a wounded darkhound, with the player or pet owner as summoner.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceGroup=3 AND SourceEntry IN (1547,1548);
DELETE FROM smart_scripts WHERE (source_type=0 AND entryorguid IN (1547,1548) AND id=2)
 OR (source_type=9 AND entryorguid IN (154700,154800));
UPDATE creature_template SET ScriptName='npc_tirisfal_darkhound' WHERE entry IN (1547,1548);

-- If all hounds died outright, Ratslin offers the other report to Zygand.
-- Either report opens Annihilate the Worgen. Only one can be rewarded.
UPDATE quest_template_addon SET PrevQuestID=24990 WHERE ID=25039;
UPDATE quest_template_addon SET ExclusiveGroup=24992,NextQuestID=24993 WHERE ID IN (24992,25039);
UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=24993;
UPDATE quest_template SET RewardNextQuest=24993 WHERE ID=25039;
