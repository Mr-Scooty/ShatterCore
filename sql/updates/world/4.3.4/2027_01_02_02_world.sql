-- On normal difficulty Terrastra's AI grants interrupt immunity between
-- Harden Skin casts. A permanent template immunity blocks the cast window.
UPDATE `creature_template` SET `mechanic_immune_mask` = `mechanic_immune_mask` & ~0x02000000
WHERE `entry` IN (43689, 49609);
