-- Tirisfal shops and inns. Keep the existing menu slots for the client.
UPDATE gossip_menu_option SET OptionType=3,OptionNpcFlag=128
WHERE (MenuID IN (11143,11159,4283) AND OptionID=0) OR (MenuID=12101 AND OptionID=3);
UPDATE gossip_menu_option SET OptionType=8,OptionNpcFlag=65536 WHERE MenuID=12101 AND OptionID=2;
UPDATE gossip_menu_option SET OptionType=16,OptionNpcFlag=16 WHERE MenuID=11154 AND OptionID=1;
UPDATE gossip_menu_option SET OptionText='Trick or Treat!',OptionBroadcastTextID=10693,ActionMenuID=0
WHERE MenuID=1296 AND OptionID=0;
UPDATE creature_template SET npcflag=npcflag | 4096 WHERE entry=10666;

-- Provisioner Elda at the Bulwark sells drinks, bread and mushrooms.
DELETE FROM npc_vendor WHERE entry=46271 AND item IN
(159,1179,1205,1708,1645,8766,4540,4541,4542,4544,4601,8950,4604,4605,4606,4607,4608,8948);
INSERT INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type) VALUES
(46271,0,159,0,0,0,1),
(46271,1,1179,0,0,0,1),
(46271,2,1205,0,0,0,1),
(46271,3,1708,0,0,0,1),
(46271,4,1645,0,0,0,1),
(46271,5,8766,0,0,0,1),
(46271,6,4540,0,0,0,1),
(46271,7,4541,0,0,0,1),
(46271,8,4542,0,0,0,1),
(46271,9,4544,0,0,0,1),
(46271,10,4601,0,0,0,1),
(46271,11,8950,0,0,0,1),
(46271,12,4604,0,0,0,1),
(46271,13,4605,0,0,0,1),
(46271,14,4606,0,0,0,1),
(46271,15,4607,0,0,0,1),
(46271,16,4608,0,0,0,1),
(46271,17,8948,0,0,0,1);
