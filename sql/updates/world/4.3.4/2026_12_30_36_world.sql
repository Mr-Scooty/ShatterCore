-- Gornek sends the player to the class trainer after Sting of the Scorpid.
UPDATE `quest_template_addon` SET `PrevQuestID`=25127 WHERE `ID` IN (2383,3087,3088,3089,3090,25138);
UPDATE `quest_template_addon` SET `PrevQuestID`=25131 WHERE `ID`=25132;
UPDATE `quest_template_addon` SET `PrevQuestID`=25134 WHERE `ID`=25135;
UPDATE `smart_scripts` SET `event_param1`=25129 WHERE `source_type`=0 AND `entryorguid`=3287 AND `event_type`=20 AND `event_param1`=790;
UPDATE `creature_template` SET `ScriptName`='npc_durotar_lazy_peon' WHERE `entry`=10556;
UPDATE `gameobject` SET `spawntimesecs`=15 WHERE `map`=1 AND `zoneId`=14 AND `id` IN (171938,178087) AND `spawntimesecs`=300;
