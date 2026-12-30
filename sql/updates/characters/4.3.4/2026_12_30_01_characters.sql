-- Preserve a solo Dungeon Finder player's accepted Call to Arms role on restart.
SET @sql := IF(EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'group_member' AND COLUMN_NAME = 'lfgShortageRoles'), 'DO 0',
  'ALTER TABLE `group_member` ADD COLUMN `lfgShortageRoles` TINYINT UNSIGNED NOT NULL DEFAULT 0');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
