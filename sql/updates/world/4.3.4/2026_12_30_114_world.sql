-- Tranquillien. Menu 7288 is shared with the other blood elf inns.
-- Only option 0 triggers the holiday script. Binding and trade use 2 and 3.
UPDATE gossip_menu_option SET OptionIcon=0, OptionText='Trick or Treat!', OptionBroadcastTextID=10693, VerifiedBuild=0
 WHERE MenuID=7288 AND OptionID=0 AND OptionType=1;
DELETE FROM gossip_menu_option WHERE MenuID=7288 AND OptionID=1 AND OptionType=0 AND OptionNpcFlag=0;
