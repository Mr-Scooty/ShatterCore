-- Retain individual Dungeon Finder choices and premades across restarts.
SET @sql := IF(EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'group_member' AND COLUMN_NAME = 'lfgQueueOrigin'), 'DO 0',
  'ALTER TABLE `group_member` ADD COLUMN `lfgQueueOrigin` BIGINT UNSIGNED NOT NULL DEFAULT 0');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SET @sql := IF(EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'group_member' AND COLUMN_NAME = 'lfgRandomDungeon'), 'DO 0',
  'ALTER TABLE `group_member` ADD COLUMN `lfgRandomDungeon` SMALLINT UNSIGNED NOT NULL DEFAULT 0');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
