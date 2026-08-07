#pragma once

#include <QString>
#include <QMap>
#include <QList>
#include <QPair>

struct ItemDef {
    int id;
    const char* name;
};

struct ItemCategory {
    QString name;
    QList<ItemDef> items;
};

inline QList<ItemCategory> buildItemDatabase() {
    QList<ItemCategory> cats;

    // Plant
    {
        QList<ItemDef> items = {
            {200,"Cherry Wood"},{201,"Larch Wood"},{202,"Poplar Wood"},{203,"Red Wood"},
            {205,"Walnut Wood"},{212,"Cherry Sapling"},{213,"Larch Sapling"},{214,"Poplar Sapling"},
            {215,"Redwood Sapling"},{217,"Walnut Sapling"},{218,"Cherry Wood Leaves"},{219,"Larch Leaves"},
            {220,"Poplar Leaves"},{221,"Redwood Leaves"},{223,"Walnut Leaves"},{224,"Grass"},
            {225,"Withered Grass"},{226,"Soil-shoot"},{227,"Perilla"},{228,"Hollyhock"},
            {229,"Corn"},{230,"Giant Buru"},{231,"Giant Buru Seeding"},{232,"Aerial Root"},
            {233,"Red Clay"},{234,"Rice"},{236,"Cucumber"},{237,"Redwood Fruit"},
            {239,"Giant Scaly Fruit"},{240,"GSF Seeding"},{241,"Sweetpotato"},{242,"Cerus Stem"},
            {243,"Wild Corn"},{245,"Aquatic Plant"},{246,"Seaweed"},{247,"Floating Petal"},
            {248,"Floating Wooden Board"},{249,"Pinecone"},{250,"Lotus"},{251,"Bamboo"},
            {252,"Bamboo Leaves"},{253,"Bamboo Shoot"},{254,"Peachwood"},{255,"Peach Leaves"},
            {256,"Peach Sapling"},{257,"Genwood"},{258,"Genwood Leaves"},{259,"Genwood Sapling"},
            {260,"Bald Genwood"},{261,"Horas Spore Stipe"},{262,"Moss"},{263,"Horas Spore Seed"},
            {264,"Cinerous Board"},{265,"Bald Genwood Board"},{266,"Mutated Soil-shoot"},
            {267,"Mutated Perilla"},{268,"Mutated Plant Stall"},{269,"Fluorescent Grass"},
            {270,"Horas Spore White"},{271,"S Orange"},{272,"HS Ugnu"},{273,"HS Lightblue"},
            {274,"HS Yellow"},{275,"HS Greenlight"},{276,"HS Redlight"},{277,"HS Green"},
            {278,"HS Red"},{279,"HS Green Stabilo"},{280,"HS Purple"},{281,"HS Blue"},
            {282,"HS Brown"},{283,"HS Grey"},{284,"HS White Grey"},{285,"HS Black"},
            {286,"Mutated H Spore Stipe"},{287,"Ball Less Fern"},{288,"Capitulum Fern"},
            {292,"Coconut Sapling"},{295,"Large Coconut"},{297,"Mutated Large Coconut"},
            {300,"Campanula"},{301,"Orchid"},{302,"Limonium Sinuatum"},{303,"Dracaena Flower"},
            {304,"Hyacinth"},{305,"Crowfoot Grass"},{306,"Dracaena"},{307,"Red Agave"},
            {308,"Orange Agave"},{309,"Grey Agave"},{310,"Pink Agave"},{311,"White Coco Flower"},
            {312,"Tecoma Stans"},{313,"Wild Rose"},{314,"Red Alga"},{321,"Peach Blossoms"},
            {322,"Blossoms"},{323,"Fallen Leaves"},{324,"Cherry Fruit"},{325,"Larch Fruit"},
            {326,"Arbor Fruit"},{327,"Genwood Fruit"},{328,"Redwood Fruit2"},{329,"Walnut Fruit"},
            {330,"Peach Fruit"},{331,"Poplar Fruit"},{385,"Banana Block"},{386,"Banana Tree Trunk"},
            {392,"Shrub"},{394,"Stardust Leaves"},{395,"Rainforest Arbor Leaves"},
            {396,"Rainforest Core Arbor"},{431,"Campanula Seed"},{432,"Orchid Seed"},
            {433,"Limonium Sinuatum Seed"},{434,"Dracaena Flower Seed"},{435,"Hyacinth Seed"},
            {436,"Crowfoot Grass Seed"},{437,"Dracaena Seed"},{438,"Red Agave Seed"},
            {439,"Orange Agave Seed"},{440,"Grey Agave Seed"},{441,"Pink Agave Seed"},
            {442,"White Coco Flower Seed"},{443,"Tacoma Stans Seed"},{444,"Wild Rose Seed"},
            {465,"Carmine Poison Mushroom"},{477,"Populus Wood"},{478,"Populus Branch"},
            {479,"Populus Twig"},{480,"Populus Leaves"},{579,"Rainforest Arbor"},
            {590,"Sacred Trunk"},{592,"Sacred Leaves"},{760,"Coltsfoot Seed"},{761,"Coltsfoot"},
            {762,"Withered Shrub Sapling"},{763,"Withered Shrub"},{764,"Blessed Snow Lotus"},
            {1186,"Equinox Flower"},{1187,"Equinox Pineapple"},{1194,"Equinox Seed"},
            {1798,"Fluorescent Grass2"},{1472,"Cherry Tree"},{150012,"Ice Fern"},
            {150047,"Larch Branch"},{150048,"Larch Twig"},
            {200380,"Void Glowshroom Stalk"},{200381,"Void Glowshroom Cap"},
            {200390,"Void Fruitwood"},{200391,"Void Fruitwood Leaf"},{200392,"A Thin Branch"},
            {200394,"Void Campanula Seed"},{200395,"Void Campanula"},{200396,"Void Crowfoot Seed"},
            {200397,"Void Crowfoot"},{200398,"Void Limonium Sinuatum"},{200399,"Void Orchid"},
            {200400,"Void Dracaena Flower"},{200401,"Void Dracaena"},{200402,"Void Hyacinth"},
            {200403,"Void Tecoma Stans"},{200404,"Void Agave"},{200405,"Void White Coco Flower"},
            {200406,"Void Wild Rose"},{200407,"Void Coltsfoot"},{200408,"Void Equinox Flower"},
            {200410,"Thick Void Fruitwood"},{200413,"Void Melon Hat 1"},{200414,"Void Melon Hat 2"},
            {200415,"Void Melon Hat 3"},{200416,"Void Melon Hat 4"},{200417,"Void Flower"},
            {200418,"Soil-shoot Seeds"},{200419,"Perilla Seed"},
        };
        cats.append({"Plant", items});
    }

    // Equipment
    {
        QList<ItemDef> items = {
            {11232,"Devilfall Mask"},{11591,"Wings"},{11639,"Sandproof Cloak"},
            {11642,"Diving Mask"},{11643,"Diving Suit"},{11644,"Diving Fins"},
            {11645,"Adv Diving Mask"},{11646,"Adv Diving Suit"},{11647,"Adv Diving Fins"},
            {11650,"Corolla of Luck"},{12068,"Snowball Projectile"},
            {12201,"Leather Helmet"},{12202,"Leather Cuirass"},{12203,"Leather Greaves"},
            {12204,"Leather Boots"},{12205,"Leather Cloak"},{12206,"Flamo Cloak"},
            {12207,"Tungsten Cloak"},{12208,"Sardonyx Cloak"},{12209,"Mithril Cloak"},
            {12210,"Lava Cloak"},{12211,"Chain Helmet"},{12212,"Chain Cuirass"},
            {12213,"Chain Greaves"},{12214,"Chain Boots"},{12216,"Brass Helmet"},
            {12217,"Brass Cuirass"},{12218,"Brass Greaves"},{12219,"Brass Boots"},
            {12221,"Mithril Helmet"},{12222,"Mithril Cuirass"},{12223,"Mithril Greaves"},
            {12224,"Mithril Boots"},{12231,"Titanium Helmet"},{12232,"Titanium Cuirass"},
            {12233,"Titanium Greaves"},{12234,"Titanium Boots"},{12241,"Tungsten Helmet"},
            {12242,"Tungsten Cuirass"},{12243,"Tungsten Greaves"},{12244,"Tungsten Boots"},
            {12246,"Boarman Mask"},{12253,"Rocket Backpack"},{12275,"Oxygen Backpack"},
            {12276,"Oxygen Mask"},{12277,"Fireproof Backpack"},{12279,"Cold Resistant Cloak"},
            {12312,"Cold Resistant Helmet"},{12313,"Cold Resistant Cuirass"},
            {12314,"Cold Resistant Greaves"},{12315,"Cold Resistant Boots"},{12822,"Sky Rocket"},
        };
        cats.append({"Equipment", items});
    }

    // Weapon
    {
        QList<ItemDef> items = {
            {11061,"Large Sword"},{11230,"Bangbang Hummer"},{11569,"Wooden Staff"},
            {11580,"Ordinary Staff"},{11581,"Fiery Staff"},{11582,"Lightning Staff"},
            {11583,"Poison Staff"},{11584,"Revival Staff"},{11585,"Summoning Staff"},
            {11592,"Boomberang"},{11667,"Ice Staff"},{11668,"Frigid Staff"},
            {11672,"Ice Mist Bottle"},{12001,"Wooden Weapon"},{12002,"Stone Spear"},
            {12003,"Dagger"},{12004,"Brass Spear"},{12005,"Energy Sword"},{12009,"Reaper"},
            {12010,"Titanium Warhammer"},{12012,"Stone Sword"},{12013,"Energy Spear"},
            {12050,"Mithril Bow"},{12056,"Dragon Bone Bow"},{12061,"Shark Bow"},
            {12063,"Devilfish Harpoon"},{12281,"Slingshot"},{12283,"Crossbow"},
            {12284,"Bazooka"},{12288,"Blowgun"},{12291,"Energy Pulse Bow"},
            {12294,"Impact Gun"},{12309,"Scorpion Shell Shield"},{12310,"Scorpion Sting Shield"},
            {12311,"Roaring Sand"},{12316,"Frozen Stick"},{12317,"Wooden Shield"},
            {12318,"Brass Shield"},{12319,"Titanium Shield"},{12587,"Egg Gun"},
            {12589,"Fluorescent Slingshot"},
            {15000,"Submachine Gun"},{15001,"Revolver"},{15002,"Cowboy Revolver"},
            {15004,"Sniper Rifle"},{15005,"Machine Gun"},{15006,"Shotgun"},
            {15009,"Uzi SMG"},{15010,"MP5K SMG"},{15011,"Thompson"},{15012,"P-90 SMG"},
            {15013,"JS9 SMG"},{15014,"AK Rifle"},{15015,"M416 Rifle"},{15016,"Gold M416"},
            {15017,"Crimson Flame M416"},{15018,"Ice M416"},{15019,"AUG-Rapid"},
            {15500,"Pan"},{15529,"Physical Eraser Gun"},
            {200382,"Void Fruit"},{200389,"Void Mega Swirl Bomb"},
        };
        cats.append({"Weapon", items});
    }

    // Tool
    {
        QList<ItemDef> items = {
            {10119,"Blueprint Generator"},{10120,"Plant Generator"},{10121,"River Generator"},
            {10122,"Little Pudding"},{10123,"Handheld Portal"},{10500,"Terrain Editor"},
            {10501,"Miniature Combination"},
            {11001,"Brass Axe"},{11002,"Stone Axe"},{11003,"Mithril Axe"},{11004,"Titanium Axe"},
            {11005,"Chainsaw"},{11011,"Brass Pickaxe"},{11012,"Stone Pickaxe"},
            {11013,"Mithril Pickaxe"},{11014,"Titanium Pickaxe"},{11015,"Tungsten Drill"},
            {11016,"Horas Copper Drill"},{11021,"Brass Shovel"},{11022,"Stone Shovel"},
            {11023,"Mithril Shovel"},{11024,"Titanium Shovel"},{11025,"Tungsten Shovel"},
            {11031,"Brass Rake"},{11032,"Stone Rake"},{11033,"Mithril Rake"},
            {11034,"Titanium Rake"},{11035,"Tungsten Rake"},{11049,"Bottled Water"},
            {11051,"Bottled Water2"},{11052,"Lava Crucible"},{11058,"Fishing Net"},
            {11059,"Candy Cane Pickaxe"},{11060,"Lollipop Axe"},{11062,"Large Shovel"},
            {11064,"Crucible"},{11070,"Wrench"},{11095,"Horas Cloud Bottle"},
            {11100,"Handheld Editor"},{11101,"Connector"},{11231,"Polymer Gloves"},
            {11314,"Simple Bowl"},{11320,"Small Glass Bottle"},{11333,"Triangle Portal Shard"},
            {11613,"Stone Creation Hammer"},{11614,"Brass Creation Hammer"},
            {11615,"Mithril Creation Hammer"},{11616,"Titanium C Hammer"},
            {11617,"Empty Shower"},{11628,"Shower"},{11641,"Ocean Transform Stone"},
            {11649,"Water Cannon"},{11656,"Unused Glow Stick"},{11658,"Used Glow Stick"},
            {12011,"Holographic Projector"},{12239,"Spray Paint Can"},
            {12247,"Paintball Gun"},{12283,"Gravity Gloves"},{12579,"Horn"},
            {12711,"Battle Horn"},{12721,"Ordinary Fishing Rod"},
            {12820,"Basketball Jersey"},{12821,"Soccer Shirt"},
            {12823,"X-Bomb"},{12824,"Mini X-Bomb"},{12825,"I-Bomb"},{12826,"Mini I-Bomb"},
            {12827,"Air Balloon"},{12828,"Colorful Balloon"},{12830,"Sky Lantern"},
            {12833,"Weather Firework"},{12834,"Illuminator"},{12835,"Repeller Firework"},
            {13420,"Soccer"},{13425,"Basketball"},{13800,"Roller Coaster Carriage"},
            {13802,"Roller Coaster Engine"},{13803,"Rocket"},{13806,"Dragonboat"},
            {13807,"Leather Raft"},{13808,"Lotus Lantern"},
        };
        cats.append({"Tool", items});
    }

    // Consumables
    {
        QList<ItemDef> items = {
            {236,"Cucumber"},{239,"Giant Scaly Fruit"},{241,"Sweetpotato"},{378,"Arbor Fruit"},
            {465,"Carmine Poison Mushroom"},{710,"Silk Thread"},{1187,"Equinox Pineapple"},
            {11229,"Skewered Bamboo Shoots"},{11321,"Giant Scaly Fruit Juice"},
            {11326,"Bottled Fructose Syrup"},{11331,"Star Station Energycore"},
            {11335,"Upgrade Part A-Type"},{11403,"Redwood Fruit"},{11422,"Giant Coconut Leaf"},
            {11423,"Giant Mutated Coco Leaf"},{11424,"Coconut Shell"},{11599,"Banana"},
            {11600,"Starry Banana"},{11654,"Equinox Pineapple2"},{11659,"Sundried Gugufish"},
            {11825,"Shrub Seed"},{11901,"Festival Mood Cake"},{11915,"Coral Polyp"},
            {12494,"Roasted Sweetpotato"},{12495,"Roasted Corn"},{12497,"Over Toasting Meat"},
            {12498,"Night Vision Spore"},{12499,"Sprinting Roast Dodo"},{12500,"Cherry"},
            {12501,"Fruit Platter"},{12502,"Noodle"},{12503,"Pinecone"},
            {12504,"Honeycomb Shard"},{12505,"Cucumber in Sauce"},{12507,"Corn Dessert"},
            {12508,"Giant Scaly Fruit Slice"},{12509,"Bottled Milk"},
            {12510,"Stewed Dodo Soil Shoot"},{12511,"Bottled Honey"},
            {12512,"Mashed Sweetpotato"},{12515,"Giant Buru Stripe"},
            {12516,"Wowomon Steak"},{12517,"Roast Wowomon"},{12518,"Dodo Meat"},
            {12519,"Roast Dodo"},{12520,"Fresh Gugufish"},{12521,"Roast Gugufish"},
            {12522,"Tonton Meat"},{12523,"Roast Tonton Meat"},{12529,"Cooked Rice"},
            {12530,"Deer Lamb"},{12531,"Roast Deer Lamb"},{12532,"Rabbit"},
            {12533,"Roast Rabbit"},{12534,"Pan Fried Rabbit"},{12535,"Yak Meat"},
            {12536,"Grilled Yak Meat"},{12537,"Yak Meat Jerky"},{12538,"Fruit Smoothie"},
            {12539,"Fern Custard"},{12540,"Noodles with Fried Eggs"},{12541,"Baked Fries"},
            {12542,"Vegetable Soup"},{12543,"Roast Dodo Bucket"},{12544,"Barbecue Noodles"},
            {12545,"Deer Casserole"},{12546,"Ham"},{12547,"Smelly Ham"},
            {12548,"Crab Stick Ham"},{12549,"Milky Candy"},{12550,"Noodles Fried Eggs2"},
            {12551,"Yummy Fries"},{12552,"Yummy Giant Buru Pie"},{12553,"Yummy Corn Dessert"},
            {12554,"Yummy Vegetable Soup"},{12555,"Yummy Cucumber"},
            {12556,"Giant Scaly Fruit Juice2"},{12557,"Yummy Fruit Platter"},
            {12558,"Yummy Roast Dodo"},{12559,"Yummy Barbecue Noodles"},
            {12560,"Yummy Deer Casserole"},{12561,"Yummy Ham"},{12562,"Yummy Smelly Ham"},
            {12563,"Yummy Crab Stick"},{12564,"New Year Dumpling"},
            {12565,"Oddly Flavored Candy"},{12566,"Bad Dumplings"},{12567,"Festival Dumpling"},
            {12568,"Rice Cake"},{12569,"Black Rice Ball"},{12570,"Purple Rice Ball"},
            {12571,"Yellow Rice Ball"},{12572,"Cherry Juice"},{12573,"Bubble Juice"},
            {12574,"Devil Juice"},{12575,"Zongzi"},{12576,"Bubble Gum"},
            {12577,"Cucumber Feast"},{12580,"Dog Whistle"},{12581,"Crab Stick"},
            {12583,"Oxy"},{12594,"First Aid Pack"},{12599,"Wizard Mace"},{12600,"Cotton"},
            {12601,"Peach"},{12602,"Redwood Fruit"},{12603,"Walnut"},{12604,"Poplar Fruit"},
            {12606,"Hemostat"},{12607,"Raw Ostrich Leg"},{12608,"Roast Ostrich Leg"},
            {12609,"Fried Ostrich Eggs"},{12610,"Populus Flower"},{12613,"Cactus Fruit"},
            {12615,"Raw Seaweed"},{12681,"Fern Spiked Stem"},{12619,"Thorn Ball"},
            {12626,"Bandage"},{12703,"Fresh Clow Fish"},{12704,"Fresh Kikifish"},
            {12705,"Roast Clowfish"},{12706,"Roast Kikifish"},{12707,"Sundried Clowfish"},
            {12708,"Sundried Kikifish"},{12709,"Key"},{12715,"Red Alga Strength Potion"},
            {12716,"Breathing Potion"},
        };
        cats.append({"Consumables", items});
    }

    return cats;
}
