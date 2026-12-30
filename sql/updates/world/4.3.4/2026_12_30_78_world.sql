-- Kramlod Farsight, Bowyer & Gunsmith at the Bulwark.
DELETE FROM npc_vendor WHERE entry=44040 AND item IN (2504,2505,2506,2507,3026,3027,2509,2511,3023,3024,3025);
INSERT INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type) VALUES
(44040,0,2504,0,0,0,1),
(44040,1,2505,0,0,0,1),
(44040,2,2506,0,0,0,1),
(44040,3,2507,0,0,0,1),
(44040,4,3026,0,0,0,1),
(44040,5,3027,0,0,0,1),
(44040,6,2509,0,0,0,1),
(44040,7,2511,0,0,0,1),
(44040,8,3023,0,0,0,1),
(44040,9,3024,0,0,0,1),
(44040,10,3025,0,0,0,1);
