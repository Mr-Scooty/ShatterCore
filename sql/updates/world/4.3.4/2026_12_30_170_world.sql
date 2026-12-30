-- Corla opens an interrupt window for Dark Command. A permanent template
-- immunity would take precedence over that temporary change on both modes.
UPDATE `creature_template` SET `mechanic_immune_mask` = `mechanic_immune_mask` & ~0x02000000
WHERE `entry` IN (39679, 39680);
