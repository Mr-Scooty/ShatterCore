-- Hour of Twilight entrance and exit portals. Cast 108925 as the player
-- using the portal so it can initiate a cross-map transfer at Wyrmrest.
UPDATE `gameobject_template` SET `Data23`=1 WHERE `entry`=210026 AND `type`=10 AND `Data10`=108925;
