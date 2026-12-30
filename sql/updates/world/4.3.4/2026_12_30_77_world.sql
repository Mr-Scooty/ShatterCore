-- Warchief's Command: Silverpine Forest! Zygand and the Undercity board
-- are alternative level 9 leads. The return flight still points to Zygand.
UPDATE quest_template_addon SET PrevQuestID=0
WHERE ID IN (26964,28568) AND PrevQuestID=25012;
