-- Eversong Woods. Require the preceding turn-in before the next assignment.
UPDATE quest_template_addon SET PrevQuestID=8487 WHERE ID=8488; -- Unexpected Results
UPDATE quest_template_addon SET PrevQuestID=9252 WHERE ID=9253; -- Runewarden Deryan
UPDATE quest_template_addon SET PrevQuestID=8483 WHERE ID=9256; -- Fairbreeze Village
UPDATE quest_template_addon SET PrevQuestID=8892 WHERE ID=9359; -- Farstrider Retreat

-- Fetch! already leads to The Purest Water via RewardNextQuest and PrevQuestID.
-- Remove its second link to the retired Undercity mage quest.
UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=9402 AND NextQuestID=1882;
