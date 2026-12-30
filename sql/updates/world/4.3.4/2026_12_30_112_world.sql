-- Ghostlands. Kaendris can direct players to Vynna, or they can reach her
-- directly. Once The Traitor's Shadow is underway, retire the introduction.
UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=9161 AND PrevQuestID=9282;
UPDATE quest_template_addon SET BreadcrumbForQuestId=9161 WHERE ID=9282;

-- Do not give out the restorative or a second copy of Dar'Khan's head early.
UPDATE quest_template_addon SET PrevQuestID=9220 WHERE ID=9877;
UPDATE quest_template_addon SET PrevQuestID=9167 WHERE ID IN (9328,9811);

-- The Plagued Coast is a Horde quest. Keep goblins on the non-blood elf
-- route from Friend of the Sin'dorei all the way to Garrosh.
UPDATE quest_template_addon SET AllowableRaces=946 WHERE ID=9149;
UPDATE quest_template_addon SET AllowableRaces=434 WHERE ID IN (9812,9813);

-- Vandril offers one of two versions of The Forsaken. The command board
-- should stop directing players to him once either version has been taken.
-- These checks must both hold, even though a player can only do one version.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceGroup=0 AND SourceEntry=28560
 AND ConditionTypeOrReference IN (8,47) AND ConditionValue1 IN (9327,9329);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(19,0,28560,0,47,9327,1,'Warchief''s Command - The Forsaken (blood elf) has not started'),
(19,0,28560,0,47,9329,1,'Warchief''s Command - The Forsaken (other Horde) has not started');
