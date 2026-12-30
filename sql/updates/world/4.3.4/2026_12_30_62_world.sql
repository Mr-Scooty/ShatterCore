-- Shadowglen. Both grell errands open after The Balance of Nature.
-- The reminder from Ilthalaine is optional if the player has already met Melithar.
UPDATE quest_template_addon SET PrevQuestID=28713 WHERE ID=28715;
UPDATE quest_template_addon SET BreadcrumbForQuestId=28715 WHERE ID=28734;

-- Either instructor can give the sigil when both errands are finished.
UPDATE quest_template_addon SET PrevQuestID=28714, NextQuestID=0 WHERE ID IN (3116,3117,3118,3119,3120,26841);
DELETE FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN (3116,3117,3118,3119,3120,26841)
 AND ConditionTypeOrReference=8 AND ConditionValue1=28715;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceEntry,ConditionTypeOrReference,ConditionValue1,Comment)
SELECT 19,ID,8,28715,'Shadowglen - Finish Demonic Thieves before receiving a class sigil'
FROM quest_template WHERE ID IN (3116,3117,3118,3119,3120,26841);

-- Each trainer follows their own sigil with a practical lesson. All six lessons
-- already lead to Priestess of the Moon via NextQuestID.
UPDATE quest_template_addon SET PrevQuestID=CASE ID
    WHEN 26940 THEN 26841 WHEN 26945 THEN 3116 WHEN 26946 THEN 3118
    WHEN 26947 THEN 3117 WHEN 26948 THEN 3120 WHEN 26949 THEN 3119 END
WHERE ID IN (26940,26945,26946,26947,26948,26949);
DELETE FROM creature_queststarter WHERE quest=26940 AND id IN (45006,43006);
INSERT INTO creature_queststarter (id,quest) VALUES (43006,26940);
