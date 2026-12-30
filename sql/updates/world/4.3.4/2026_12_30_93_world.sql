-- Caregiver Chellan's first option is wired to Hallow's End. Keep her
-- existing bind and vendor options and put the inn explanation on slot 2.
UPDATE gossip_menu_option SET OptionText='Trick or Treat!',OptionBroadcastTextID=10693,ActionMenuID=0 WHERE MenuID=7468 AND OptionID=0;
UPDATE gossip_menu_option SET OptionIcon=0,OptionText='What can I do at an inn?',OptionBroadcastTextID=4308,ActionMenuID=1221 WHERE MenuID=7468 AND OptionID=2;

-- In 4.3.4 the four flight lessons start in Azure Watch. Remove the
-- leftover Blood Watch handoffs and keep Laando's regular flight map.
DELETE FROM creature_queststarter WHERE (id=17553 AND quest=9603) OR (id=17554 AND quest=9604);
DELETE FROM creature_questender WHERE id=17554 AND quest=9603;
UPDATE gossip_menu_option SET OptionType=4,OptionNpcFlag=8192 WHERE MenuID=7470 AND OptionID=0;

-- Tree's Company - replace a lost kit only while the player still needs it.
UPDATE gossip_menu_option SET OptionType=1,OptionNpcFlag=1 WHERE MenuID=7399 AND OptionID=0;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=7399 AND SourceEntry=0;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,Comment) VALUES
(15,7399,0,9,9531,0,0,0,'Admiral Odesyus - Tree''s Company in progress'),
(15,7399,0,2,23792,1,1,1,'Admiral Odesyus - Player has no tree disguise kit');

DELETE FROM smart_scripts WHERE entryorguid=17240 AND source_type=0 AND id IN (5,6);
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_param1,event_param2,action_type,action_param1,action_param2,target_type,comment) VALUES
(17240,0,5,6,62,100,7399,0,56,23792,1,7,'Admiral Odesyus - On gossip select - Replace lost Tree Disguise Kit'),
(17240,0,6,0,61,100,0,0,72,0,0,7,'Admiral Odesyus - Linked - Close gossip');
