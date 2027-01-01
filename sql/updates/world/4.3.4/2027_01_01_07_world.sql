-- Twilight Realm. Complete the 25-player fiend template while preserving its health modifier.
UPDATE `creature_template` SET `difficulty_entry_1`=51133,`ScriptName`='npc_theralion_and_valiona_twilight_fiend' WHERE `entry`=49864;
UPDATE `creature_template` d JOIN `creature_template` n ON n.`entry`=49864
SET d.`minlevel`=n.`minlevel`,d.`maxlevel`=n.`maxlevel`,d.`exp`=n.`exp`,d.`faction`=n.`faction`,
    d.`StaticFlags`=n.`StaticFlags`,d.`StaticFlags2`=n.`StaticFlags2`,d.`unit_flags`=n.`unit_flags`
WHERE d.`entry`=51133;
