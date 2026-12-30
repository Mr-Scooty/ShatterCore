-- Share the recorded bombing and escape routes on both difficulties.
-- 1782 yd / 89.126 s and 160 yd / 5.328 s respectively.
UPDATE script_spline_chain_meta SET velocity=IF(chainId=1,20,30) WHERE entry=39294 AND chainId IN (1,2);
DELETE FROM script_spline_chain_waypoints WHERE entry=39294 AND chainId IN (3,4);
DELETE FROM script_spline_chain_meta WHERE entry=39294 AND chainId IN (3,4);

-- The rescued drakes ask the group to release the others.
DELETE FROM creature_text WHERE CreatureID=39294 AND GroupID=2;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Probability,BroadcastTextId,comment)
SELECT 39294,2,FIELD(ID,42453,42454,44534,44535,47039,47040)-1,Text,12,100,ID,'Battered Red Drake - Help the others'
FROM broadcast_text WHERE ID IN (42453,42454,44534,44535,47039,47040);
