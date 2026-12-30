-- Dolanaar and the Oracle Glade. The old Shadowglen finale (928) is disabled.
UPDATE quest_template_addon SET PrevQuestID=28731 WHERE ID=929;
UPDATE quest_template_addon SET PrevQuestID=929 WHERE ID=7383;
UPDATE quest_template_addon SET PrevQuestID=476 WHERE ID=13945;
UPDATE quest_template_addon SET PrevQuestID=489 WHERE ID=13946;
UPDATE quest_template_addon SET PrevQuestID=923 WHERE ID=2499;
UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=937 AND NextQuestID=940;
UPDATE quest_template_addon SET SpecialFlags=SpecialFlags & ~1 WHERE ID=2438;

-- The shade summons use private summon properties. Let each visitor own their
-- scene, including the Dolanaar scene on handing the water to Corithras.
UPDATE smart_scripts SET action_type=85, action_param1=65676, action_param2=2,
 target_type=7, target_param1=0, target_param2=0,
 comment='Corithras Moonrage - On Passing Awareness rewarded - Summon the personal shade'
WHERE source_type=0 AND entryorguid=3515 AND id=0;
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=-312720 AND id=1 AND event_type=38;
UPDATE smart_scripts SET action_type=85, action_param2=2, target_type=7,
 action_param1=CASE entryorguid WHEN 34575 THEN 65656 WHEN -312853 THEN 65668
    WHEN -311234 THEN 65672 WHEN -311413 THEN 65674 END,
 event_param3=0, event_param4=0, event_param5=1,
 comment='Moonwell - On player approach - Summon the personal shade'
WHERE source_type=0 AND entryorguid IN (34575,-312853,-311234,-311413) AND id=1 AND event_type=10;
-- The Crystal Phial belongs to Crown of Azeroth, before Precious Waters.
UPDATE conditions SET ConditionValue1=28729, Comment='Shadowglen moonwell - Crown of Azeroth in progress'
WHERE SourceTypeOrReferenceId=22 AND SourceEntry=34575 AND SourceGroup=2 AND ConditionTypeOrReference=9;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceGroup=2 AND SourceId=0
 AND SourceEntry IN (34575,-312853,-311234,-311413) AND ConditionTypeOrReference IN (29,31);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,Comment) VALUES
(22,2,34575,31,1,3,34575,313036,0,'Shadowglen - Use only the moonwell trigger'),
(22,2,34575,29,0,34574,50,0,1,'Shadowglen - Do not interrupt a shade scene'),
(22,2,-312853,29,0,34583,50,0,1,'Starbreeze - Do not interrupt a shade scene'),
(22,2,-311234,29,0,34584,50,0,1,'Oracle Glade - Do not interrupt a shade scene'),
(22,2,-311413,29,0,34585,50,0,1,'Pools of Arlithrien - Do not interrupt a shade scene');

-- Only the lake spawn can walk to the planter. The northern copy is at
-- Wellspring Hovel, beside the three sprouted fronds.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=2080 AND SourceId=0
 AND SourceGroup IN (1,2,3) AND ConditionTypeOrReference=31 AND ConditionValue3=312477;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,Comment) VALUES
(22,1,2080,0,31,1,3,2080,312477,'Denalan - Only walk to the planter at Lake Al\'Ameth'),
(22,2,2080,0,31,1,3,2080,312477,'Denalan - Only walk to the planter at Lake Al\'Ameth'),
(22,3,2080,0,31,1,3,2080,312477,'Denalan - Only walk to the planter at Lake Al\'Ameth');
-- The fronds spawn normally at the hovel. These old spawn IDs no longer exist.
DELETE FROM smart_scripts WHERE source_type=9 AND entryorguid=208001 AND id BETWEEN 8 AND 10 AND action_type=70 AND target_param2=7510;

-- Innkeeper Keldamyr uses slot 0 for Hallow's End. Keep help available year-round.
DELETE FROM gossip_menu_option WHERE MenuID=1293 AND OptionID=3;
INSERT INTO gossip_menu_option (MenuID,OptionID,OptionIcon,OptionText,OptionBroadcastTextID,OptionType,OptionNpcFlag,ActionMenuID)
VALUES (1293,3,0,'What can I do at an inn?',4308,1,1,1221);
UPDATE gossip_menu_option SET OptionText='Trick or Treat!', OptionBroadcastTextID=10693, OptionType=1, OptionNpcFlag=1, ActionMenuID=0
WHERE MenuID=1293 AND OptionID=0;
UPDATE gossip_menu_option SET OptionType=8, OptionNpcFlag=65536 WHERE MenuID=1293 AND OptionID=1;
-- Keldamyr, Dellylah and Nyoma already have their vendor inventories.
UPDATE gossip_menu_option SET OptionType=3, OptionNpcFlag=128
WHERE (MenuID=1293 AND OptionID=2) OR (MenuID IN (10526,11778) AND OptionID=0);
