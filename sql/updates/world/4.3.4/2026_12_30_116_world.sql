-- Hatchet Hills after the 4.1 conversion of Zul'Aman. Budd's expedition
-- left before the Darkspears, Farstriders and Silver Covenant arrived.
-- Only retire the old level 70 quest IDs. The level 85 dungeon is separate.
DELETE FROM creature_queststarter WHERE (id,quest) IN ((23761,11165),(23559,11171));
DELETE FROM creature_questender WHERE (id,quest) IN ((23897,11165),(23559,11171));
DELETE FROM disables WHERE sourceType=1 AND entry IN (11165,11171);
INSERT INTO disables (sourceType,entry,flags,params_0,params_1,comment) VALUES
(1,11165,0,'','','Deprecated quest: A Troll Among Trolls (Zul''Aman raid)'),
(1,11171,0,'','','Deprecated quest: Hex Lord? Hah! (Zul''Aman raid)');

-- Mack and Donna Brascoe have dedicated paths. Their waypoint actions
-- are used by other paths, so leave the shared actions intact.
DELETE FROM waypoint_data WHERE id IN (944840,20700);
DELETE FROM creature_addon WHERE (guid,waypointPathId) IN ((94484,944840),(2070,20700));
DELETE FROM creature WHERE map=530 AND (guid,id) IN
 ((91703,23559),(68945,23560),(94483,23565),(94484,23718),(68944,23724),
  (94480,23748),(68943,23761),(94479,23762),(94481,23764),(2070,23858));

-- Remove the old expedition's campfires, grog case and burning hut.
-- Keep the exterior spell target for any grog still in player bags.
DELETE FROM gameobject_addon WHERE guid IN (21606,99856);
DELETE FROM gameobject WHERE map=530 AND (guid,id) IN
 ((21606,186302),(99856,186323),(17769,186406),(17770,186407));
