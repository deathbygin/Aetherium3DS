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
| Cost | 28 | 40 | 58 | 218 |
| Combines to make it from scratch | 11 | 16 | 20 | 29 |

All 496 discoveries together pay **17,344 Aether**.

Sample visitor requests (pay for a right answer / the favourite):

| Request | Cheapest right answer | The favourite |
|---|---|---|
| Brr! I'm frozen to the bone out here. | Fire (cost 0): pays 5 | Campfire (cost 18): pays 90 |
| My fields are bone dry. | Water (cost 0): pays 5 | Rain (cost 8): pays 40 |
| It's too dark to find the harbour. | Fire (cost 0): pays 5 | Lighthouse (cost 24): pays 120 |
| Something sweet for the festival? | Apple (cost 20): pays 40 | Cake (cost 36): pays 180 |
| How am I meant to get to space? | Rocket (cost 200): pays 400 | Rocket (cost 200): pays 1000 |
| The king needs a new castle. | Brick (cost 6): pays 12 | Castle (cost 32): pays 160 |

Every element's cost, by category:

- **Fire** (11): Energy 4, Lava 4, Volcano 6, Wildfire 8, Ash 12, Forge 16, Campfire 18, Electricity 18, Torch 34, Fireworks 38, Laser 40
- **Water** (25): Mist 4, Sea 4, Geyser 6, Ocean 6, Spring 6, Swamp 6, Wave 6, Hot Spring 8, Puddle 10, River 10, Tsunami 10, Ice 12, Lake 12, Pond 12, Delta 14, Iceberg 14, Lagoon 14, Whirlpool 14, Dew 16, Flood 18, Tide 18, Waterfall 18, Glacier 20, Reef 22, Icicle 34
- **Earth** (27): Dust 4, Hill 4, Mud 4, Earthquake 6, Island 8, Mountain 8, Pebble 8, Sand 8, Beach 10, Boulder 10, Ore 10, Clay 12, Cliff 12, Tundra 12, Cave 14, Dune 14, Soil 14, Valley 14, Desert 16, Gravel 16, Stalactite 16, Crater 20, Peat 22, Sinkhole 22, Canyon 26, Savanna 28, Fossil 40
- **Air** (6): Pressure 4, Steam 4, Wind 6, Sky 8, Cold 10, Smoke 14
- **Weather** (17): Cloud 6, Fog 8, Rain 8, Lightning 10, Sandstorm 10, Storm 10, Thunder 12, Tornado 12, Frost 14, Hurricane 14, Snow 16, Rainbow 18, Drought 20, Hail 20, Avalanche 22, Blizzard 22, Snowball 32
- **Material** (62): Brick 6, Pumice 6, Salt 6, Stone 6, Metal 8, Glass 10, Granite 10, Copper 12, Crystal 12, Sandstone 12, Ink 14, Obsidian 14, Ruby 14, Coal 16, Oil 16, Slate 16, Thread 16, Wood 16, Paper 18, Tin 18, Diamond 20, Gold 20, Limestone 20, Paint 20, Quartz 20, Sapphire 20, Sulfur 20, Cement 22, Chalk 24, Concrete 24, Emerald 24, Marble 24, Pearl 24, Silver 24, Tar 24, Wire 24, Wool 24, Amethyst 26, Iron 26, Rust 28, Soap 28, Steel 28, Bronze 30, Charcoal 30, Flint 30, Leather 30, Nail 30, Plank 30, Resin 30, Rope 30, Rubber 30, Wax 30, Amber 32, Fabric 32, Gunpowder 36, Lens 36, Magnet 36, Chain 38, Gear 40, Plastic 40, Porcelain 40, Silk 62
- **Life** (54): Life 8, Plant 10, Algae 12, Grass 12, Fern 14, Cotton 16, Herb 16, Mold 16, Moss 16, Mushroom 16, Pinecone 16, Seaweed 16, Wheat 16, Cactus 18, Coral 18, Oasis 18, Pine 18, Reed 18, Apple 20, Bean 20, Berry 20, Carrot 20, Corn 20, Flower 20, Potato 20, Rice 20, Seed 20, Tomato 20, Flytrap 22, Hay 22, Sprout 22, Tree 22, Coconut 24, Meadow 24, Pollen 24, Root 24, Sugarcane 24, Leaf 28, Lily 28, Palm Tree 30, Sunflower 30, Fruit 32, Vine 32, Willow 32, Bush 34, Pumpkin 34, Forest 38, Rose 38, Bamboo 40, Garden 40, Grape 42, Orange 42, Jungle 46, Orchard 62
- **Sky** (17): Sun 10, Aurora 12, Moon 14, Star 16, Sunset 16, Meteor 18, Planet 18, Black Hole 20, Night 22, Constellation 24, Eclipse 24, Comet 28, Space 32, Nebula 36, Asteroid 38, Galaxy 48, Satellite 218
- **Animal** (80): Fish 10, Insect 12, Worm 12, Ant 14, Egg 14, Firefly 14, Anthill 16, Bird 16, Frog 16, Shark 16, Shell 16, Duck 18, Animal 20, Jellyfish 20, Mouse 20, Seagull 20, Starfish 20, Feather 22, Lizard 22, Dragonfly 24, Eagle 24, Ladybug 24, Octopus 24, Pig 24, Turtle 24, Whale 24, Crab 26, Kangaroo 26, Penguin 26, Spider 26, Beetle 28, Cat 28, Crocodile 28, Goat 28, Scorpion 28, Snail 28, Swan 28, Beaver 30, Butterfly 30, Chicken 30, Dolphin 30, Flamingo 30, Hedgehog 30, Otter 30, Owl 30, Rabbit 30, Bee 32, Cow 32, Seal 32, Bat 34, Bear 34, Mole 34, Peacock 34, Snake 34, Wolf 34, Bone 36, Sheep 36, Nest 38, Caterpillar 40, Deer 40, Fox 40, Moth 40, Parrot 40, Tortoise 40, Giraffe 42, Horse 42, Squirrel 42, Polar Bear 44, Koala 46, Monkey 46, Seahorse 46, Dinosaur 48, Elephant 48, Web 48, Zebra 50, Beehive 54, Dog 54, Lion 56, Panda 56, Camel 58
- **People** (197): Oven 8, Well 8, Bucket 10, Bottle 12, Wall 12, Bridge 16, Milk 16, Omelette 16, Sundial 16, Bread 18, Hourglass 18, Mirror 18, Tea 18, Boat 20, Butter 20, Chimney 20, Flour 20, Flute 20, Greenhouse 20, Human 20, Map 20, Sugar 20, Toast 20, Tower 20, Axe 22, Candy 22, Coffee 22, Dam 22, Dough 22, House 22, Popcorn 22, Pyramid 22, Syrup 22, Window 22, Abacus 24, Barrel 24, Juice 24, Kite 24, Lighthouse 24, Radio 24, Bacon 26, Builder 26, Fries 26, Ice Cream 26, Tool 26, Door 28, Fridge 28, Light Bulb 28, Ruins 28, Shovel 28, Solar Panel 28, Battery 30, Fisher 30, Honey 30, Soup 30, Sushi 30, Aquarium 32, Ball 32, Balloon 32, Book 32, Bow 32, Candle 32, Castle 32, Cheese 32, Ladder 32, Raft 32, Roast 32, Sled 32, Wheel 32, Knife 34, Pasta 34, Pickaxe 34, Saw 34, Television 34, Watermill 34, Basket 36, Blacksmith 36, Cake 36, Chair 36, Chocolate 36, Medicine 36, Oar 36, Pancake 36, Pen 36, Salad 36, Snowman 36, Statue 36, Arrow 38, Baker 38, Flag 38, Fountain 38, Hut 38, Igloo 38, Painting 38, Pottery 38, Road 38, Windmill 38, Artist 40, Bakery 40, Brush 40, Explorer 40, Farm 40, Jam 40, Necklace 40, Ring 40, Sailor 40, Umbrella 40, Cookie 42, Lantern 42, Lumberjack 42, Mine 42, Needle 42, Pie 42, Pizza 42, Scythe 42, Stew 44, Telephone 44, Village 44, Anchor 46, Coin 46, Drum 46, Meat 46, Shield 46, Tunnel 46, Bed 48, Cart 48, Microscope 48, Sandwich 48, Astronaut 52, Beekeeper 52, City 52, Clothes 52, Hunter 52, Palace 52, Ship 52, Telescope 52, Barn 54, Camera 54, Key 54, Letter 54, Library 54, Miner 54, Sword 54, Bell 56, Canoe 56, Clock 56, Doctor 56, Fence 56, Fishing Rod 56, Shepherd 56, Wind Turbine 56, Hospital 58, Museum 58, Submarine 58, Vase 58, Crown 60, Engine 60, Farmer 60, Net 60, Table 60, Factory 62, Tent 62, Bicycle 64, Burger 64, Harbor 64, Railway 64, Plow 66, Wine 66, Bandage 68, Scissors 68, Train 68, Astronomer 72, Glasses 72, Skyscraper 72, Knight 74, Observatory 74, Park 74, School 76, Compass 78, Armor 80, Motorcycle 80, Power Plant 80, Carriage 90, Computer 90, Market 90, Station 90, Blimp 92, Car 92, Zoo 94, Robot 98, Tractor 100, Bus 110, Plane 120, Pilot 140, Helicopter 158, Airport 172, Rocket 200

Most expensive, and the recipe that sets the cost:

- Satellite 218: made from Rocket (200) and Planet (18)
- Rocket 200: made from Engine (60) and Space (32)
- Airport 172: made from Plane (120) and City (52)
- Helicopter 158: made from Plane (120) and Windmill (38)
- Pilot 140: made from Human (20) and Plane (120)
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

