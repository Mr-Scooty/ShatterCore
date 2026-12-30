-- The six Deathknell scrolls follow Scourge on our Perimeter. Each trainer
-- offers their own exercise before sending the player back to Novice Elreth.
UPDATE quest_template_addon SET PrevQuestID=26801, NextQuestID=0
WHERE ID IN (3095,3096,3097,3098,3099,24962);
UPDATE quest_template_addon SET PrevQuestID=CASE ID
    WHEN 24964 THEN 24962 WHEN 24965 THEN 3098 WHEN 24966 THEN 3097
    WHEN 24967 THEN 3096 WHEN 24968 THEN 3099 WHEN 24969 THEN 3095 END
WHERE ID IN (24964,24965,24966,24967,24968,24969);

-- Players who went straight to Elreth can skip the trainer introduction.
UPDATE quest_template_addon SET NextQuestID=0, BreadcrumbForQuestId=24961 WHERE ID=28651;
UPDATE quest_template_addon SET PrevQuestID=26801 WHERE ID=24961;
DELETE FROM creature_queststarter WHERE id=2119 AND quest=28651;
INSERT INTO creature_queststarter (id,quest) VALUES (2119,28651);
