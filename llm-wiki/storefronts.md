---
type: Reference
title: Storefronts Checked Against Street Photos
description: Which real London storefronts in the game are confirmed by a street photo, and how closely each one matches it, in percent.
tags: [london, storefronts, photos, accuracy]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-24T06:00:00-05:00"
sources:
  - id: commons
    resource: https://commons.wikimedia.org/
    title: Wikimedia Commons, photos of London, Ontario
  - id: kartaview
    resource: https://kartaview.org/
    title: KartaView street photos, 2017 and 2018
---

# Storefronts Checked Against Street Photos

A storefront is on the first list only if a real photo of it was laid beside a
picture of the same front in the game, taken by day from the street. Each got
points by eye, the same way for all: place 15, size and floors 15, wall 20,
ground floor 15, sign 15, awning 5, upper windows 10, roof line 5. What a photo
does not show is left out and the rest is scaled up. 100% would mean the photo
and the game could be mistaken for each other in shape and colour; read the
numbers as good to about 5 points either way.

Adult venues are left out.

Date checked: 2026-12-24, every shop in the first table anew
after ornament and own lettering came; the known buildings at the end were scored
the day before. The photos are from Wikimedia Commons and KartaView, with
their year in the table, and are not in the repository. Google Street View
was not used.

**107 storefronts confirmed, 80% match on average, 62 of them 80% or more.**

The scores and remaining differences below predate the Richmond Row work
of 2026-12-27. Between Dundas and Oxford, check the current fronts and shared
shop rows in `tools/cities/london-on.json` and the baked street before relying
on them. The newer comparisons used KartaView street views for the buildings
and the City's 2026 aerials for changes on the ground. They were not rescored.

## Confirmed

| Storefront | Street | Photo (source, year) | Match | What is still off |
|---|---|---|---:|---|
| Pinochi | Dundas Street | Commons: Pinochi, 2026 | 88% | Dripping letters drawn plain; dormer square, not round |
| Jill's Table | King Street | Commons: Jill's Table, 2026 (evening) | 87% | Second line stands beside the name in truth |
| Jonathon | Dundas Street | Commons: Jonathon Bancroft-Snell Gallery, 2026 | 87% | Middle window is one of four panes; second flag missing |
| London Rock | Dundas Street | Commons: Udupi Krishna, SK Jewellery, and London Rock, 2026 | 87% | Hanging banner and small signs beside the door missing |
| The Chef's Table | Dundas Street | Commons: The Chef's Table at Fanshawe College, 2026 | 87% | Second line stands beside the name in truth; flower baskets missing |
| Dough EV | Dundas Street (Old East) | Commons: Dough EV Coffee and Donuts, 2026 | 86% | Donut drawings on the sign and wear of the bricks missing |
| The Bun | Dundas Street | Commons: The Bun, 2026 | 86% | Emblem simplified; glass blocks plain |
| Uber Cool Stuff | Dundas Street | Commons: Uber Cool Stuff, 2026 | 86% | Two dots on the U missing; second line smaller in truth |
| Dumpling House | Richmond Street | Commons: Xiao Fen Guan, Dumpling House, and Cousin Vinny's, 2026 | 85% | Rough corner stones beside it missing |
| Encore Burgers | Dundas Street | Commons: Encore Burgers and Fries, 2026 | 85% | Patio fence missing; hanging sign has a round head |
| Filthy Rebena Vintage | Dundas Street | Commons: Shops along Dundas Street, 2026 | 85% | Painted flowers simplified; one floor shutter colour differs |
| Roli Poli | Richmond Street | Commons: Umiya Sushi and Roli Poli Ice Cream, 2026 | 85% | Pictures in the window missing; lamp over the door missing |
| The Well | Dundas Street | Commons: The Well, 2026 | 85% | Roof edge plainer; palm on the sign missing |
| Udupi Krishna | Dundas Street | Commons: Udupi Krishna, SK Jewellery, and London Rock, 2026 | 85% | Green marble plain; dancing figure on the sign is a disc |
| Attic Books | Dundas Street | Commons: Attic Books, 2026 | 84% | Carved stones and red book carts missing; letters squarer |
| Boulevard King's Pawn | Dundas Street (Old East) | KartaView, 2017 | 84% | Tree hides half of it; sign letters of two sizes in truth |
| Bud Gowan Antiques (former) | Clarence Street | Commons: Former Bud Gowan antiques, 2026 | 84% | Pier at street level and boarded windows missing |
| Century Building | Dundas Street | Commons: Century Building, 2026 | 84% | Glass lighter in truth; mullions finer |
| Cherry's Desserts | Dundas Street | Commons: Shops along Dundas Street, 2026 | 84% | Clover on the sign is cherries here; fourth pair of windows stands apart |
| Commonwealth Coffee Co | Richmond Street | Commons: Commonwealth Coffee Co, 2026 | 84% | Windows upstairs too tall; landlord's large name missing |
| Studio Coffee | Dundas Street | Commons: Studio Coffee, 2026 | 84% | Glass front has a flat arch in truth; parasol missing |
| To Wheels | Dundas Street | Commons: To Wheels, 2026 | 84% | Diamonds flat; lines round the window groups missing |
| Umiya Sushi | Richmond Street | Commons: Umiya Sushi and Roli Poli Ice Cream, 2026 | 84% | Round awning too wide, emblem on it missing |
| A's Home Mart | Hamilton Road | KartaView, 2017 | 83% | Photo is dark; roof overhang and corner door not matched |
| Dundas Pawnbrokers | Dundas Street | Commons: Dundas Pawnbrokers, 2026 | 83% | Roof crest plainer than the carved one; small print on the sign missing |
| Fanshawe College | Dundas Street | Commons: Fanshawe College 32, 2026 | 83% | Emblem left out; carved name and glass box over the door missing |
| Hassan Law | Dundas Street | Commons: Hassan Law, 2026 | 83% | Windows spread too wide; roof has no hump over the round window |
| Mana Lounge | Dundas Street | Commons: The Mana Lounge, 2026 | 83% | Carved window heads plain; middle windows wider in truth |
| SK Jewellers | Dundas Street | Commons: Udupi Krishna, SK Jewellery, and London Rock, 2026 | 83% | Emblem of the second shop missing; letters differ |
| Val's | Richmond Street | Commons: Buzz Bagels, 2026 (right edge) | 83% | Stairs lead to the neighbour in truth; bricks lighter |
| You Made It Cafe | Richmond Street at York | Commons: You Made It Cafe, 2026 | 83% | Bricks too yellow; red piers and carved crest missing |
| Buzz Bagelz | Dundas Street at Richmond | Commons: Buzz Bagels, 2026 | 82% | Rounded picture sign is a disc; fire stairs beside it |
| Villa Milanos Pizza | Hamilton Road | KartaView, 2017 | 82% | Sign stands slanted in truth; photo from the side; photo is of Caribbean Express, there before |
| Casa Latina | Dundas Street | Commons: Casa Latina Community Centre, 2026 | 82% | Recessed windows and leaves on the sign missing |
| David's Bistro | Richmond Street | KartaView, 2017 | 82% | Name stands inside the ring in truth; roof edge plainer |
| Jewel of India | Richmond Street | KartaView, 2017 | 82% | Bookseller beside it in the same house missing |
| Suki Salon | King Street | Commons: Suki Salon, 2026 | 82% | Columns square and only upstairs; window lettering missing |
| T&C Mart | Dundas Street (Old East) | KartaView, 2017 | 82% | Wall too pink; letters climb more in truth |
| Woodfield Bean Co. | Dundas Street | Commons: Coffee Culture, 2026 | 82% | A chain, so under an invented name; panels round the front missing |
| Your Highness | Richmond Street (north of Oxford) | KartaView, 2017 | 82% | Neighbours differ; stone front is rougher |
| Bangkok Pad Thai | Richmond Street | KartaView, 2017 | 81% | Only its right half is in the photo; arch too wide |
| Bowles Building | Dundas Street | Commons: Bowles Building and Capitol Theatre, 2026 | 81% | Carved panels flat; middle door narrower |
| Boxwoods | Richmond Street | KartaView, 2017 | 81% | Lower, with eaves instead of a cornice |
| Capitol Theatre | Dundas Street | Commons: Bowles Building and Capitol Theatre, 2026 | 81% | Carved arch and columns in the window missing |
| Corner Market | Dundas Street East | KartaView, 2017 | 81% | Slanted roof is ribbed and wider; car park in front |
| Cousin Vinny's | Richmond Street | Commons: Xiao Fen Guan, Dumpling House, and Cousin Vinny's, 2026 | 81% | Blind arches between the windows missing; round lamp missing |
| High Lunch | Dundas Street (Old East) | Commons: High Lunch Restaurant, 2026 | 81% | Hanging sign seen edge on; yellow gable behind missing |
| Honey Dip | Dundas Street (Old East) | Commons: The Root Cellar, 2026 | 81% | Photo shows the former name; mural round the window simplified |
| Kuts Klips & Kurls | Hamilton Road | KartaView, 2017 | 81% | House with a brown roof behind the front missing |
| The Scot's Corner | Dundas Street near Wellington | Commons: The Scot's Corner, 2026 | 81% | Beer banners and barrels missing; letters plainer |
| Xiao Fen Guan | Richmond Street | Commons: Xiao Fen Guan, Dumpling House, and Cousin Vinny's, 2026 | 81% | Chinese letters on the sign missing |
| Burger Burger | Richmond Street at John | KartaView, 2017 | 80% | Raised terrace and steps missing, railing stands on the ground |
| CPR Tavern | Richmond Street at Mill | KartaView, 2017 | 80% | Low wing and patio missing |
| Fairgrounds Pizza | Dundas Street East | KartaView, 2017 | 80% | A car hides the ground floor in the photo; words of two sizes |
| Jack's | Richmond Street at Kent | KartaView, 2017 | 80% | Photo does not show its name; bars in the windows missing |
| Mi Casa | Clarence Street | Commons: Mi Casa, 2026 | 80% | Tall arched windows missing, glass too small; was for lease in the photo |
| News Depot | Dundas Street | Commons: Coffee Culture, 2026 (right edge) | 80% | Only half of it is in the photo; no soft drink logo |
| O&V Jewellery & Loans | Richmond Street | KartaView, 2017 | 80% | Bows over the windows deeper in truth; small signs missing |
| Portuguese Gift Shop | Hamilton Road | KartaView, 2017 | 80% | Hanging travel sign missing; cornice deeper in truth |
| Quality Vapes | Richmond Street | KartaView, 2017 | 80% | Bows over the windows deeper in truth; window goods differ |
| The Church Key | Richmond Street | Commons: The Church Key Bistro, 2026 | 80% | Stone bands and rough black foot missing; fan in the gable is a disc |
| Villains | Dundas Street | Commons: 188-190 Dundas Street, 2026 | 80% | All arches alike, right half should be square; arched upper windows missing |
| D&R Smoke Shop | Dundas Street at Richmond | KartaView, 2017 | 79% | Round corner missing; awning goes round it in truth |
| Dundas Discs | Dundas Street | Commons: Shops along Dundas Street, 2026 | 79% | Another shop stands between it and Filthy Rebena; record on the sign simplified |
| For You Consignment | Clarence Street | Commons: For You Consignment, 2026 | 79% | Too long; open passage at the left and twin windows missing |
| Heroes | Dundas Street | Commons: Heroes, 2026 | 79% | Leaded window is one plain pane; comic picture simplified |
| Hi-Times | Richmond Street | KartaView, 2017 | 79% | Pictures and leaves on the sign missing; windows differ |
| Novack's | King Street | KartaView, 2017 | 79% | Green strips hold windows in truth; neon sign plain |
| Almost Free | Dundas Street | Commons: To Wheels and Hassan Law, 2026 (edges) | 78% | Only its two edges are in the photos; letters larger in truth |
| Billy's Deli | Dundas Street | Commons: Magic Mushroom Shop at 111 Dundas St, 2025 (left edge) | 78% | Second line stands beside the name in truth; left part unseen |
| Camera Canada | Dundas Street at Clarence | Commons: Camera Canada, 2026 | 78% | Not quite the corner; pictures in the windows and on the wall missing |
| Delilah's | Richmond Street at John | Commons: Richmond Row London 02, 2015 | 78% | Building only, another bar was in it; door on the corner, stepped gables missing |
| Forest City Surplus | Dundas Street, Argyle | KartaView, 2017 | 78% | Glass corner missing; name is on the wrong side |
| Geri Fashions | Dundas Street at Rectory | KartaView, 2018 | 78% | Only its upper half is in the photo; middle pier missing |
| Lucky Cat | Richmond Street at King | Commons: Lucky Cat Chinese Home-Style Cuisine, 2026 | 78% | Round corner and rough stone foot missing |
| Mexican House | Richmond Street at Albert | Commons: Richmond Row London 012, 2016 | 78% | Building only, a diner was in it; round corner missing |
| Of Courts | Oxford Street East | KartaView, 2017 | 78% | Neighbours too tall and too colourful; ground floor half hidden on the photo |
| Richmond Diamonds | Richmond Street | KartaView, 2017 | 78% | One awning in truth; hanging sign seen edge on |
| Saffron Road | Richmond Street | KartaView, 2017 | 78% | Upper glass is one tall pane; photo from the side |
| The Richmond Tavern | Richmond Street at King | Commons: The Richmond Tavern, 2026 | 78% | Rounded corner missing; lozenge over the painted name missing |
| Casa Cubana | Hamilton Road | KartaView, 2017 | 77% | Taller corner building it leans on missing |
| Chez Cheveux | Richmond Street at John | KartaView, 2017 | 77% | Shop front drawn, in truth a side door |
| Hanger 18 Tattoos | Richmond Street | KartaView, 2017 | 77% | Small first line stands over the name in truth |
| London Mechanics Institute | Dundas Street | Commons: London Mechanics Institute Building, 2012 | 77% | Clock tower missing; dormers plain |
| The Jumpoff London | Richmond Street | KartaView, 2017 | 77% | Letters of many colours are one colour; stone carvings missing; photo is of Puff Time, there before |
| Happy Smoke Vape | Richmond Street | KartaView, 2017 | 77% | Photo in shade; dormer has a pointed roof; photo is of Roman's Leather, there before |
| A Village Tail | Wortley Road | KartaView, 2017 | 76% | Too narrow; shop front does not go round the corner |
| Colour by Schubert | King Street | KartaView, 2017 | 76% | Photo in rain, from the side; roof corner steps up |
| London's Corner | Dundas Street at Clarence | Commons: London's Corner 02, 2026 | 76% | Building behind too wide and too high; slanted glass missing |
| Salon Entrenous | Richmond Street | KartaView, 2017 | 76% | Tall slanted glass boxes over the door missing |
| Burgers | King Street | Commons: The Works, 2026 (evening) | 75% | A chain, so without its name; narrower than in truth |
| Quantum | Richmond Street | Commons: One Richmond Row 03, 2026 (left edge) | 75% | Only its edge is in the photo; two window shapes missing |
| Banh Mi Express | Richmond Street at Piccadilly | KartaView, 2017 | 74% | Faces the side street; second shop beside it missing |
| Sure Seal | Wharncliffe Road South | KartaView, 2017 | 74% | Sign on the photo says auto sales; sign goes round the corner |
| The Inkery | Dundas Street | Commons: Magic Mushroom Shop at 111 Dundas St, 2025 | 74% | Hangs over another shop in truth; iron stairs are balconies here |
| Nova Vita | Richmond Street | KartaView, 2017 | 73% | Writing on the round awnings missing; bowed gable missing |
| Palace Theatre | Dundas Street (Old East) | Commons: 710 Dundas Palace Theatre, 2013 | 72% | Upper sign seen edge on; gable is a plain bow, not curled |
| Saga Board Games | King Street at Talbot | Commons: J. Burridge Block 01, 2026 | 72% | Round corner with gable missing; pillars stand elsewhere |
| The Ceeps | Mill Street at Richmond | KartaView, 2017 | 72% | Front sits on the side street; low wing missing |
| City Lights | Richmond Street | KartaView, 2017 | 71% | Tree hides much of it in the photo |
| Seychelles Swimwear | Richmond Street | KartaView, 2017 | 70% | Wall over the awning far too high; photo dark; photo is of Jas Shoes, there before |
| Pawn Star | Hamilton Road | KartaView, 2017 | 70% | Photo shows its end only; ground arches differ |
| Vice Supper Club | King Street | Commons: Vice Supper Club, 2026 (evening) | 70% | Middle tower and light lines missing; name behind a tree |
| Black Walnut Bakery Cafe | Wortley Road at Craig | KartaView, 2017 | 68% | Hipped roof and corner door missing; boards look like panels |
| Cathcart Convenience | Cathcart Street at Emery | Commons: A convenience store at Emeroy St. E. and Cathcart St., 2025 | 67% | Front stands on the other of its two streets; gabled house behind it missing |
| Eyes on Richmond | Richmond Street | KartaView, 2017 | 67% | Wall too high; pointed middle of the awning and its mask missing |
| Campus Hi-Fi Diner | Richmond Street | KartaView, 2017 | 58% | Real one is a detached house with a pitched roof |

Woodfield Bean Co. and Burgers are branches of chains: the house is as in the
photo, the name is invented, so their signs score low. The Ceeps and CPR Tavern
are two names on the same building, seen in the same photo. Honey Dip, Mexican
House and Delilah's are confirmed as buildings only: their photos still show
whoever was there before. Photos of 2017 can be out of date in paint and signs.
In Byron and Hyde Park no photo found on Commons or KartaView shows a readable
sign of a shop that is in the game. Mapillary shows its pictures only to those
with an account.

## Not confirmed

These have no percentage. Where no photo was found, that means none that is free
to use on Wikimedia Commons or KartaView; Mapillary asks for an account and was not searched. Most were drawn from pictures on the pages of the
shops, of Tourism London or of the Old East Village business association, which
do not count here.

| Storefront | Street | Why |
|---|---|---|
| Coakleys | York Street | Photos of 2017 show the plaza and its name on the sign post, not the front |
| Artisan Bakery | Dundas Street (Old East) | No photo found |
| Barney's | Richmond Street | No photo found |
| Curiosities | Wortley Road | No photo found |
| First & Third | Richmond Street | Photos of 2017 show the row, not which house it is |
| Grooves | Dundas Street | No photo found |
| Hairy Barkers | Dundas Street (Old East) | Photos of 2017 show only its edge |
| J. Reed Upholstery | Dundas Street East | No photo found |
| Joe Kool's | Richmond Street | No photo found |
| K-Laba Hair & Beauty | Dundas Street (Old East) | No photo found |
| La Casa | King Street | No photo found |
| Mandala Bookshop | Central Avenue | No photo found |
| Needs Wants | Richmond Street | Photos of 2017 show the row, not which house it is |
| Recker Art | Dundas Street (Old East) | No photo found |
| Sagi of Wortley | Wortley Road | No photo found |
| Shone Pawnbroker | Dundas Street (Old East) | No photo found |
| Sidetrack | Wortley Road | No photo found |
| Sky Pawnbrokers | Dundas Street (Old East) | No photo found |
| So Inviting | Dundas Street (Old East) | No photo found |
| The Bus Stop | Dundas Street (Old East) | No photo found |
| The Wortley Roadhouse | Wortley Road | Photos of 2017 show its sign post, trees hide the front |
| Varni Supermarket | Dundas Street (Old East) | No photo found |
| The Morrissey House | Dundas Street | Good photo of 2026, but trees hide it in the game picture, so not scored |
| Winks Eatery | Richmond Street | No photo found |

## Known buildings with shops or a public front

Scored the same way. These are drawn as whole buildings, not as shop fronts,
and are not part of the average above. Their own average is 60%.

| Storefront | Street | Photo (source, year) | Match | What is still off |
|---|---|---|---:|---|
| London and Western Trusts | Richmond Street | Commons: London and Western Trusts, 2026 | 67% | Carved name and middle door missing; columns too thick |
| Sterling Place | York Street at Clarence | Commons: Sterling Place, 2026 | 65% | Brick too pale, foot too orange; twin entrance arches missing |
| Call the Office | York Street at Clarence | Commons: Call the Office 01, 2026 | 63% | Corner turret, stone foot, brick texture and round sign missing |
| Granite Block | 176 to 184 York Street | Commons: 176-184 York Street, 2026 | 61% | Arched shop doors, carriage passage, brick piers missing; plain office windows |
| Hyland Cinema | Wharncliffe Road South | Commons: Hyland Cinema in October 2025 | 56% | Marquee, entrance doors and navy middle part missing |
| Hanford's Tire | York Street at Ridout | Commons: Hanford's Tire and Service, 2026 | 54% | Garage doors, red corner and grey boards with names missing |
| Lilley's Corners | Dundas Street at Adelaide | Commons: Lilley's Corners, 2026 | 54% | Dark grey with a black roof; game shows red and grey houses |

## What costs the most

Doors, windows, boards, widths and heights now follow the photos. What is left
is ornament and shape: carved stone, dormers, stepped gables, round corners,
signs with pictures, patios. Brick and paint still look warmer than on the
photos, and the goods behind the glass are the same few kinds everywhere.
