-- The Masters' Gate, on the optional Deepholm route to Uldum
UPDATE `creature_template` SET `ScriptName`='npc_deepholm_masters_gate' WHERE `entry`=44839;
UPDATE `creature_template` SET `ScriptName`='npc_deepholm_bound_elemental' WHERE `entry` IN (44885,44886,44887);
UPDATE `creature_template` SET `ScriptName`='npc_deepholm_haethen_kaul' WHERE `entry`=44835;

-- Multiple captures placed three to five copies of each elemental at the same
-- anchor. Keep one living elemental per beam, without the captured death aura.
DELETE c, a FROM `creature` c LEFT JOIN `creature_addon` a ON a.`guid`=c.`guid`
WHERE c.`map`=646 AND ((c.`id`=44885 AND c.`guid` IN (350236,351610))
    OR (c.`id`=44886 AND c.`guid` IN (350199,350232,350239,351671))
    OR (c.`id`=44887 AND c.`guid` IN (350250,350341)));
UPDATE `creature_template_addon` SET `auras`=TRIM(REPLACE(`auras`,'29266','')) WHERE `entry` IN (44885,44886);
UPDATE `creature_addon` SET `auras`='83004' WHERE `guid`=351987;
UPDATE `creature` SET `spawntimesecs`=60 WHERE `map`=646 AND `id` IN (44885,44886,44887);

-- Wards are earned individually. Only remove them on abandon, turn-in or leaving Deepholm.
DELETE FROM `spell_area` WHERE `spell` IN (83744,83745,83746) AND `area`=5042 AND `quest_start` IN (27042,27043);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES
(83744,5042,27042,10,2),
(83745,5042,27042,10,2),
(83746,5042,27042,10,2),
(83744,5042,27043,10,2),
(83745,5042,27043,10,2),
(83746,5042,27043,10,2);
