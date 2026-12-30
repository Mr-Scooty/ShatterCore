-- Beer Basted Boar Ribs is available from level 5. Cooking is only needed to learn the reward recipe.
UPDATE `quest_template_addon` SET `RequiredSkillID` = 0, `RequiredSkillPoints` = 0 WHERE `ID` = 384 AND `RequiredSkillID` = 185;
