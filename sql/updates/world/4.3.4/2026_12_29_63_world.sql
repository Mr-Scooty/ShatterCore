-- 2011 Stolen Present. Counts for currencies in item containers are whole points.
-- One toy and a possible bonus drop. The original rare drop weights are approximate.
DELETE FROM item_loot_template WHERE Entry=73792;
INSERT INTO item_loot_template (Entry,Item,Chance,IsCurrency,GroupId,MinCount,MaxCount,Comment) VALUES
(73792,395,100,1,0,24,24,'Stolen Present - Justice Points'),
(73792,34425,0,0,1,1,1,'Stolen Present - Clockwork Rocket Bot'),
(73792,34498,0,0,1,5,5,'Stolen Present - Paper Zeppelin Kit'),
(73792,37710,0,0,1,1,1,'Stolen Present - Crashin'' Thrashin'' Racer Controller'),
(73792,44481,0,0,1,5,5,'Stolen Present - Grindgear Toy Gorilla'),
(73792,44482,0,0,1,5,5,'Stolen Present - Trusty Copper Racer'),
(73792,44599,0,0,1,5,5,'Stolen Present - Zippy Copper Racer'),
(73792,44601,0,0,1,5,5,'Stolen Present - Heavy Copper Racer'),
(73792,44606,0,0,1,1,1,'Stolen Present - Toy Train Set'),
(73792,46709,0,0,1,1,1,'Stolen Present - MiniZep Controller'),
(73792,46725,0,0,1,1,1,'Stolen Present - Red Rider Air Rifle'),
(73792,54436,0,0,1,1,1,'Stolen Present - Blue Clockwork Rocket Bot'),
(73792,54437,0,0,1,1,1,'Stolen Present - Tiny Green Ragdoll'),
(73792,54438,0,0,1,1,1,'Stolen Present - Tiny Blue Ragdoll'),
(73792,66540,1,0,2,1,1,'Stolen Present - Miniature Winter Veil Tree'),
(73792,73797,3,0,2,1,1,'Stolen Present - Lump of Coal');
