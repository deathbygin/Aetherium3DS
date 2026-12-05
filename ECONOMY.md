# Aether economy (proposal)

Status: agreed in outline, not built. The numbers come from `tools/economy_table.py`, which
fills in the tables below from `data/`.

## Why

Today Aether only goes up. A discovery pays 10, combining a pair you already know pays 1
(repeatable forever: free Aether), a visitor pays 10 or 20, and the only thing to spend it on
is weaving (100). Every discovered element can be pulled onto the workbench for free, as often
as you like, so nothing has a cost and nothing you make has value.

The change: **the palette becomes a catalog with prices.** Taking an element out of it costs
Aether; making it yourself on the workbench costs nothing. Combining stays the heart of the
game; what's new is deciding when to buy, when to make, and what to give away.

## The rules

1. **The palette (bar and page) is a catalog, not storage.** Each element shows its cost as a
   small number. You can take as many of anything as you like, as long as you can pay.
2. **The four base elements cost nothing.** Fire, Water, Earth and Air show no number. So
   anything can always be made for free by combining up from them: no soft-lock, and Aether is
   never required to progress.
3. **Placing an element on the workbench charges its cost**, whether it's dragged there or
   tapped onto it from the bar. It's charged when it lands, not when it's picked up.
   These are free:
   - dropping it into a palette bar slot (arranging the bar);
   - dropping it on Clear (changing your mind);
   - any drop that doesn't land, and anything that goes back to the palette page.

   If you can't afford it, its number shows in red and it can't be placed; it can still be
   moved into a bar slot.
4. **Things on the workbench are yours.** Moving them around is free. Combining two of them
   uses both up and leaves the result on the workbench; that result cost nothing extra.
   Removing an item (Clear, or dragging it back to the bar) gives **no refund**: a refund would
   turn free combines into Aether (make Steam from Fire and Water, "return" it, repeat).
5. **A combination that makes nothing costs 1 Aether** (the spark fizzles); both items stay.
   With less than 2 it takes what's left, and at 0 it's free, so a player is never stopped from
   experimenting (visitors can be switched off in settings).
6. **An element's cost** is twice the number of base elements its cheapest recipe tree uses up
   It's worked out from the recipes, so it updates itself when recipes change. Making it yourself
   is the cheap way; buying it skips the chain of combines.

   Where a recipe chain gives a silly answer (Wood ran through Human and Tool and cost more than
   a Plane), the cost is set by hand in `data/costs.csv`, with the reason on each line; whatever
   is made from it follows from the set cost. About 50 are set: basic materials, crops and
   common animals made cheaper, machines made dearer (Wood 16, Plane 120, Rocket 200).
7. **Discoveries pay back their full cost**, once: the element's cost, or what its
   cheapest ingredients cost if that's more (it can be, for a hand-set cost). So buying the
   ingredients to discover something never loses (less any wrong guesses on the way), and making
   them yourself makes it all profit. Remaking
   something you know pays nothing.
8. **Visitors keep what they're given and pay for it:**
   - a right answer pays **2 × its cost** (at least 5);
   - their favourite pays **5 × its cost** (at least 10).

   So helping a visitor always pays more than the element cost: given from the workbench it's
   all profit, and given straight from the palette (charged only if they accept it) it still
   doubles on a right answer and pays five times over on the favourite. The minimums cover the free base
   elements, which would otherwise pay nothing.
9. **Weaving** still costs 100 Aether, and uses up the two workbench items woven together. A
   woven element costs its two ingredients' costs added up, plus 20 (shown in the catalog like
   any other).
10. **Hints are bought for 100 Aether.** A new game starts with 3 free hints; none are earned
    after that (not from discoveries, play time or favourite answers). Once the free ones are
    used, the hint button shows the price and each press buys and uses one.
11. **Play Coins buy Aether at the Mystic's Shack: 1 coin = 5 Aether.** The 3DS gives a coin
    for every 100 steps (at most 10 a day, 300 held), so walking is worth up to 50 Aether a day
    and a full purse of 300 coins is 1,500. The coins are taken first, then the Aether is added
    and saved, so a failure never makes Aether from nothing. No more coins are taken than the
    Aether cap (999,999) has room for.

## What the player decides

- **Make or buy**: combine it up from scratch (free, takes a few minutes) or take it from the
  catalog (costs Aether, instant).
- **Guess or think**: a wrong guess costs Aether, so working out a likely pair (or using a
  hint) beats trying everything.
- **Which answer to give**: the Wanderer is cold; Fire is free and pays 5, Campfire is their
  favourite and pays far more, but you have to make or buy one.
- **What to keep on the workbench**: a Barn sitting there is ready for the Farmer's next request.
- **What to spend on**: buying elements, weaving and hints.

## Numbers

<!-- prices -->
| | Median | 75th % | 90th % | Most |
|---|---|---|---|---|
| Cost | 24 | 36 | 54 | 200 |
| Combines to make it from scratch | 10 | 15 | 19 | 28 |

All 496 discoveries together pay **15,566 Aether**.

Sample visitor requests (pay for a right answer / the favourite):

| Request | Cheapest right answer | The favourite |
|---|---|---|
| Brr! I'm frozen to the bone out here. | Fire (cost 0): pays 5 | Campfire (cost 10): pays 50 |
| My fields are bone dry. | Water (cost 0): pays 5 | Rain (cost 8): pays 40 |
| It's too dark to find the harbour. | Fire (cost 0): pays 5 | Lighthouse (cost 24): pays 120 |
| Something sweet for the festival? | Apple (cost 20): pays 40 | Cake (cost 36): pays 180 |
| How am I meant to get to space? | Rocket (cost 200): pays 400 | Rocket (cost 200): pays 1000 |
| The king needs a new castle. | Brick (cost 6): pays 12 | Castle (cost 32): pays 160 |

Every element's cost, by category:

- **Fire** (11): Energy 4, Lava 4, Volcano 6, Ash 8, Wildfire 8, Campfire 10, Forge 16, Electricity 18, Torch 26, Fireworks 30, Laser 40
- **Water** (25): Mist 4, Sea 4, Geyser 6, Ocean 6, Spring 6, Swamp 6, Wave 6, Hot Spring 8, Lagoon 10, Puddle 10, River 10, Tsunami 10, Ice 12, Lake 12, Pond 12, Delta 14, Iceberg 14, Whirlpool 14, Dew 16, Flood 18, Tide 18, Waterfall 18, Glacier 20, Reef 22, Icicle 34
- **Earth** (27): Dust 4, Hill 4, Mud 4, Earthquake 6, Island 6, Mountain 8, Pebble 8, Sand 8, Beach 10, Boulder 10, Clay 10, Ore 10, Peat 10, Cliff 12, Tundra 12, Cave 14, Dune 14, Soil 14, Valley 14, Desert 16, Gravel 16, Stalactite 16, Crater 20, Sinkhole 22, Canyon 26, Savanna 28, Fossil 38
- **Air** (6): Pressure 4, Steam 4, Wind 6, Sky 8, Cold 10, Smoke 10
- **Weather** (17): Cloud 6, Fog 8, Rain 8, Lightning 10, Sandstorm 10, Storm 10, Thunder 12, Tornado 12, Frost 14, Hurricane 14, Rainbow 14, Snow 16, Drought 20, Hail 20, Avalanche 22, Blizzard 22, Snowball 32
- **Material** (62): Brick 6, Pumice 6, Salt 6, Stone 6, Granite 8, Metal 8, Slate 8, Glass 10, Ink 10, Coal 12, Copper 12, Crystal 12, Sandstone 12, Obsidian 14, Ruby 14, Diamond 16, Limestone 16, Oil 16, Paint 16, Sulfur 16, Thread 16, Wood 16, Cement 18, Paper 18, Tar 18, Tin 18, Chalk 20, Concrete 20, Gold 20, Marble 20, Pearl 20, Quartz 20, Sapphire 20, Iron 22, Charcoal 24, Emerald 24, Rust 24, Silver 24, Soap 24, Steel 24, Wire 24, Wool 24, Amethyst 26, Flint 26, Magnet 26, Gunpowder 28, Bronze 30, Leather 30, Nail 30, Plank 30, Resin 30, Rope 30, Rubber 30, Wax 30, Amber 32, Fabric 32, Lens 34, Porcelain 36, Chain 38, Gear 38, Plastic 40, Silk 56
- **Life** (54): Life 8, Plant 10, Algae 12, Grass 12, Fern 14, Moss 14, Reed 14, Cotton 16, Herb 16, Mold 16, Mushroom 16, Pinecone 16, Seaweed 16, Wheat 16, Cactus 18, Coral 18, Oasis 18, Pine 18, Apple 20, Bean 20, Berry 20, Carrot 20, Corn 20, Flower 20, Potato 20, Rice 20, Seed 20, Tomato 20, Flytrap 22, Hay 22, Lily 22, Sprout 22, Tree 22, Vine 22, Coconut 24, Meadow 24, Pollen 24, Pumpkin 24, Root 24, Sugarcane 24, Leaf 28, Palm Tree 28, Bamboo 30, Sunflower 30, Fruit 32, Garden 32, Grape 32, Willow 32, Bush 34, Forest 36, Rose 38, Orange 42, Jungle 44, Orchard 58
- **Sky** (17): Sun 10, Aurora 12, Moon 14, Space 16, Star 16, Sunset 16, Meteor 18, Planet 18, Black Hole 20, Nebula 20, Asteroid 22, Night 22, Constellation 24, Eclipse 24, Satellite 24, Comet 28, Galaxy 32
- **Animal** (80): Fish 10, Insect 12, Shell 12, Worm 12, Ant 14, Dragonfly 14, Egg 14, Firefly 14, Anthill 16, Bird 16, Dolphin 16, Frog 16, Shark 16, Duck 18, Animal 20, Jellyfish 20, Mouse 20, Octopus 20, Seagull 20, Starfish 20, Crab 22, Feather 22, Lizard 22, Mole 22, Beetle 24, Eagle 24, Ladybug 24, Pig 24, Snail 24, Turtle 24, Whale 24, Butterfly 26, Flamingo 26, Kangaroo 26, Penguin 26, Sheep 26, Spider 26, Tortoise 26, Cat 28, Crocodile 28, Goat 28, Scorpion 28, Swan 28, Bat 30, Beaver 30, Chicken 30, Hedgehog 30, Otter 30, Owl 30, Peacock 30, Rabbit 30, Bee 32, Cow 32, Seal 32, Snake 32, Bear 34, Wolf 34, Bone 36, Nest 36, Squirrel 36, Dog 38, Caterpillar 40, Deer 40, Fox 40, Moth 40, Parrot 40, Giraffe 42, Horse 42, Polar Bear 44, Seahorse 44, Dinosaur 46, Koala 46, Monkey 46, Elephant 48, Web 48, Zebra 50, Beehive 54, Camel 56, Lion 56, Panda 56
- **People** (197): Oven 8, Well 8, Bucket 10, Bottle 12, Lantern 12, Wall 12, Dam 14, Battery 16, Bridge 16, Chimney 16, Flute 16, Milk 16, Omelette 16, Sundial 16, Bread 18, Hourglass 18, Human 18, Igloo 18, Mirror 18, Tea 18, Boat 20, Butter 20, Flour 20, Greenhouse 20, Map 20, Sugar 20, Toast 20, Tower 20, Axe 22, Candy 22, Coffee 22, Dough 22, House 22, Popcorn 22, Pyramid 22, Syrup 22, Window 22, Abacus 24, Barrel 24, Builder 24, Juice 24, Kite 24, Lighthouse 24, Mine 24, Radio 24, Ship 24, Tool 24, Wind Turbine 24, Bacon 26, Baker 26, Fries 26, Ice Cream 26, Shovel 26, Solar Panel 26, Basket 28, Book 28, Door 28, Fisher 28, Fridge 28, Light Bulb 28, Ruins 28, Windmill 28, Honey 30, Knife 30, Soup 30, Submarine 30, Sushi 30, Vase 30, Wheel 30, Aquarium 32, Ball 32, Balloon 32, Bow 32, Candle 32, Castle 32, Cheese 32, Ladder 32, Pen 32, Pickaxe 32, Raft 32, Roast 32, Saw 32, Sled 32, Statue 32, Watermill 32, Artist 34, Astronaut 34, Astronomer 34, Blacksmith 34, Chair 34, Farmer 34, Fishing Rod 34, Fountain 34, Harbor 34, Painting 34, Pasta 34, Pottery 34, Road 34, Snowman 34, Television 34, Cake 36, Chocolate 36, Key 36, Medicine 36, Necklace 36, Oar 36, Pancake 36, Ring 36, Salad 36, Arrow 38, Explorer 38, Farm 38, Flag 38, Hut 38, Needle 38, Sailor 38, Sword 38, Bakery 40, Brush 40, Cookie 40, Jam 40, Lumberjack 40, Net 40, Scythe 40, Shield 40, Umbrella 40, Anchor 42, Miner 42, Palace 42, Pie 42, Pizza 42, Telephone 42, Tunnel 42, Barn 44, Coin 44, Meat 44, Sandwich 44, Shepherd 44, Stew 44, Village 44, Wine 44, Cart 46, Drum 46, Microscope 46, Bed 48, Telescope 48, Beekeeper 50, Clothes 50, Hunter 50, Letter 50, Library 50, Camera 52, City 52, Bell 54, Clock 54, Doctor 54, Fence 54, Museum 54, Canoe 56, Crown 56, Knight 56, Railway 56, Armor 58, Hospital 58, Bicycle 60, Engine 60, Factory 60, Scissors 60, Table 60, Train 60, Burger 62, Plow 62, Tent 62, Compass 64, Park 64, Power Plant 64, Market 66, Bandage 68, Glasses 68, Observatory 68, School 72, Skyscraper 72, Zoo 72, Station 78, Motorcycle 80, Carriage 88, Car 90, Computer 90, Blimp 92, Robot 98, Tractor 98, Bus 110, Plane 120, Pilot 138, Helicopter 148, Airport 172, Rocket 200

Most expensive, and the recipe that sets the cost:

- Rocket 200: made from Engine (60) and Space (16)
- Airport 172: made from Plane (120) and City (52)
- Helicopter 148: made from Plane (120) and Windmill (28)
- Pilot 138: made from Human (18) and Plane (120)
- Plane 120: made from Metal (8) and Bird (16)
<!-- /prices -->

## Changes to the game

- Element data: each element gets its cost and its discovery payment, worked out at build time
  by `tools/gen_elements.py` (as `economy_table.py` does, reading `data/costs.csv`) into the
  generated element table. Woven costs are set when woven.
- Palette bar and page: a small cost on each element (none on the base elements), red when you
  can't afford it.
- Placing on the workbench (drop or tap) charges the cost, with the Aether counter ticking down
  and a refusal ("Not enough Aether") when short. Bar slots, Clear and the page stay free.
- Giving from the palette to a visitor charges the cost only on a right answer.
- Combine results: no +1 for known pairs. A discovery pays its full cost; a failed combination
  costs 1.
- Visitors: payment from the cost as above. The answer lists stay as they are.
- Hints: no more earning. A new game banks 3; when the bank is empty the hint button reads
  "Hint ◆100" and buys one on press. Saves keep just the bank (`hints=N`).
- Save: nothing new to store (the workbench is already saved). Old saves keep their Aether.

