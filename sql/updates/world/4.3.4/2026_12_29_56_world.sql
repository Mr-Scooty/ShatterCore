-- These one-off quest drops are shared by eligible party members.
-- The key and the two stones already require an active objective.
UPDATE `creature_loot_template` SET `Chance`=100 WHERE `QuestRequired`=1 AND
    ((`Entry`=47567 AND `Item`=62817) OR -- Kavem the Callous
     (`Entry`=46041 AND `Item`=61971) OR -- Colossus of the Sun
     (`Entry`=46042 AND `Item`=61970));  -- Colossus of the Moon

-- Kavem can reappear while the next group is collecting armor for Budd.
UPDATE `creature` SET `spawntimesecs`=20 WHERE `id`=47567 AND `map`=1;
