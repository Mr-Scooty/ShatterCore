-- These twelve items are quest-bound objectives, not quest starters.
-- Do not change the starter drops (the communicator, the manual or
-- Myzerian's head), which must be lootable before accepting a quest.
UPDATE `creature_loot_template` SET `QuestRequired`=1 WHERE `Reference`=0 AND (
    (`Item`=60745 AND `Entry` IN (44847,44849,44855)) OR -- The Twilight Plot, both factions
    (`Item`=60860 AND `Entry`=45190) OR -- Field Work
    (`Item`=61970 AND `Entry`=46042) OR -- Colossal Guardians
    (`Item`=61971 AND `Entry`=46041) OR
    (`Item`=62280 AND `Entry`=46340) OR -- Tanotep's Son
    (`Item`=62399 AND `Entry`=46587) OR -- Core Access Codes
    (`Item`=62705 AND `Entry`=47032) OR -- Ignition
    (`Item`=62817 AND `Entry`=47567) OR -- Kavem the Callous
    (`Item`=62821 AND `Entry` IN (47306,48267)) OR -- Budd's Plan
    (`Item`=63256 AND `Entry` IN (45321,46317,51675)) OR -- The Element of Supplies
    (`Item`=64352 AND `Entry` IN (47722,47727,47729,47738,47741,47760,47762,48625,48626)) OR -- Bleeding the Enemy
    (`Item`=64649 AND `Entry`=49214)); -- The Cypher of Keset
