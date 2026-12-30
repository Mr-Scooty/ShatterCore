-- Scarlet Enclave. Converging quest lines must all be rewarded before the next assignment.
UPDATE quest_template_addon SET NextQuestID=12697, ExclusiveGroup=-12733 WHERE ID IN (12678,12679,12687,12733);
UPDATE quest_template_addon SET PrevQuestID=12706 WHERE ID=12716;
UPDATE quest_template_addon SET NextQuestID=12723, ExclusiveGroup=-12723 WHERE ID IN (12716,12720,12722);
UPDATE quest_template_addon SET PrevQuestID=12723 WHERE ID=12725;
UPDATE quest_template_addon SET PrevQuestID=12738 WHERE ID IN (12739,12742,12743,12744,12745,12746,12747,12748,12749,12750,28649,28650);
UPDATE quest_template_addon SET NextQuestID=12754, ExclusiveGroup=-12754 WHERE ID IN (12724,12751);
UPDATE quest_template_addon SET PrevQuestID=12800 WHERE ID=12801;

-- The Lich King at Death's Breach takes over from his counterpart in Acherus.
DELETE FROM creature_queststarter WHERE quest=12779 AND id IN (25462,29110);
INSERT INTO creature_queststarter (id,quest) VALUES (29110,12779);
DELETE FROM creature_questender WHERE quest=12779 AND id IN (25462,29110);
INSERT INTO creature_questender (id,quest) VALUES (29110,12779);

-- Include worgen and goblin death knights in the battle for Acherus and the return to their capitals.
UPDATE spell_area SET racemask=2098253 WHERE spell IN (58354,58530) AND quest_start=13165 AND quest_end=13188;
UPDATE spell_area SET racemask=946 WHERE spell IN (58354,58551) AND quest_start=13165 AND quest_end=13189;
