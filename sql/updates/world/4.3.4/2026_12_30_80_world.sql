-- Last Rites, First Rites. The pitcher requires spell focus 1647. The
-- offering effect creates its own visual at the stand when the player casts.
DELETE FROM gameobject WHERE guid=9106000 AND id=202139;
INSERT INTO gameobject (guid,id,map,zoneId,areaId,PhaseId,position_x,position_y,position_z,orientation,rotation2,rotation3,spawntimesecs,animprogress,state) VALUES
(9106000,202139,1,215,221,169,-2904.75,-254.352,59.8172,0,0,1,300,255,1);
UPDATE smart_scripts SET action_param1=id+1,comment=CONCAT('Chief Hawkwind - Funeral - Talk ',id+1)
WHERE source_type=9 AND entryorguid=298100 AND id BETWEEN 0 AND 3 AND action_type=1;

-- Wildmane Cleansing requires spell focus 8 at the third pump.
DELETE FROM gameobject WHERE (guid=9106001 AND id=2909) OR (guid=9106002 AND id=2904);
INSERT INTO gameobject (guid,id,map,zoneId,areaId,PhaseId,position_x,position_y,position_z,orientation,rotation2,rotation3,spawntimesecs,animprogress,state) VALUES
(9106001,2909,1,215,398,169,-753.649,-149.057,-29.6249,3.14159,1,0,300,255,1),
(9106002,2904,1,215,398,169,-753.256,-149.158,-29.0568,3.08918,0.999657,0.0262016,300,255,1);
