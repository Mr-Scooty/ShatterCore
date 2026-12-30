# Elwynn Forest testing guide for build 15595

Use a new human with GM mode off. A class sees one row of the Northshire table. There are **104 active quest IDs** across Northshire, Elwynn Forest and the seven human training paths. That count includes six visitor variants and one level 20 return visit. A human can encounter 49 of these IDs in the starting level range. The last section lists additional quests assigned to other categories.

## Northshire

Read each row from left to right. McBride sends the recruit after six worgs and eight spies. Take the letter to the trainer at level 3. After practice, report to Willem. Pick up the assassination and rescue assignments from Willem and Brother Paxton respectively. Return to McBride after clearing the rear.

| Class | Worgs | Spies | Letter | Practice | Join | Assassins | Rescue | Report |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Warrior | 28766 | 28774 | 3100 | 26913 | 28789 | 28797 | 28813 | 28823 |
| Paladin | 28762 | 28770 | 3101 | 26918 | 28785 | 28793 | 28809 | 28819 |
| Hunter | 28767 | 28759 | 26910 | 26917 | 28780 | 28791 | 28806 | 28817 |
| Rogue | 28764 | 28772 | 3102 | 26915 | 28787 | 28795 | 28811 | 28821 |
| Priest | 28763 | 28771 | 3103 | 26919 | 28786 | 28794 | 28810 | 28820 |
| Mage | 28757 | 28769 | 3104 | 26916 | 28784 | 28792 | 28808 | 28818 |
| Warlock | 28765 | 28773 | 3105 | 26914 | 28788 | 28796 | 28812 | 28822 |
| [Alliance visitor](https://www.wowhead.com/cata/quest%3D29078/beating-them-back) | 29078 | 29079 | — | — | 29080 | 29081 | 29082 | 29083 |

- Tag a worg sparring with infantry. It should switch to you and give credit. Check that injured guards can ask Paxton for help.
- Practice Charge once, Steady Shot five times, Eviscerate three times, Arcane Missiles twice or Immolate five times. Priests use Flash Heal five times on wounded trainees in the abbey. Paladins should train Seal of Righteousness and Judgement, use the seal and land a Judgement. The learning counter can update on the first successful practice cast, including when trained before accepting the quest.
- Kill eight assassins and click four different wounded soldiers. Check that the selected soldier gets up, thanks the player and runs back. Try two players clicking one soldier. Willem's report follows the assassins as in the [Cataclysm quest chain](https://cata.cavernoftime.com/quest%3D28821).
- **26389, 26391, 26390, 54, 2158** cover the vineyards, Kurtok and the road to Goldshire. Collect eight weapons and extinguish eight different fires. Return to McBride for Kurtok. Check Falkhaan on the road and both turn-ins in Goldshire. The [Cataclysm guide discussion](https://www.wow-pro.com/kurichs-alliance-cataclysm-guide-elwynn-forest/) describes the removal of the earlier Northshire starters and Voucher of Bravery.

## Goldshire and the farms

| Quest IDs | What to check |
| --- | --- |
| 47, 60, 62, 76 | Pick up dust and candles from kobolds. Walk inside each mine for exploration credit. Fargodeep uses area trigger 88 and Jasperlode uses 87. |
| 85, 86, 84, 87 | Follow the necklace through Billy and Bernice to Goldtooth. [Pie for Billy](https://www.wowhead.com/cata/quest%3D86/pie-for-billy) uses quest meat 60401 from Stonetusk and Rockhide boars. |
| 16, 88 | Try Gerard's repeatable water exchange and bring Ma Stonefield the collar from Princess. |
| 26150, 106, 111, 107, 112, 114 | Start with William after the candles. Visit Maybell, Tommy Joe and Gramma, then collect kelp for the potion. Watch Maybell drink it, disappear and return for the next player. |
| 26393, 26394, 26395, 26396 | At level 5 take Argus' note to Bartlett in Goldshire, fly to Stormwind, deliver the note to Osric and bring the crate back via Dungar. Check both flight paths. |

## Westbrook, the river and Eastvale

| Quest IDs | What to check |
| --- | --- |
| 239, 11, 176 | After Jasperlode, visit Deputy Rainer and hunt gnolls. Accept [Hogger's bounty](https://warcraft.wiki.gg/wiki/WANTED%3A_%22Hogger%22) from a poster. Interrupt Eating after he calls three minions. At 1 HP he surrenders and the original party should receive credit once. Watch the arrest through the teleport and return to Dughan. |
| 40, 35, 37, 45, 71, 59 | Ask Dughan for the optional ride to Guard Thomas. Also try getting off early. Follow the two remains in order, then return to Thomas and deliver the armor request. |
| 52, 46, 83, 5545 | Check wolves and bears, the murloc bounty, linen from bandits and wood bundles around the logging camp. |
| 26152, 123, 147 | Pick up James Clark's bounty. Use his Gold Pickup Schedule (1307) to start The Collector. Deliver the resulting schedule (2223) to McCree and recover Morgan's ring. |
| 14079 | At level 20 use [Randal Hunter's mailed pamphlet](https://www.wowhead.com/cata/quest%3D14079/learn-to-ride-in-elwynn-forest) in your bags and return it to him at Eastvale. |

## Other quest categories and daily events

- **1097, 26378, 184** lead to Elmore in Stormwind or the Jansen Stead in Westfall. For Furlbrow's Deed, use the Westfall Deed (1972) dropped by local bandits.
- **3861** starts from a chicken with repeated `/chicken` emotes. Bring Special Chicken Feed, use `/cheer` and check the egg. Katie Hunter's **7677, 7678** are legacy mount exchanges with item requirements.
- The [Children of Goldshire](https://warcraft.wiki.gg/wiki/Children_of_Goldshire) event starts at 07:00 server time. Follow the six children to Stormwind, Goldshire, the woods and back upstairs. At the cat lady's house, check the cats return after fleeing from Stinker.

## Coverage and limits

The review used the world database and extracted 4.3.4 data. Isolated server tests checked quest relations, all seven class routes, a visiting dwarf, item starts, both mine triggers, the charger, Hogger's arrest, shared respawns and the children's walk. Some checks supplied items, spell hits, previous rewards or damage directly and accelerated time. The paladin test progressed from level 1 to 5 with extra training money and supplied quest drops.

The 15-second return for Maybell, 30-second recovery for fires and rescued soldiers, and the blocked-path timeouts are estimates. Verify natural loot and pacing, movement and dialogue on the client, and competition for shared objectives with other players. These checks ran with playerbots disabled on a private database.
