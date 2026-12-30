-- Bloodhoof Village directions, services and the shared seer trainer menu.
UPDATE gossip_menu_option SET OptionType=1, OptionNpcFlag=1 WHERE (MenuID=3331 AND OptionID BETWEEN 0 AND 5) OR (MenuID=3329 AND OptionID IN (4,5));
UPDATE gossip_menu_option SET OptionType=3, OptionNpcFlag=128 WHERE MenuID=4325 AND OptionID=0;
UPDATE gossip_menu_option SET OptionType=16, OptionNpcFlag=16 WHERE MenuID=11766 AND OptionID=1;
-- Keep the event condition on Kauth's first option and the inn explanation on the third.
UPDATE gossip_menu_option SET OptionText='Trick or Treat!', OptionBroadcastTextID=10693, ActionMenuID=0 WHERE MenuID=1294 AND OptionID=0;
UPDATE gossip_menu_option SET OptionText='What can I do at an inn?', OptionBroadcastTextID=4308, ActionMenuID=1221 WHERE MenuID=1294 AND OptionID=2;

-- Tal retains the normal wind rider map. His second option is a quest taxi.
UPDATE gossip_menu_option SET OptionType=1, OptionNpcFlag=1 WHERE MenuID=4326 AND OptionID=1;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=4326 AND SourceEntry=1;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(15,4326,1,47,26397,10,'Tal - Offer transport while Walk With The Earth Mother is in the quest log');

DELETE FROM smart_scripts WHERE entryorguid=2995 AND source_type=0 AND id IN (3,4);
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_param1,event_param2,action_type,action_param1,action_param2,target_type,comment) VALUES
(2995,0,3,4,62,100,4326,1,11,80231,2,7,'Tal - On gossip select - Send player to Orgrimmar'),
(2995,0,4,0,61,100,0,0,72,0,0,7,'Tal - Linked - Close gossip');
