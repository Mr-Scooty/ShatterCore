-- Innkeeper Belm in Kharanos. Keep the service options on their original slots.
UPDATE gossip_menu_option SET OptionType=8, OptionNpcFlag=65536 WHERE MenuID=1297 AND OptionID=1;
UPDATE gossip_menu_option SET OptionType=3, OptionNpcFlag=128 WHERE MenuID=1297 AND OptionID=2;

-- Belm's Hallow's End conditions and SmartAI use option 0. Option 3 already opens the inn help menu.
UPDATE gossip_menu_option
SET OptionText='Trick or Treat!', OptionBroadcastTextID=10693, OptionType=1, OptionNpcFlag=1, ActionMenuID=0
WHERE MenuID=1297 AND OptionID=0;
