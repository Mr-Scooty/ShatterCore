-- A Long Way from Home. Like its Heroic counterpart, the normal
-- encounter should only drop the heart for players who still need it.
UPDATE `creature_loot_template` SET `QuestRequired`=1 WHERE `Entry`=43878 AND `Item`=65660 AND `Reference`=0;
