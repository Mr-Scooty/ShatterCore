-- The non-draenei version cannot require the draenei-only introduction.
-- Either version leads to Urgent Delivery! through NextQuestID.
UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=9369;

-- These introductions can be skipped by meeting the next quest giver directly.
UPDATE quest_template_addon SET BreadcrumbForQuestID=10302 WHERE ID=9371;
UPDATE quest_template_addon SET PrevQuestID=9294,BreadcrumbForQuestID=9303 WHERE ID=10304;
UPDATE quest_template_addon SET PrevQuestID=9303 WHERE ID=9309;
UPDATE quest_template_addon SET PrevQuestID=9473,BreadcrumbForQuestID=9506 WHERE ID=9505;
UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=9506;

-- Beasts of the Apocalypse! already leads to Search Stillpine Hold.
-- Adding a second dependency from 9559 would let players skip the hunt.
UPDATE quest_template_addon SET PrevQuestID=9544 WHERE ID=9559;
UPDATE quest_template_addon SET PrevQuestID=9566 WHERE ID=9570;
