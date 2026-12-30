-- Kill the Courier. Every party member on the quest needs a Missive to Cho'gall.
DELETE FROM creature_loot_template WHERE Entry=48784 AND Item=66927;
INSERT INTO creature_loot_template (Entry,Item,Chance,QuestRequired,Comment) VALUES
(48784,66927,100,1,'Drahga Shadowburner (Heroic) - Missive to Cho''gall');

-- The spirit ignores taunts, but the party can stun it during the chase.
UPDATE creature_template SET mechanic_immune_mask=mechanic_immune_mask & ~2048 WHERE entry IN (40357,48785);

DELETE FROM spell_script_names WHERE spell_id IN (75245,90915,90945) AND ScriptName='spell_drahga_select_player';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(75245,'spell_drahga_select_player'),
(90915,'spell_drahga_select_player'),
(90945,'spell_drahga_select_player');
