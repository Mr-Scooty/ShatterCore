-- Mull needs the materials before offering his first cleansing totem.
UPDATE quest_template_addon SET PrevQuestID=20440 WHERE ID=24440;
UPDATE quest_template SET RewardNextQuest=24440 WHERE ID=20440;

-- Morin's introduction is optional. Recover the documents before returning
-- to the mine for the shorter Cataclysm objectives.
UPDATE quest_template_addon SET NextQuestID=0,BreadcrumbForQuestID=749 WHERE ID=24459;
UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=749;
UPDATE quest_template_addon SET PrevQuestID=751 WHERE ID IN (26179,26180);
DELETE FROM creature_queststarter WHERE id=2988 AND quest IN (764,765);

-- Both spawns occupied the same ledge in the Venture Co. Mine.
DELETE FROM creature WHERE guid=293739 AND id=3051 AND map=1 AND zoneId=215;

-- Baine sends the player to Orgrimmar after the confrontation with Orno.
UPDATE quest_template_addon SET PrevQuestID=24540 WHERE ID=26397;
UPDATE quest_template SET RewardNextQuest=26397 WHERE ID=24540;
