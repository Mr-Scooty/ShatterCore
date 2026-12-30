-- These spawns overlap on the same map and in the same phase. Keep Rygna
-- 256209, Cornell 256544 and the patrolling Lord Walden on path 2564160.
DELETE a, c FROM creature c LEFT JOIN creature_addon a ON a.guid=c.guid
WHERE c.map=654 AND c.PhaseId=186 AND (c.guid,c.id) IN ((256318,37045),(256610,37686),(256386,37733));

-- Leave a single copy at each supply, page, chain, memento and moonleaf
-- location. The surviving banner in Koroth's Den is the corrected spawn 9000500.
DELETE FROM gameobject WHERE map=654 AND (
    (id=195306 AND guid IN (235554,235555,235556)) OR
    (id=196808 AND guid=236489) OR (id=196809 AND guid=236490) OR (id=196810 AND guid=236491) OR
    (id=201594 AND guid IN (236530,236533)) OR
    (id=201607 AND guid IN (236560,236561,236562,236563,236564,236570)) OR
    (id=201775 AND guid IN (236676,236677,236678,236679,236683)) OR
    (id=201871 AND guid IN (236704,236705,236706,236707,236708)) OR
    (id=201914 AND guid IN (236638,236639)));

-- Shared quest resources used the two-hour import default. Preserve any
-- existing shorter timers and limit the changes to the starting map.
UPDATE gameobject SET spawntimesecs=60 WHERE map=654 AND spawntimesecs=7200 AND
    id IN (196472,196473,196808,196809,196810,201607,201775,201871,201914,201939);
UPDATE creature SET spawntimesecs=60 WHERE map=654 AND spawntimesecs=7200 AND id IN (36283,36440,36540);
UPDATE creature SET spawntimesecs=120 WHERE map=654 AND spawntimesecs=7200 AND id IN (
    36236,36293,36312,36396,36397,36399,36488,36810,36813,37045,37685,37686,37692,37733,37735,37757,37786,37802,
    37916,37921,37938,37939,38022,38287,38363,38364,43651,43703);
