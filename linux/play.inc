// Scripted playing for GRIDLOCK_SHOTS, included by window.inc. One line of the list is one take:
//   play name w h hour x y z yaw seconds fps script...       (lines for the buses: buses.inc, for the speedway: speedway.inc, for races among friends: rivals.inc)
// name.mp4 goes through ffmpeg, any other name becomes name0000.ppm and on, "-" draws nothing and only logs. The game always runs at 60 Hz.
//   folk seed n x z yaw step pose turn [hat hold kit sex react cheer a]  from here on n people of the wardrobe stand in a row through x, z that looks along yaw, step metres apart (below 0: one behind the other),
//   each turned by turn degrees more or less; pose 0 stands, 1 in mid stride, 2 sits, 3 runs, 4 cowers, 5 hands up, 6 lies; n 0: nobody. hat, hold, kit: see Look, Hold, KitBits; -1 as they come. sex 1: women, 0: men. react, cheer: see NpcS; a: how far they have sat down, 0..1
// In a city pack y counts from the ground at x, z, here and for pictures.
// script: words TIME:WHAT or FROM-TO:WHAT, in seconds. WHAT is keys (w+shift, f, space; a single time is a tap) or one of
//   menu=page,title,variant,saves,offer,detail,disk  sample pages in menus.inc    menuoffer=1  sample a contact request    menureport=stage  see a report or a sample reply    menuprefs  write and reload test options    checkslot=index,name  saved name or empty slot    aimrow=id,fraction  point at a button   checkmenu=page,row,value  check the last picture and its buttons (optional row and value, see menus.inc)
//   look=dx,dy  mouse, points a second        v=speed   pushes the player or his vehicle along its nose, m/s
//   put=kind,ahead,right,yaw,speed  a vehicle beside the player; speed > 0 gives it a rider; put=11,a,r,y,0,1 the army's tank    ride=kind,w  a new vehicle under the player, w: which writing a truck has, 1 to 4, 2 the movers
//   ride=10,0,name  bus with a particular destination, by its name number in the city pack
//   at=x,z,yaw  moves the player              clear=r  no other vehicles within r m; clear=r,1 leaves those that are parked
//   busstop  puts the bus he drives on a shift 24 m before its next stop, rolling; busstop=k the first in use from the k-th on
//   stall  puts him in the middle of the nearest row of a parking lot, facing in
//   sale=i,k  before the door of house i for sale; k 1: it is his, and he lives elsewhere
//   home=i,k  into house i for sale, before its k-th bed or toilet
//   mouse=buttons,wheel  mouse buttons through Held (1 left, 2 right) and wheel notches in play
//   prop=weapon,deck  clear the lineup, select a weapon and put the deck away (0), under the arm (1) or in hand (2)
//   notch=n  all weapons in his pockets, and the mouse wheel turned by n
//   legend=k  clicks the switch of BlipIcon k on the open map; legend=k,1  drags the map and lets go there
//   live=x,z,k  opens the map with the cursor there, k pixels a metre (h moves in)    lives  tells where he lives    title  back to the title    load=n  goes on from $GRIDLOCK_SAVES/n.txt, load=n,1 as if his account had sent it    quit  the last word of the save file, as on the way out    bye  takes leave of the server    rim=m,a  so far outside, at angle a, the circle round his home in which others do not see him    seen=0/1  the switch for that    burn  the last thing put is a wreck    lobby  the page of the menu    census  counts the dwellings one can move to
//   jail  arrests him    ruins  counts what is broken, once a second (give a span)
//   gaps  tells of raised roads that do not meet the next one    pairs  of two lanes that go side by side over a junction: which cross each other or come too close; and how many of the city's arrows have found their lane
//   lane  puts him in the middle of the nearest lane, facing the way it runs. lane=0,r,t offsets him r metres right and times the signals for green t seconds later.
//   dips  counts people and cars below and on top of the lids of underpasses (give a span)
//   keep=v,k,r  steers his vehicle along its lane by the keys, at v m/s, r metres to the right of its middle (give a span); keep=v,1 only steers
//   held=h  the clock goes as in life from h on, not twenty times as fast (give a span)
//   gate=x,z  counts whoever drives over the line across the road at that place, in all lanes, and tells how many an hour that is (give a span; any number of them in a line)
//   heeds  who minds the siren of his vehicle: how far off they begin to make room, how many are in his way when he gets there, who does harm by it and who does not find back (give a span)
//   weave=v,k  drives his vehicle at v m/s through the traffic, past whoever is in the way, and tells how many he passed, braked for and hit; k 1: not by the keys but drawn along, steering and braking as a good driver can, so that only the others count (give a span)
//   ramble=k  rides kind k all over the place on keys drawn by lot, 25 s at every playground, skate park, church, school, rail crossing and bridge in turn, and tells what no bicycle does: under the ground, thrown up, spinning, stuck (give a span); ramble=k,n begins at the n-th
//   course=k,v,n  rides on key presses alone, at most v m/s: k 1 round the block with n right turns, -1 with n left turns, 2 a slalom round 6 parked cars, 3 a U turn, 4 a lap of the nearest skate park (n: radius, 0 finds one); tells how far he got off the line (give a span)
//   legs  his bicycle ten times a second: speed, grade, lean, circle it rides, what the legs do (give a span)    grades  the longest straight roads that are level, and the steepest
//   vr=yaw,pitch,roll,ahead,up,right,wide  a make-believe headset, the head turned and moved so far (degrees, cm), wide points across an eye    screens=i,v  line i of Views::all() in screens.h is v, 10,1: three screens
//   manual, arcade  the driving options    garage  to where the car he owns waits
//   cop=ahead,right,speed  a patrol car    cash=n    shop=c,m  at the door of the nearest shop that sells c (a number: 102 is f, see shopping.h); shop=c,m,1 of those with known hours
//   lamps=rail,now  forty minutes of the clock of the signals online, from that hour of the trains on, at once or (now 0) drawn there gently: what all lights show every five minutes
//   apart=rail,s  as if online: the clock of the trains at that hour, and s seconds on while his own stands    sweeps  left turns that sweep() bent and that come near an oncoming path which clash does not know
//   tree=kind,ahead,speed  puts his vehicle in front of the nearest tree, 0 street, 1 young, 2 grown; -1 bus stop pole, -2 shelter, -3 corner sign, -4 signal, -5 lawn sign, -6 board fence, -7 petrol pump, -8 bike rack, -9 mailbox (on foot, beside it), -10 price of petrol, -11 plaza sign, -12 billboard on a frame, -13 on a mast, -14 a screen
//   geese=m, squirrel=m  so far before the nearest one, facing it
//   karma=k  sets it    church=m, kitchen=m  so far before the door of the nearest one    lady  puts one at the nearest crosswalk and him beside her
//   deeds  what the good deeds are doing, twice a second (give a span)
//   inroad=k,n  part k of n: drives every lane and tells of anything solid but a prop on it, or a wall of a building over it
//   walkers=r  people and metres of sidewalk, path and crossing within r metres of the player
//   sidewalks=k,n  part k of n: walks every sidewalk and path and tells what shuts or narrows it, see stroll.inc    walknet  what lies under the ways of people on foot
//   piece=n,m,yaw  m metres before the n-th piece that can be knocked down on a playground, facing it along yaw; m 0: only tells of it
//   plays  rolls round every playground on its concrete and up its slide, and tells what would stop a board
//   letters, letters=1  the shops whose name is not on the building, hidden, cut or larger than its board, see letters.inc
//   churches  walks in at every door of every church and up to the altar
//   onward  shuts whatever page is open and plays: the first time online he is asked where he wants to live
//   resume  goes on with the game saved in $GRIDLOCK_SAVES    games  the page of the saved games    game=i  plays the one in place i; game=i,1 a new one there    dump=n  all that one game could inherit from another, into $GRIDLOCK_SAVES/dumpn.txt
//   rink=1  ice on every road    stop  how far his vehicle goes from here on until it stands (give a span)    icy=n  to the n-th place near here where ice lies, facing along the road; -1 how much of the roads round here can freeze
//   suns  when the sun comes up and goes down over London through the year, and when the street lamps come on
//   part=b,l,d  of the last thing put, else of the one he sits in: part b is gone, l hangs loose (VehPart, -1 none), its door is open by d (give a span)
//   decks  whether ice keeps to the level of the road it is on, all over the city, and how long the chart of it takes
//   score=1  save the game's own title music separately as score.wav for the edit
//   sound=k  writes every take of the sound k (Sfx) into $GRIDLOCK_SAVES/soundk.f32, 44100 a second, one after the other    strokes  tells when his wipers turn (give a span, with pictures)
//   told=w,m  what the server says of the roads: dry sky, three below, wet w. m -1: an older server that does not say, 1: said while he is there already
//   dries  how long wet roads stay wet    wetlog  hour, sky, wet and ice every five seconds (give a span)
//   sky=k  the sky as in the game, k: the option Weather, k,1 without a jump; without it all is dry    air=fall,white,fog,cloud,lies,degrees,wet  this sky (wet: else as it rains)    grips  how snow holds as it begins to lie    months  what the months are like alone    rose=1  gives him the pink glasses and puts them on or off
//   escort  keeps him at the side of the lady (give a span)    ladycar=v  a car gets in her way (give a span)    real  plays in real time from here on    token  takes the key of $GRIDLOCK_TOKEN; lobby then calls the server    cut  the line breaks; cut=1 until mended
//   tour  tries every way through every house for sale
//   drives  every car at every house of the city: how many, and how many of them touch a wall or each other
//   cruise=v  takes the vehicle he sits in along the lanes at v m/s, straight on where it can (give a span)
//   spare  puts his vehicle on the nearest drive whose car is out    hour=h,d  sets the clock, d days later
//   backing=n,way,fps,seed  n parking places all over the city: his car out of them and into others, and every body he gets into without touching it, see backing.inc; backing=0  cars that stand in each other
//   parked  tells of every parked car that appears or vanishes in the picture, and in all (give a span)
//   me  the slip angle of his own car    springs  how it lies on them, and its side grip (give a span)
//   sight=1  where the gun of his tank points: how far off, how high, into which vehicle (give a span)    wreck=1  blows up the last thing put, 2 his own    refill=1  empty parking places fill again at once
//   cops  a line for every police car that moves, five times a second (give a span)
//   officer=ahead,right  one on foot who is after the player    folk  where officers and the people in hospitals are, every second (give a span)
//   junction  what every car near here waits for, every five seconds (give a span)
//   turns  from which lanes the cars within 250 m turn at lights, who stands for long, who is hit, and how lights for people on foot are kept (give a span)
//   squeeze=n  n times: he drives steadily beside a car whose lane is about to end, on Wonderland, Wellington and Oxford in turn; counts how often it touches him (give a span of 9 s for each)
//   flow  how the traffic within 250 m gets on, every ten seconds and in all (give a span)    snow  what lies under him or his wheels, five times a second (give a span)
//   aboard=k,tags  the picture is taken from the seat of somebody in traffic, he unseen above it: k -1 the nearest car, else the nearest of kind k, 100 a learner, 101 from ahead and to the right of that one, looking back; tags 1: tells where in every picture the other cars are and how fast they go (give a span)
//   speeds  what everybody within 250 m drives where nothing holds him up, once a second: which car, what the sign says, km/h, kind, street; in the end how many people were hit and how often somebody braked hard (give a span)
//   kerb=h,m  m before the nearest kerb with h m of ploughed snow on it, square to it    lawn=m  at the edge of so much open grass, facing east
//   plow=m,r  m ahead of the nearest snowplow and r to its right, looking back at it (from behind when m is below 0)
//   own=h,s  the car he sits in is his by right, h: how sound it is, 0 to 1, s: seconds it has been on fire    honest=1  how near anything shady comes to a real garage
//   up=p  looks at the police helicopter and tells about it, p: no further up than that, as with the mouse: 1.15 in a tank, .75 in a car (give a span)
//   pace  plays in real time and tells of every picture that took over 20 ms (give no other word for it)
//   ram=k,m,r,v  as soon as the crew of truck k is at a bin his vehicle comes from m behind it, r to the right, at v m/s; v 0: a shot falls; below 0: he stands there on foot and looks away; -2: he turns to it while it stands and he had not seen it (give a span)
//   day=n  n days on
//   shove=k,x,z  at the next stop of truck k one of the things stands at x, z in the frame of the truck; wedge=k  truck k can go neither on nor back (give spans)
//   world=h,d  the clock of a world with others, at hour h, d days from his own; world=-1  home again
//   heap=m,v  his vehicle m before what the nearest house has put out for collection, going at it with v m/s
//   swipe=k  beside the door of garbage truck k, see trash
//   porch=m,a,n,up,pitch  the eye stands m metres before the front of the n-th nearest house, a degrees to its right as one looks out of it, up metres above the ground, and looks at the house; tells what kind it is (give a span)
//   stoops=1  walks up to every front door within 110 m and along every drive, and tells which cannot be reached or have something solid on them
//   trash=-1  no trucks on collection days; trash=k,d,h,r,g  the next collection day where he is, g 1: one with garbage, 2: the day stays as it is; tells of truck k, 0 garbage and green bins, 1 blue boxes, and films it from d m behind, h up and r to its right (give a span)
//   odds  what the casino pays back, and what houses cost
//   lanes=r  the lanes that end within r m of him, and where each goes on
//   corner=a,b  tells where streets with these words in their names meet    shot=yaw,pitch,n,spread,side  n bullets from his eyes, in degrees off the way he faces; side: from so far to his right, back at him or what he drives    holes  how many holes there are, where, and in what (=1: forgets them)    repair=r  every car within r m as after the garage    fell=kind  the nearest prop of that kind is run over
//   exits  what becomes of the traffic where a highway leaves the map (give a span)
//   raze=r  brings down every building within r m that can fall; raze=r,w  only breaks w m out of the wall he stands at
//   chase  how close they are to him and to giving up, once a second (give a span)
//   crooks=s  sends a getaway car with a cruiser behind it past him, s seconds after the last one is over, and tells what the two run into (give a span); crooks=s,1 films them from behind
//   left=kind,ahead,right,how  leaves a vehicle standing beside him as traffic does: how 0 sound, 1 on its roof, 2 a wheel off, 3 after a chase    paint  a new colour for the one he sits in, as at the shop    strays  tells what becomes of all that was left (give a span)
//   law  counts police cars and officers (give a span)    medic  makes an ambulance of the van he drives, or on foot of the last one put, and tells where others wait
//   smooth  as pace, on a screen of 120 beats: the sharpness follows the card as in the window
//   scale=k  draws pictures with that share of the points in either direction
//   free  no story job (the first one keeps the police away); free=1 no chase of the police after others either
//   mallpeople  count the crowd and log the shift. mallbag  go to the lost bag. mallalarm  startle them
//   footrun=sprint,x,z,x,z,...  as mallrun with world coordinates
//   mallrun=sprint,x,z,x,z,...  follow points on the plan, on foot (give a span)
//   malls  routes from the food court to every store and exit on each floor
//   malllevel=1  start an interior take on the upper floor
//   bank=h  at the foot of the nearest raised road that is h m up, facing it
//   mark=x,z,r  a job marker there, as long as the word lasts (give a span)
//   online=n  signs in with $GRIDLOCK_TOKEN and goes into world n; plays in real time    say=n, type  says something    net  who is about, twice a second (give a span)
//   meet=n  waits until n games have come to this word, which each writes into the file $GRIDLOCK_MEET: then they are at the same second of their scripts
//   friends  the contacts, and the rows of their page, whenever they change (give a span)
//   y  saves a clip into $GRIDLOCK_CLIPS (without it none is made), as long as half a second opens the page CLIPS    clipset=wide,mark,seconds  how they are to be
//   slope=p,road  at the foot of grass (road 1: a street) that climbs p in a hundred, facing up it    gas  where the stations and the halls are    signs  every described building with its name on it, signs=n,m  m metres before the front of the nth
//   ramp=k,m  m before the k-th launch ramp, facing it
//   circle=v,s  drives with the wheel hard over (s: that far, below 0 to the left) at v km/h and tells how wide the circle is (give a span of 8 s)
//   paved=r  to the nearest place that is all asphalt for r m around
//   wound  shoots whoever is nearest once with his pistol, wound=1 an officer; wounds  tells every second whether that one is up again (give a span)
//   crush=m  pushes the roof over the driver in so far
//   tip=degrees,spin  drops his vehicle on its side or roof, with spin in degrees a second about its length
//   truck=garbage or truck=recycling for the Hauler, truck=tow or truck=plough for the Highbury
//   clipwait  waits for them to be done and tells how long they took    clipnow  where he is, and the tick    clipquit  ends the program as the window does, while they are being made    lend=s  tells the address of the page for the phone and keeps it open for s seconds
//   roll=v  he goes at v m/s on his board the way he faces    board  what the board does and lies on, ten times a second (give a span)
//   ads=k  as if online (1) or not (0); ads=2 tells what hangs where and what was counted, ads=3 which billboards stand in a road, in something or before a wall
//   behind=k,fx,m  the nearest front door of kind k (0 panels, 1 glass, 2 small lights, 3 storm door), something stirs behind it (fx: Burgle::Fuss, 3 the curtain, 7 the spy hole, 2 the lamp), seen from m metres (give a span)
//   press=k  a key by its place, text=me@example.test  types that, paste=...  the same in one go, click=k  the mouse on row k, k,c on its colour c, 99 on Back: for the pages of the account    account  what they say, twice a second (give a span)
//   under=off,speed,kind  puts him in a low car (or that kind) 45 m before the nearest crossing with a wagon coming and drives so that its middle is off metres past his path when he is there, on the pedal all the time; tells how it went (give a span, one per take)
//   snap  one picture at that moment and no others in this take; snap=1 draws only each tenth before it, for computers without a graphics card; several make name_0.ppm, name_1.ppm    eye=x,y,z,yaw,pitch  the picture is taken from there, y above the ground, traffic takes it for his eyes (give a span)    lens=f  how wide, 1 is usual, less is closer (give a span)
//   train=x,z,m,s,k  the clock goes on to when the next train (k: of kind k - 1 only) is m past x, z in s seconds from now
//   siren  the last car put, or patrol car, turns it on
//   sport=k,s  the games of sports.h by themselves, faster than real: 0 twenty minutes of shinny for each rung of the ladder, 1 a hundred shots of every basketball player, 2 rallies of every tennis player against a
//     ball machine; 3 puts him where game s is asked for; 4 what is going on, once a second (give a span); 5 the toboggan hill, with him near it; 6 a machine has the keys while he plays (s 1); 7 he stands on rung s of every ladder
//   hide  he himself is not in the picture, from then on
//   stand=x,z,up  the picture is taken from that place, so high over the ground, and follows him (give a span)
//   from=ahead,right,up,height  the picture is taken from there, looking at him (give a span, height optional)
//   stick=right,forward, wheel=turn,seconds  a stick or a steering wheel instead of the keys, -1 to 1; seconds: from side to side in that time. pedals=gas,brake,clutch,handbrake  with either (give spans)
//   padtest  with a span, feeds btn, pull and pad straight to the button mapping, without a kernel device
//   plug=1  plugs in a virtual pad, through the kernel where /dev/uinput lets us; 2 one of Sony's, 3 one of Nintendo's, 4 a scripted pad without a device, 0 pulls it out. pad=lx,ly,rx,ry  its sticks, pull=left,right  its triggers, btn=a+rb  its buttons: a b x y lb rb view menu l3 r3 up down left right (give spans)
//   hints  what the pad is taken to be doing and the line of advice on the screen (give a span)
//   beam=x,z,k  as a click on the map there after Shift+T, see beam.h; k 1: on the gas station nearest to it, with a fifth of a tank    tap  a click of the mouse where it is on the map    beamno  every reason why not, by turns
//   beamrun=n,seed,k  n random places of the whole map, k 0 on foot, else in a car, on a bike, in a truck by turns: where he ends and whether he gets away from there
//   station  to the nearest gas station    hours=m  what is known of the shops within m, and whether they are open
//   work=k  to the k-th place that gives work, -1 looks at them all    clock  time, date and what the save says of them; clock=n writes it to clockn.txt    kill  him    leave  goes out of the shared world; leave=1 the line breaks
//   bank=k,m  m before the door of the k-th bank of bank.h, bank=-1 finds all there are in the pack, in the form of that list    bankset=s,f,r  what is in savings and fund, and seconds of rest    turn=d  the computer's clock, d days on from the real one    nights=h  passes h hours four times a second, as if he slept (give a span)    banklog=s  every s seconds (give a span)
//   trace  where he is and what the car does, every bit of it, sixty times a second: two builds that drive alike write the same (give a span)
//   rain=k,w  (w: how wet it is, else as it rains)  heat=stars  hp=k  fuel=share (of what he sits in or the last thing put)  log (every tenth of a second; the player and the last thing put)
//   stroll=v,side,ahead,up  the people of folk walk at v m/s and the camera goes with them, that far to their right and ahead; tells how far a planted foot slides (give a span)
//   lineup=cast,0,2,409,-16,0,1,1,0,0  put a cast, folk, duty or wear line in a take, with commas for spaces
//   model=i,values  dress person i in the lineup from a Person row, or a single cast number. Use -1 for the player.
//   loadout=i,hold,bag,seed  give a model a phone (1) or coffee (2) and a bag (1 to 4)
//   outfit=i,top,legs,pattern,hat  try a cut on the model, -1 keeps a field
//   haircut=i,style,colour  try a hair mesh and an index in Person::hairs on the model
//   platter=dish  put a food court tray in the player's hands for the picture
//   gesture=i,number  try a HandPose on both hands of person i, -1 to release
//   closeup=i,joint,ahead,right,up,height,offset  follow joint of person i, -1 for player. Height in metres at the subject, offset up from the joint.
//   rocket=first,step,actor,columns,offset  after lineup, count from zero. 1..3 pick a rig, 4 cycle from offset, 0 keep ours. Optional columns fold a row into a crowd at one speed.
//   stroll also takes a fifth number for target height, sixth for vertical field of view in degrees, seventh for acceleration in m/s squared
//   acting=degreesPerSecond,talk,seat  after stroll, turn and speak using street poses. Seat 1 sits down, -1 stands up, 2 stays seated.
//   action=k,start,rate  span for a lineup: 1 stand, 2 talk, 3 sit, 4 turn left, 5 run, 6 sprint. Start in seconds.
//   plain=1  leave off the HUD for this take. 0:plain=2 also samples twice in either direction as with clean 2.
//   shopword=a,b  for filming only, use sign b in place of a (city name numbers). Applies to the whole shots file before the world is built.
//                 For lettering on a building with no name number, a can be the word itself in capitals.
//   roll_=1  start recording here after a second for exposure. Leave off radio, car plates and collectibles. Start listen at this time too.
//   mic=1  listen from the film camera, useful when following a subject far from the player.
//   dolly=x,y,z,yaw,pitch,fov  one point on a smooth camera path. Height above land, angles in degrees, vertical field of view in radians.
//   track=up,lag,who,right,ahead  aim the dolly this far from the subject. Lag in seconds. With mount or boom only right and ahead apply.
//   mount=ahead,right,up,fov,aimHeight,lag,who  move with the subject, lag softens turns. Use boom for a series of points like dolly.
//   who: 0 player, -1 player without jumps, 1 last put, 2 tow truck, 3 lead goose, 100 + place at the speedway, 200 nearest plough, 200 + kind nearest of its kind.
//   street=r  clear traffic but keep the tow truck and its load and parked cars. feature=seconds,hour starts ovalshow before filming.
//   motion=0  use the old walk for this take
//   skin=0    pose the moving meshes on the CPU for comparison
//   fit  puts every top over everything for the legs and tells where it shows through; the line "wear legs build tall fem x z yaw step walk turn" shows the nine tops side by side
//   through  how many people stand in each other (give a span)
//   folk=radius  also show the appearance of pedestrians within that many metres of the camera
//   weigh  corners, triangles and time that one person costs at every level of detail
//   armed=n  n officers with a weapon in the hand stand in a row six metres ahead of him, their backs to him
//   floor=v  whoever walks nearest is hit as by a car at v m/s, seen from the side
//   personcheck  round-trip the character through saves, guest looks and clip tapes in memory
//   person=n  the n-th surprise is his character (0: tells who he is)    page  opens the page CHARACTER from the game
//   guests=n,first  n other players made up on the spot, in a row on either side of him, each read as from the line (give a span). guests=n,first,1 puts a released character beside them
//   inbox=k  offline text (1), thread (2), clear the sample contacts (0)    phonecheck=s  hand pose in the recording s seconds ago
//   handset=seed  put away the phone and start a new sequence of offers (takes in a list share one game)
//   storycall=key  play the call of the next chapter    phonecheck=s,1  also time drawing, 2 also round trip a clip tape
//   findcheck=1  start fresh for a stunt, findcheck alone tells what Squirrel saw
//   pocket=s,1  try a small tape of the last s seconds. With 1 try damaged copies too. With 2 time 100 cuts.
//   stuntcheck=s,1  weigh s seconds of replay, with 1 also show the run ten times a second
//   sq=9  preview the vertical film during a replay at 9:16
//   sq=7,n  loopback only. 1 anonymous, 2 named, 3 post, 4 mine, 5 watch, 6 day, 7 take back, 8 off
//   sq=0  Squirrel page and row, 1 open, 2,n n days ago, 3 reload, 4,n fill n dates, 5 check files and London midnights, 6 log replay framing, 7 loopback contest, 8 check replies, 9 portrait
//   navup navdown navleft navright touch back  phone arrows and mouse buttons    busseat=1  seat him on a passing bus    buspole=code  stand at a stop
//   gigstars=n  set the saved rating before opening the phone
//   mail=-1  fresh London contacts and stories    mail=0  advance the wait for a text    mail=1  log the inbox, job and pay
//   gig=as,how  goes online as 1 driver, 2 courier and lets the next offer come at once; how 1: with an order of two, 2: with a rating of 3    gigtwin=1  a second order to the one on offer    gigto=m,k  his vehicle m metres before the stop of the job on its lane, k 1: on foot before its door
//   gigrun=v,k  takes his vehicle to the stop of the job (of the phone, a cab or a bus) at v m/s; k 1: with the keys, as a person would (give a span)    giglog=s  what the job is doing, every s seconds (give a span)
//   gigtry=n  n offers all over the city, by car: is there a way, can one stand there, is the door open to the street    gigrow=h,slot  40 offers at h o'clock from one slot (0, 1 or 2), by kind and pay
//   bench, bench=hz  measures the span it is given, without or with an end to how many pictures a second; bench=hz,1 keeps the last picture beside the saves, bench=hz,0,1 lets sharpness and beat follow the card as the window does (2: with the setting SHARP): frame times as the window would have them, passes on the card, parts of the processor, hitches; see bench.inc and tools/tour.py
//   rig=bend  hangs a trailer behind the tractor he sits in, or with rig=bend,1 the last one put; rig=0,2: he sits in the nearest of traffic; rig=m,3: a passer-by m behind his trailer; rig=0,4: would those of traffic move over into him; rigs=1 counts tractors with trailers and tells how they stand (0: the sums only)
//   slide=t  the sliding door of the minivan he sits in opens and closes, t: as in Vehicle::slid
//   kinds  triangles of every kind of vehicle at each distance, and its size; how many of each stand and set out
//   deck=k  the skateboard is put away (0) or taken along (1)
//   figures=k  the stats page, k 0 London or 1 records, second number 1 for sample figures
//   things=t,k  opens the page GEAR, t 0 things, 1 cards, 2 stamps, at place k    gear=k,on  gives him thing k of gear.h, on or in the pocket; -1: at home
//   wagon=m,x,v  m metres to the right of the nearest car of a train, x along it, running at v m/s    rail=1  how he rides, twice a second (give a span)
//   book=n  n stamps in the book, -1 logs the book and save check, -2 walks up to the last line, -3 loads a game before stamps, -4 reloads it, -5 clears old talk and notices, -6 checks the older and online formats, -7 times the checks here
//   first=k  sets up for stamp k (number in the save). No stamp until it happens in play. first=1,m rides the 2 for m minutes.
//   feel=1  speed, breath, health, ice, the nearest car and what else gear changes, twice a second (give a span)
//   spans=1  what hangs low over the tracks, by line and metre    railwalk=r  what stands across them within r m    railride=kind,across,v,back  on the nearest track, along it or across, at v m/s
//   sprayin=kind,army  in the spray shop with it    sprayout=m  before it, and what colour it has
//   newest=k,on  a part of parts.h on or off, by its place there
//   swim=1  into the nearest water    bridge=n,side,k  into the water before the n-th bridge of a street, facing it, side 1 from the other bank, k 1 with an officer on the bridge; -1 swims under every bridge both ways    swims  where he is, once a second (give a span)
//   knees=1  sudden changes of speed at every phase of a walk
//   streets=1  compare signs, landings, bars and lanes throughout the city    streets=2  driveways    streets=3  traffic at stops and in red lanes (give a span)    streets=4  lanes.txt for tools/city_lane_check.py
//   streets=6  lines.txt for tools/city_line_check.py    flow=2  also measure standing queues
//   streets=5  shops selling cars, stall rows and parked vehicles in lots.txt    stocktest=1, then 2, then 3  test stolen and wrecked dealer cars
//   border=d,n,p  d m past the border on the n-th wide road that goes out, looking out; p=1: with a pin back in the city
//   ace=1  plays the games of the fair well (give a span)
//   arm=k  he finds a bat (3), pistol (4), submachine gun (5), see PickKind
//   booth=k  before stall k of the fair (kit_fair.inc)
//   hand=k  he gets it as from a shop or a tin, room or no room    bed  before the door he sleeps behind
//   cards=k,m  he stands m before the tin of card k; cards=n  he has the first n; cards=-1  where every tin lies
//   story=m  job m of the story begins where he stands
//   without=k  leaves parts out from then on, k: the sum of Cost::Off    glide=x,z,up,v  takes his vehicle in a straight line to x, z at v m/s, there up m above the ground (give a span)    textures  what lies on the card
//   halls, blaze, firecall, fireto, hose, fireplay, echo, firelog  fires and the pumper, see fire.inc
//   drivejob, yards  the same jobs from the seat, by the keys, see pilot.inc
//   trackside, trainlog  a place beside a railway line, and how the train there does, see army.inc
//   army, armylog, duel  the army and how a fight with it goes, see army.inc
//   range  how many rounds police take, see army.inc    view=k,a,p  camera k, as with C, looks a degrees to the right of his nose and p up (give a span)
//   burgle, burglar, burglog, watchman  break-ins and the night watch, see burgle.inc
//   docks, tradeto, riglane, backup, towto, towhook, towside, towman, towdrop, towgap, sweepall, binrun, tradeset, tradepick, tradelog, tradehurt  the work of trades.h, see trades.inc
//   rider  what is heard as if he sat in the last thing put, a bus
//   voice=k,x  one sound now: 0 somebody mows (x: dBA here), 1 the nearest church rings x times, 2 that share of the newer cars is electric, 3 that share of the cars has the radio on for the whole street, 4 he turns to the station heard last, 7 real lines of station x in real time, and what is open when, 8 real lines from here on (with the word real), 9 the option music on or off, 100 + a Run (over a span) or 200 + an Sfx eight metres ahead
//   aside=m,k  to the nearest place m metres off the asphalt of a road (k 1: a highway; 2: a main road; 3: on dry land that far from water), facing it
//   listen=name,parts  what is heard in that span as a WAV file beside the saves, parts > 0: that many parts of the sound each alone as well, see listen.inc (give a span)
//   date=y,m,d,h  that day, at that hour (0: the same)    heaven=k,m  k: 1 a satellite, 2 meteors, 4 northern lights, whatever the night; m: the faintest magnitude he sees    stands  how dark it is for the eye, stands=1 and where sun, moon and planets are (give a span)
//   tales=-1  checks every story    tale=key,n  before the person of chapter n    talenote=key,note,value    talelog=1  what the chapter does, every second (give a span)    taleshops=a  every door that sells that    talelot=x,z,r  the nearest open lot    taleplay=k  goes through whatever chapter by itself: E, jumps to the goals, takes option k (give a span)    talecars=kind  every car of that kind about    talebook=1  which stories are on    talewait=key  the days until its next chapter go by    taledent=.3  dents his car, or the nearest    talego=1  to where the step wants him: see llm-wiki/stories.md
//   ledges=r  the low walls within r m
//   alight=s  the nearest tank or LAV burns, for s seconds more    climbing=1  how far he is with getting into it or out
//   deckfence=1  every yard fence of the map that would stick out of a bridge or its ramp
//   tallwall=m,kind,side  the tank (or that kind) m metres from the nearest noise wall, facing it    tallshot  a shell on that panel    talllog  what became of it (give a span)
//   mallrail=k,v,a  beside the longest railing on this floor of the mall, k 1 on the board along it at v m/s and a degrees towards it, 0 on foot facing it
//   linewalk=1  check the supports of all the city after settling, including across tile boundaries
//   linecheck=r  count cables and look for missing supports within r metres of the player
//   pole=r,v  the nearest pole within r m is knocked over at v m/s; v 0 tells where they stand
//   lay=x,z,w,h  prints what lies on the ground there    outage=x,z,r,1  no lamp and no window burns there    kevin=ahead,right,pose,speed,turn  the dog of src/tale_oak.h: see oak.inc    oakrooms=1  the rooms of her house    oakstate=1  what of the story is about    oakplay=options,far,rash  goes through a chapter by the keys (give a span)
static bool rivalLine(const char *l);  // rivals.inc, at the end
// Without a headset there is a make-believe one, see the word vr. In a picture more than two and a half times as wide as it is high both eyes and the sheet of writing stand side by side.
static void seen(const View &v, float dt, int w, int h, float points) {
  if (!views.vr || trouble.want) return game.draw(v, dt, 0, w, h, points);
  if (visor.begin(now())) game.headset(v, dt, w, h);
  else visor.set.show(false, false, {}, quat(), {}, false), game.draw(v, dt, 0, w, h, points);
  if (!visor.set.fake) return platSwap();
  if (w < h * 5 / 2) return;
  Pane::wipe(0, 0, 0, w, h, 1);
  for (int i = 0; i < 3; i++) visor.pane.lay(visor.set.picture(i), 0, w * i / 3, 0, w / 3 - 2, h, false);
}
#include "bench.inc"
#include "listen.inc"
#include "buses.inc"
#include "speedway.inc"
#include "letters.inc"
static vec3 gTallAt;  // see tallwall
struct Take {
  static inline int woundOf = -1;
  static inline int clean = 0;  // from the line "clean k": nothing written over the picture; k: so many times the points in either direction, averaged down
  // Nothing of the picture is given up because the card is slow or somebody else has it: lamps lost their glow and the river its reflections in the middle of a film. bench and smooth set their own.
  static void full() { R.sharpness(1), R.lite = false, R.budget = 1e6f, R.calm = 0; }
  static void picture(const View &v, float dt, int w, int h, float points, bool over = false, bool last = true) {  // last: false while the eye still gets used to the light, one point is enough for that
    const int k = last ? clean : 1;
    if (clean && !over) beacons.list.clear(), game.scene(v, dt, 0, w * k, h * k, points);
    else seen(v, dt, w, h, points);
  }
  static void save(const char *name, int w, int h, bool over = false) {
    const int k = clean && !over ? clean : 1;
    std::vector<uint8_t> px((size_t)w * h * 3 * k * k), row((size_t)w * 3);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w * k, h * k, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    FILE *o = fopen(name, "wb");
    if (!o) return;
    fprintf(o, "P6 %d %d 255\n", w, h);
    for (int r = h - 1; r >= 0; r--) {
      for (int x = 0; x < w; x++)
        for (int c = 0; c < 3; c++) {
          int n = 0;
          for (int j = 0; j < k; j++)
            for (int i = 0; i < k; i++) n += px[((size_t)(r * k + j) * w * k + x * k + i) * 3 + c];
          row[x * 3 + c] = (uint8_t)((n + k * k / 2) / (k * k));
        }
      fwrite(row.data(), 1, row.size(), o);
    }
    fclose(o);
  }
  float points = 1;
  struct Cue {
    float a, b;
    bool span, done;
    std::string what;
    std::vector<int> keys;
    float n[7];
    std::string text;
  };
  std::vector<Cue> cue;
  int put = -1, tree = -1;
  inline static PlatPad hold;  // the virtual pad as the script holds it now. Stays plugged in from one take to the next
  inline static bool plugged = false, padded = false, rimmed = false;  // padded: there has been one
  inline static float rfreeV = 0;
  inline static PlatRim rhold;  // the same for a virtual wheel: rplug=1, rim=turn,seconds, rped=gas,brake,clutch, rbtn=index,index, rset=number,value, rlog=pictures
  static uint32_t buttons(const std::string &s) {
    static const char *N[PB_N] = {"a", "b", "x", "y", "lb", "rb", "lt", "rt", "view", "menu", "l3", "r3", "up", "down", "left", "right"};
    uint32_t o = 0;
    for (size_t i = 0, j; i <= s.size(); i = j + 1) {
      j = std::min(s.find('+', i), s.size());
      for (int b = 0; b < PB_N; b++)
        if (s.substr(i, j - i) == N[b]) o |= 1u << b;
    }
    return o;
  }
  static int key(const std::string &s) {
    static const std::pair<const char *, int> k[] = {
        {"navup", K_NAVU}, {"navdown", K_NAVD}, {"navleft", K_NAVL}, {"navright", K_NAVR}, {"touch", K_TOUCH}, {"back", K_BACK},
        {"w", K_UP},   {"s", K_DOWN},  {"a", K_LEFT}, {"d", K_RIGHT},     {"space", K_OLLIE}, {"j", K_KICK}, {"k", K_HEEL}, {"l", K_SHOVE},
        {"u", K_TRE},  {"i", K_HARD},  {"o", K_IMP},  {"n", K_INDY},      {"m", K_METHOD},    {"z", K_REPLAY}, {"c", K_CAM}, {"r", K_RESET},
        {"f", K_ENTER}, {"g", K_BOARD}, {"h", K_HORN}, {"e", K_ACT},      {"q", K_Q},         {"x", K_X},    {"v", K_V},    {"t", K_T},
        {"1", K_1},    {"2", K_2},     {"3", K_3},    {"4", K_4},         {"5", K_5},         {"ok", K_OK},  {"shift", K_MANUAL},
        {"fire", K_FIRE}, {"aim", K_AIM}, {"esc", K_PAUSE}, {"tab", K_HELP}, {"y", K_CLIP}, {"0", K_WRONG}, {"b", K_MUSIC}};
    for (auto &q : k)
      if (s == q.first) return q.second;
    return -1;
  }
  void parse(char *s) {
    for (char *w = strtok(s, " \t\r\n"); w; w = strtok(nullptr, " \t\r\n")) {
      Cue c = {};
      char *e;
      c.a = c.b = strtof(w, &e);
      if ((c.span = *e == '-')) c.b = strtof(e + 1, &e);
      if (*e != ':') {
        fprintf(stderr, "play: cannot read %s\n", w);
        continue;
      }
      c.what = e + 1;
      if (const size_t q = c.what.find('='); q != std::string::npos) {
        sscanf(c.what.c_str() + q + 1, "%f,%f,%f,%f,%f,%f,%f", c.n, c.n + 1, c.n + 2, c.n + 3, c.n + 4, c.n + 5, c.n + 6);
        c.text = c.what.substr(q + 1);
        c.what.resize(q);
      } else if (c.what != "behind" && c.what != "findcheck" && c.what != "sq" && c.what != "padtest" && c.what != "mallbag" && c.what != "mallpeople" && c.what != "mallalarm" && c.what != "malls" && c.what != "walknet" && c.what != "watchman" && c.what != "heeds" && c.what != "kinds" && c.what != "through" && c.what != "riglane" && c.what != "towhook" && c.what != "towgap" && c.what != "towdrop" && c.what != "binrun" && c.what != "docks" && c.what != "calls" && c.what != "yards" && c.what != "beamno" && c.what != "tap" && c.what != "kerbs" && c.what != "wound" && c.what != "wounds" && c.what != "weigh" && c.what != "suns" && c.what != "stands" && c.what != "bench" && c.what != "textures" && c.what != "dries" && c.what != "strokes" && c.what != "decks" && c.what != "wetlog" && c.what != "stop" && c.what != "log" && c.what != "speeds" && c.what != "page" && c.what != "snap" && c.what != "hide" && c.what != "siren" && c.what != "rails" && c.what != "clipwait" && c.what != "clipnow" && c.what != "clipquit" && c.what != "dips" && c.what != "drives" && c.what != "spare" && c.what != "parked" && c.what != "unreal" && c.what != "account" && c.what != "friends" && c.what != "board" && c.what != "pace" && c.what != "law" && c.what != "chase" && c.what != "exits" && c.what != "medic" && c.what != "smooth" && c.what != "junction" && c.what != "flow" && c.what != "turns" && c.what != "snow" && c.what != "up" && c.what != "cops" && c.what != "folk" && c.what != "me" && c.what != "springs" && c.what != "free" && c.what != "tour" && c.what != "resume" && c.what != "token" && c.what != "real" && c.what != "months" && c.what != "grips" && c.what != "rose" && c.what != "escort" && c.what != "ladycar" && c.what != "personcheck" && c.what != "cut" && c.what != "games" && c.what != "mended" && c.what != "lives" && c.what != "title" && c.what != "bye" && c.what != "burn" && c.what != "gas" && c.what != "signs" && c.what != "lobby" && c.what != "census" && c.what != "churches" && c.what != "lady" && c.what != "deeds" && c.what != "lane" && c.what != "stall" && c.what != "busstop" && c.what != "garage" && c.what != "manual" && c.what != "legs" && c.what != "grades" && c.what != "arcade" && c.what != "net" && c.what != "type" && c.what != "gaps" && c.what != "jail" && c.what != "mend" && c.what != "ruins" && c.what != "paint" && c.what != "strays" && c.what != "trace" && c.what != "station" && c.what != "hints" && c.what != "quit" && c.what != "fit" && c.what != "shaken" && c.what != "holes" && c.what != "swims")
        for (size_t i = 0, j; i <= c.what.size(); i = j + 1) {
          j = std::min(c.what.find('+', i), c.what.size());
          const int k = key(c.what.substr(i, j - i));
          if (k < 0) fprintf(stderr, "play: no key in %s\n", w);
          else c.keys.push_back(k);
        }
      if (!c.span && (!c.keys.empty() || c.what == "btn" || c.what == "pull" || c.what == "pad")) c.b = c.a + .1f;
      cue.push_back(c);
    }
  }
  std::string wire0;
  Listen heard;
  double tellMs = 0;
  bool real = false;
  // Everything one game could inherit from another: its save, and what no save holds.
  void dump(int k) {
    std::string o = Saves::text(saves.take());
    const auto say = [&](const char *n, const std::string &v) { o += fmt("%s %s\n", n, v.c_str()); };
    const auto slot = [](Missions::Slot q) { return q.i >= 0 && cars.v[q.i].on && cars.v[q.i].gen == q.gen ? fmt("%s at %.1f %.1f", cars.v[q.i].name(), cars.v[q.i].p.x, cars.v[q.i].p.z) : std::string("-"); };
    say("_away", fmt("%d on %d ours %d slot %d live %d mode %d page %d", saves.away, saves.on, saves.ours, saves.slot, gEnv.live, (int)game.mode, (int)front.page));
    say("_he", fmt("mode %d at %.2f %.2f %.2f yaw %.2f hp %.3f stamina %.2f heat %.2f dead %d%d", (int)hero.mode, hero.p.x, hero.p.y, hero.p.z, wrapPi(hero.yaw), hero.hp, hero.stamina, hero.heat, hero.dead, hero.busted));
    say("_ride", hero.veh < 0 ? "-" : fmt("%s at %.1f %.1f fuel %.3f health %.3f speed %.1f engine %d colour %.2f", cars.v[hero.veh].name(), cars.v[hero.veh].p.x, cars.v[hero.veh].p.z, cars.v[hero.veh].fuel, cars.v[hero.veh].health, len(cars.v[hero.veh].v), cars.v[hero.veh].engine, cars.v[hero.veh].col.x));
    say("_env", fmt("%.3f day %d rain %.2f wet %.2f fog %.2f slept %.1f", gEnv.hour, gEnv.day, gEnv.rain, gEnv.wet, gEnv.fog, gEnv.slept));
    say("_sky", fmt("white %.2f cloud %.2f snow %.2f temp %.1f season %d rose %d glasses %d", gEnv.white, gEnv.cloud, gEnv.snow, gEnv.temp, gEnv.season, gear.on(Gear::ROSE), player.look.glasses));
    const Missions &M = missions;
    say("_jobs", fmt("cur %d st %d story %d failed %d calls %d shift %ld streak %d level %d nurse %d %.2f told %x pitched %d giftGone %d garage %d %06x bought_ %zu bell %.1f where [%s] bus %d", M.cur, M.st, M.story, M.failed, M.calls, M.shift, M.streak, M.level, M.nurseV, M.nurseHp, M.told, M.pitched, M.giftGone, M.garage, M.garageCol, M.bought_.size(), M.bell, M.where.c_str(), M.bus.line));
    say("_gigs", fmt("as %d jobs %zu offers %zu aboard %d clock %.0f stars %.2f soft hp %.2f errand %d", gigs.as, gigs.job.size(), gigs.offer.size(), gigs.aboard, gigs.clock, gigs.stars, gigs.hp, gigs.errand));
    for (auto &j : gigs.job) say("_order", fmt("%s, %s, %s to %s, $%ld heat %.3f shape %.3f done %d", j.who.c_str(), j.what.c_str(), j.from.name.c_str(), j.to.name.c_str(), j.pay, j.heat, j.shape, j.done));
    say("_gigcar", slot(gigs.ride) + ", " + slot(gigs.last) + ", " + slot(gigs.hpOf));
    say("_places", fmt("tapes %d jumps %d spent %ld earned %ld sprayed %u rented %d rage %d dip %d coins %zu dipDo %d", places.tapes, places.jumps, places.spent, places.earned, places.sprayed, places.rented, places.rage, places.dipT >= 0, places.coins.size(), (bool)places.dipDo));
    say("_home", fmt("home %d renting %d %s safe %.1f %.1f ride %.1f %.1f rings %zu old %zu back %ld idle %d astray %d", estate.home, estate.renting, estate.renting ? estate.rent.street.c_str() : "", SAFE.p.x, SAFE.p.z, AT_RIDE.x, AT_RIDE.z, estate.rings.size(), estate.old.size(), estate.back, estate.idle.kind, estate.astray));
    int his = 0, bent = 0;
    for (auto &c : cars.v) his += c.on && (c.his || c.stolen), bent += c.on && c.wrecked;
    say("_street", fmt("his %d wrecked %d ruins %zu fares %d leaks %zu", his, bent, gWrecks.hurt().size(), (int)std::count_if(gFares.begin(), gFares.end(), [](const Fare &f) { return f.t1 > gTime; }), gLeaks.size()));
    say("_karma", fmt("step %d rest %.1f lady %d church %d bridge %d", karma.step_, karma.restT[0] + karma.restT[1] + karma.restT[2] + karma.restT[3], deeds.ladySt, deeds.prayed, lowBridge.caught));
    say("_casino", fmt("%d %d down %ld night %ld garage %d", casino.at, casino.phase, casino.down, casino.night, garages.at));
    say("_worn", fmt("%08x", print(player.look)));
    say("_dash", fmt("goal %d task [%s] timer %.0f big %zu line %zu", gDash.goalOn, gDash.task.c_str(), gDash.timer, gDash.big.size(), gDash.line.size()));
    say("_tally", fmt("was %ld", front.tally.cashWas - hero.cash));
    say("_sk8", fmt("st %d recent %zu", (int)sk8.st, sk8.recent.size()));
    if (FILE *f = fopen((saves.dir + fmt("/dump%d.txt", k)).c_str(), "w")) fputs(o.c_str(), f), fclose(f);
    fprintf(stderr, "dump %d: slot %d away %d page %d mode %d ask %d phase %d sid %s | %s | %s\n", k, saves.slot, saves.away, (int)front.page, (int)game.mode, front.ask, (int)net.phase, net.sid.c_str(), net.note.c_str(), gamesPage.note.c_str());
  }
  struct Under {
    vec3 x, f;  // where his path meets the track; the way he goes
    float sx, far_, u = 99, high = -9, was = 0;  // u: from the middle of the wagon when he was there
    int line = -1, car = -1;
    long cash = 0;
    bool go = false, seen = false, told = false, hit = false;
    float in = 0, most = 0;  // seconds on end within the outline of the train
  } ud;
  bool under(const Cue &c, float t) {  // true: he steps on it
    const float off = c.n[0], sp = c.n[1];
    if (!c.done) {
      ud = Under();
      trains.table(gEnv.railHour());  // the take may just have set the clock
      const Trains::Cross *o = nullptr;
      for (auto &q : trains.cross)
        if (!q.on.empty() && (!o || Trains::gap(q.p, hero.p) < Trains::gap(o->p, hero.p))) o = &q;
      if (!o) return false;
      const float w = dot(flat(hero.p - o->p), o->f) > 0 ? -1.f : 1.f;
      ud.f = o->f * w, ud.line = o->on[0].first;
      for (auto &q : o->on)
        for (int i = 0; i < trains.runs; i++)
          if (const auto &r = trains.run[i]; r.line == q.first && r.head > q.second - 400 && r.tail() < q.second) ud.line = q.first;
      const vec3 rt{-ud.f.z, 0, ud.f.x}, a = o->p + rt * std::min(o->hw * .5f, 3.f);
      const Trains::Line &l = trains.line[ud.line];
      float bd = 1e9f;
      for (float s = 0; s < l.len(); s += .1f)
        if (const vec3 p = trains.on(l, s); Trains::gap(p, a) < 30)
          if (const float d = fabsf(dot(flat(p - a), rt)); d < bd) bd = d, ud.sx = s, ud.x = p;
      ud.far_ = 45;
      const vec3 p = ud.x - ud.f * ud.far_;
      ud.car = cars.spawn(c.n[2] > 0 ? (int)c.n[2] : (int)VK_SPORT, onLand({p.x, gTown.lift(p.x, p.z) + 1, p.z}), atan2f(ud.f.z, ud.f.x), VM_PARKED);
      if (ud.car < 0) return false;
      player.enter(ud.car);
      mcam.yaw = cam.yaw = atan2f(ud.f.z, ud.f.x);
      trains.paid = -1, ud.cash = hero.cash;
      fprintf(stderr, "under: his path meets line %d at %.1f %.1f, going %.0f degrees\n", ud.line, ud.x.x, ud.x.z, atan2f(ud.f.z, ud.f.x) * 57.3f);
    }
    if (ud.car < 0 || !cars.v[ud.car].on) return false;
    Vehicle &v = cars.v[ud.car];
    const float d = dot(flat(ud.x - v.p), ud.f);
    const Trains::Train *b = nullptr;
    for (int i = 0; i < trains.runs; i++)
      if (trains.run[i].line == ud.line && (!b || fabsf(trains.run[i].mid(trains.run[i].n() / 2) - ud.sx) < fabsf(b->mid(b->n() / 2) - ud.sx))) b = &trains.run[i];
    if (!b) return false;
    if (!ud.go && t > c.a + 1.5f)
      for (int j = b->locos + 1; j < b->n(); j++)
        if (const float e = ud.sx + off - (b->mid(j) + b->v * d / sp); e >= 0 && e < b->v / 60) ud.go = true;
    if (!ud.go) return false;
    if (v.health < .9f || (d < 7 && len(v.v) < sp * .6f)) ud.hit = true;  // he lifts his foot
    if (d > 7 && !ud.hit) nudge(ud.car, sp);
    const vec3 g = trains.on(trains.line[ud.line], ud.sx + 1) - trains.on(trains.line[ud.line], ud.sx - 1), k = norm(vec3{-g.z, 0, g.x});  // the rails are straight at a crossing
    ud.in = fabsf(dot(v.p - ud.x, k)) < 2.2f ? ud.in + 1 / 60.f : 0, ud.most = std::max(ud.most, ud.in);
    const vec3 n = ud.f;
    if (fabsf(d) < 4) {
      const float s = ud.sx, m = b->mid(Trains::nearest(*b, s));
      ud.high = std::max(ud.high, Trains::top(v) - trains.on(trains.line[ud.line], s).y - Trains::FLOOR);
      if (!ud.seen && d <= 0) ud.seen = true, ud.u = m - s, ud.was = dot(v.v, n), fprintf(stderr, "under: there at t %.2f, wagon %.2f, v %.1f\n", t, ud.u, ud.was);
    }
    if (!ud.told && t > c.b - .1f) {
      ud.told = true;
      fprintf(stderr, "under RESULT off %.1f speed %.0f train %.1f %s: wagon %.2f v there %.1f, roof over floor %.3f, ends %.1f m past, off path %.1f, on the rails for %.2f s, v %.1f, in his car %d, health %.2f, hp %.2f, broken %x, paid %ld\n", off, sp, b->v, v.s().name, ud.u, ud.was,
              ud.high, -d, dot(flat(v.p - ud.x), vec3{-n.z, 0, n.x}), ud.most, len(v.v), hero.veh == ud.car, v.health, hero.hp, v.broken, hero.cash - ud.cash);
    }
    return !ud.hit;
  }
  static void tryGigs(int want) {
    int got = 0, noStand = 0, noDoor = 0, shut = 0, hop = 0, calls = 0;
    double most = 0, all = 0, slowPick = 0;
    Rng q{77};
    std::map<int, int> kinds;
    const int as0 = gigs.as;
    while (got < want && calls < 200000) {
      const Lane &l = gMap.lane[q.i((int)gMap.lane.size())];
      if (l.link || l.len < 40 || l.spd > 22) continue;
      gEnv.hour = q.r(0, 24), gigs.as = 1 + got % 2;
      const vec3 at = l.p[l.p.size() / 2];
      if (hero.veh >= 0) cars.v[hero.veh].p = at + vec3{0, .3f, 0};
      hero.p = at, gigs.find = Gigs::Find();
      bool ok = false;
      for (int k = 0; k < 3000 && !ok; k++, calls++) {
        const double t0 = now();
        const int step = gigs.find.step;
        ok = gigs.seek();
        const double dt = now() - t0;
        if (gigs.job_.valid()) gigs.job_.wait();
        all += dt, (step < 2 ? slowPick : most) = std::max(step < 2 ? slowPick : most, dt);
      }
      if (!ok) {
        fprintf(stderr, "gigtry: nothing at %.0f %.0f by %.1f as %d\n", at.x, at.z, gEnv.hour, gigs.as);
        got++;
        continue;
      }
      const auto o = gigs.offer[0];
      gigs.offer.clear(), got++, kinds[o.from.kind]++;
      for (const auto *e : {&o.from, &o.to}) {
        ::W.stream(e->road, {0, 0, 0}, true);
        const char *bad = nullptr;
        if (gigs.as == Gigs::DRIVER || !e->sells) {
          const vec3 s = Gigs::stand(*e);
          if (!Player::roomAt(s) || gTown.wet(s.x, s.z) || len(flat(s - e->road)) > 14 || fabsf(s.y - e->road.y) > 2.5f) bad = "nobody can wait at", noStand++;
        }
        if (gigs.as == Gigs::COURIER) {  // room before the door, within reach of E, and from there out to the street
          const vec3 d = onLand(e->p), f = Player::freeNear(d, d.y + .5f);
          if (!Player::roomAt(f) || len(flat(f - d)) > 2.6f || fabsf(f.y - d.y) > 2.4f || gTown.wet(f.x, f.z)) bad = "no room at the door", noDoor++;
          else if (!walk(f, e->road, .6f)) walk(f, e->road, 1.3f) ? bad = "a jump on the way to", hop++ : (bad = "no way on foot to the door", shut++);
        }
        if (bad) fprintf(stderr, "gigtry: %s %s, kind %d, door %.1f %.1f road %.1f %.1f\n", bad, e->name.c_str(), e->kind, e->p.x, e->p.z, e->road.x, e->road.z);
      }
    }
    std::string s;
    for (auto &k : kinds) s += fmt(" %d:%d", k.first, k.second);
    fprintf(stderr, "gigtry RESULT %d offers, %d nobody can wait, %d no room, %d with a jump, %d doors shut off; %d pieces, %.2f ms each, worst %.1f ms looking, %.1f ms for a way; from%s\n", got, noStand, noDoor, hop, shut, calls, all * 1000 / std::max(1, calls), slowPick * 1000, most * 1000, s.c_str());
    gigs.as = as0;
  }
  static bool walk(vec3 a, vec3 b, float up) {  // half a metre at a time over free ground, no higher up at once than up
    std::map<std::pair<int, int>, float> seen;
    std::deque<std::pair<int, int>> q{{0, 0}};
    seen[{0, 0}] = a.y;
    while (!q.empty() && seen.size() < 60000) {
      const auto [i, k] = q.front();
      q.pop_front();
      const vec3 p{a.x + i * .5f, seen[{i, k}], a.z + k * .5f};
      if (len(flat(p - b)) < 4) return true;
      for (auto [x, z] : {std::pair<int, int>{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
        if (seen.count({i + x, k + z})) continue;
        vec3 n{a.x + (i + x) * .5f, 0, a.z + (k + z) * .5f};
        n.y = W.ground(n.x, n.z, p.y + up).y;
        if (n.y < p.y - 2 || !Player::roomAt(n) || len(flat(n - a)) > 120) continue;
        seen[{i + x, k + z}] = n.y, q.push_back({i + x, k + z});
      }
    }
    float best = 1e9f;
    vec3 c = a;
    for (auto &[k, y] : seen)
      if (const vec3 q{a.x + k.first * .5f, y, a.z + k.second * .5f}; len(flat(q - b)) < best) best = len(flat(q - b)), c = q;
    const vec3 on = c + norm(flat(b - c)) * .5f;
    vec3 n, at{on.x, W.ground(on.x, on.z, c.y + up).y, on.z}, h = at;
    const bool hit = W.collide(h, .27f, .42f, 1.6f, n);
    fprintf(stderr, "gigtry: %zu steps, %.1f m short at %.1f %.1f; next %.2f up, solid %d, water %d, class %d\n", seen.size(), best, c.x, c.z, at.y - c.y, hit, waterY(at.x, at.z) > at.y, (int)gTown.at(at.x, at.z));
    return false;
  }
#include "backing.inc"
#include "tales.inc"
#include "tale_oval.inc"
#include "oak.inc"
#include "beam.inc"
#include "trades.inc"
#include "fire.inc"
#include "golf.inc"
#include "pilot.inc"
#include "banks.inc"
#include "army.inc"
#include "stroll.inc"
#include "burgle.inc"
#include "stamps.inc"
#include "menus.inc"
#include "malls.inc"
  static void nudge(int id, float v) {
    cars.v[id].v = cars.v[id].fwd() * v;
    if (Bike &b = gBikes[id]; cars.v[id].s().cls != VC_CAR && b.gen == cars.v[id].gen) b.s = v, b.lastV = cars.v[id].v;  // or it is taken for a blow
  }
  void act(const Cue &c) {
    const float *n = c.n;
    if (c.what == "menu") return menuSample(n);
    if (c.what == "menuoffer" && net.wire.state == Wire::IDLE && front.page == Front::PHONE) {
      friends.asks = n[0] ? "NewPlayer" : "", friends.askAt = Net::real();
      return;
    }
    if (c.what == "menureport") {  // sample a reply without sending anything
      if (front.page == Front::WRONG) trouble.stage = (Trouble::Stage)std::clamp((int)n[0], 0, (int)Trouble::LOST);
      else trouble.want = true, trouble.street = false;
      return;
    }
    if (c.what == "aimrow") return menuAim((int)n[0], n[1]);
    if (c.what == "menuprefs") return menuPrefs();
    if (c.what == "checkslot") return menuSave((int)n[0], c.text.substr(c.text.find(',') + 1));
    if (c.what == "checkmenu") {
      const int commas = (int)std::count(c.text.begin(), c.text.end(), ',');
      return menuCheck((int)n[0], commas ? (int)n[1] : -1, commas > 1 ? (int)n[2] : -1);
    }
    if (tales(c) || oak(c) || golfWord(c)) return;
    if (c.what == "v") {
      if (hero.veh >= 0) nudge(hero.veh, n[0]);
      if (Vehicle *t = hero.veh >= 0 ? cars.mate(cars.v[hero.veh]) : nullptr) nudge(t->id, n[0]);
    } else if (c.what == "truck" && hero.veh >= 0) {
      Vehicle &v = cars.v[hero.veh];
      if (v.kind == VK_TRUCK && c.text == "garbage") v.col = HAULER[0];
      if (v.kind == VK_TRUCK && c.text == "recycling") v.col = HAULER[1];
      if (v.kind == VK_WORK && c.text == "tow") v.col = TOWER;
      if (v.kind == VK_WORK && c.text == "plough") v.col = PLOUGH;
    } else if (c.what == "tip" && hero.veh >= 0) {
      Vehicle &v = cars.v[hero.veh];
      const float a = n[0] * PI / 180;
      v.q = qmul(qaxis({0, 1, 0}, -v.yaw()), qaxis({1, 0, 0}, a));
      v.p.y = W.ground(v.p.x, v.p.z, v.p.y + .5f).y + .1f + fabsf(sinf(a)) * v.s().half.z + std::max(0.f, -cosf(a)) * (v.s().cy + v.s().half.y);
      v.w = v.fwd() * (n[1] * PI / 180);
    } else if (c.what == "malls") {
      mallWalk(hero.p);
      mallPeople();
    } else if (c.what == "malllevel") {
      auto m = Mall::nearby({hero.p.x, hero.p.z});
      if (m && n[0] > 0) m = m->above;
      if (m) player.toFoot({hero.p.x, m->world(m->origin).y, hero.p.z}, hero.yaw);
    } else if (c.what == "mallpeople") {
      mallPeople();
    } else if (c.what == "mallbag" && mallWork.site) {
      int i = mallWork.find;
      vec3 q = MallWork::place(*mallWork.site, i, false), u = mallWork.site->courtOffset({i & 1 ? 1.f : -1.f, 0, 0});
      player.toFoot(q + u * 1.31f, Life::toYaw(-u));
      mcam.yaw = cam.yaw = hero.yaw;
    } else if (c.what == "mallalarm") {
      life.alarm(hero.p, 56, L_GUN, 9);
    } else if (c.what == "shorescan") {
      shoreScan();
    } else if (c.what == "shorekeep") {
      shoreKeep();
    } else if (c.what == "without") {
      Cost::off = (unsigned)n[0];
    } else if (c.what == "kinds") {
      const CarArt &A = carArt;
      const auto T = [](const GpuMesh &m) { return (int)m.n / 3; };
      fprintf(stderr, "kind                    near  parts  mid  one  far wheel  wheel mid  meshes  L     W     H    base\n");
      for (int k = 0; k < VK_N; k++) {
        if (!shelled(k)) continue;
        const CarArt::Lod &g = A.lod[k][0], &h = A.lod[k][1];
        int parts = T(g.body), n = g.body.n > 0;
        for (auto &p : g.part) parts += T(p), n += p.n > 0;
        const VehSpec &s = VEH[k];
        fprintf(stderr, "%2d %-18s %6d %6d %5d %5d %4d %5d %5d %5d   %.2f  %.2f  %.2f  %.2f\n", k, s.name, T(g.whole) + T(g.glass), parts, T(h.whole) + T(h.glass), T(A.mids[k]), T(A.far[k]), T(A.wheel[k][0][0]), T(A.wheel[k][0][1]), n, s.half.x * 2, s.half.z * 2, s.cy + s.half.y, s.axF - s.axR);
      }
      int still[VK_N] = {}, go[VK_N] = {}, all[2] = {};
      for (auto &q : traffic.spot)
        if (q.kind >= 0) still[q.kind]++, all[0]++;
      for (int i = 0; i < 20000; i++) go[traffic.kindFor(traffic.r.i((int)gMap.lane.size()))]++, all[1]++;
      fprintf(stderr, "share of those that stand (%d) and of those that set out, in hundredths:", all[0]);
      for (int k = 0; k < VK_N; k++)
        if (still[k] || go[k]) fprintf(stderr, "  %s %.1f %.1f", VEH[k].name, still[k] * 100.f / all[0], go[k] * 100.f / all[1]);
      fprintf(stderr, "\n");
    } else if (c.what == "textures") {
      Bench::textures();
    } else if (c.what == "roll") {
      sk8.vel = yawDir(sk8.yaw) * n[0];
    } else if (c.what == "sprayin") {  // he sits in one of kind n[0] in the spray shop; n[1]: the army's
      const vec3 q = onLand(SPRAY[0].p + vec3{0, .5f, 0});
      const int i = cars.spawn((int)n[0], q, SPRAY[0].yaw, VM_SIM, n[1] > 0 ? ARMY_TANK : vec3{-1, 0, 0});
      if (i >= 0) hero.cash = 500, player.enter(i);
    } else if (c.what == "sprayout" && hero.veh >= 0) {  // and n[0] m before it
      Vehicle &v = cars.v[hero.veh];
      v.p = onLand(SPRAY[0].p + yawDir(SPRAY[0].yaw) * n[0] + vec3{0, .6f, 0}), v.v = {0, 0, 0};
      fprintf(stderr, "sprayed: kind %d colour %.2f %.2f %.2f painted %d heat %.1f, $%ld\n", v.kind, v.col.x, v.col.y, v.col.z, sprayed(v.kind, v.col), hero.heat, hero.cash);
    } else if (c.what == "put") {
      const float y = hero.veh >= 0 ? cars.v[hero.veh].yaw() : hero.yaw;
      const vec3 f = yawDir(y), p = hero.p + f * n[1] + vec3{-f.z, 0, f.x} * n[2];
      put = cars.spawn(std::min(VK_N - 1, (int)n[0]), onLand(p + vec3{0, .5f, 0}), y + n[3] * PI / 180, n[4] > 0 ? VM_SIM : VM_PARKED, n[5] > 0 ? ARMY_TANK : vec3{-1, 0, 0});
      if (put >= 0 && n[4] > 0) {
        cars.v[put].driver = DR_CIVIL;
        nudge(put, n[4]);
      }
    } else if (c.what == "atprop") {  // kind of prop, metres before it, speed: his vehicle, or he on foot, sent at the nearest one from its side
      int best = -1;
      for (int i = 0; i < (int)::W.props.size(); i++)
        if (const Prop &q = ::W.props[i]; q.kind == (int)n[0] && !q.broken && (best < 0 || len(q.p - hero.p) < len(::W.props[best].p - hero.p))) best = i;
      if (best < 0) return (void)fprintf(stderr, "atprop: none near\n");
      const Prop q = ::W.props[best];
      const vec3 f = yawDir(q.yaw + PI * .5f * (n[3] < 0 ? -1 : 1)), p = onLand(q.p - f * n[1] + vec3{0, .5f, 0});
      fprintf(stderr, "atprop: at %.1f %.1f yaw %.0f\n", q.p.x, q.p.z, q.yaw * 180 / PI);
      hero.p = p, hero.yaw = atan2f(f.z, f.x), mcam.yaw = cam.yaw = hero.yaw;
      if (hero.veh >= 0) {
        Vehicle &v = cars.v[hero.veh];
        v.p = p, v.q = qaxis({0, 1, 0}, -hero.yaw), v.w = {0, 0, 0};
        nudge(hero.veh, n[2]);
      }
    } else if (c.what == "left") {
      const vec3 f = yawDir(hero.yaw), p = hero.p + f * n[1] + vec3{-f.z, 0, f.x} * n[2];
      const int i = cars.spawn(std::min(VK_N - 1, (int)n[0]), onLand(p + vec3{0, .5f, 0}), hero.yaw, VM_SIM);
      if (i < 0) return;
      Vehicle &v = cars.v[i];
      if (n[3] == 1) v.q = qmul(v.q, qaxis({1, 0, 0}, PI)), v.p.y += 1.6f;
      if (n[3] == 2) v.broken |= 1u << VP_WHEEL_FL;
      traffic.stray.push_back({i, v.gen, gTime, n[3] == 3});
    } else if (c.what == "rig") {
      if (n[1] == 2) {
        int b = -1;
        for (auto &a : traffic.ag)
          if (a.on && a.tail >= 0 && (b < 0 || len(a.p - hero.p) < len(cars.v[b].p - hero.p))) b = a.car;
        if (b >= 0) cars.v[b].driver = DR_NONE, cars.v[b].mode = VM_SIM, player.enter(b);
        return;
      }
      if (n[1] == 3 && hero.veh >= 0) {  // somebody in the way of his trailer, metres behind it
        if (const Vehicle *t = cars.mate(cars.v[hero.veh]))
          for (auto &q : life.npc)
            if (q.on && q.mode == Life::M_WALK && q.mate < 0) {
              q.p = t->at({-t->s().half.x - n[0], 0, 0}), q.p.y = ::W.ground(q.p.x, q.p.z, q.p.y + 1).y;
              fprintf(stderr, "somebody stands behind the trailer\n");
              break;
            }
        return;
      }
      if (n[1] == 4 && hero.veh >= 0) {  // would tractors move over into him, stopped beside the last third of their trailers?
        int all = 0, into = 0, free_ = 0;
        for (int i = 0; i < (int)traffic.ag.size(); i++) {
          auto &a = traffic.ag[i];
          const Lane &l = gMap.lane[a.plan[0] < 0 ? 0 : a.plan[0]];
          const int to = l.left >= 0 ? l.left : l.right;
          if (!a.on || !a.rig || a.st != Traffic::T_DRIVE || to < 0 || a.s < 40) continue;
          const auto was = a;
          Vehicle &v = cars.v[hero.veh];
          const vec3 at = v.p;
          for (int k = 0; k < 2; k++) {
            vec3 q, d;
            traffic.eval(to, a.s - 15, q, d);
            v.p = k ? at : q, v.q = qaxis({0, 1, 0}, -atan2f(d.z, d.x)), v.v = {0, 0, 0};
            traffic.obstacles();
            const bool over = traffic.change(i, to, -99);
            if (k) free_ += over; else into += over;
            a = was;
            traffic.sort();
          }
          v.p = at, all++;
        }
        fprintf(stderr, "of %d tractors %d move over into him, %d where he is not\n", all, into, free_);
        return;
      }
      if (const int i = n[1] > 0 ? put : hero.veh, t = i >= 0 ? cars.hang(i, {1, 1, 1}, n[0] * PI / 180) : -1; t >= 0) cars.v[t].mode = VM_SIM, cars.v[i].mode = VM_SIM;
    } else if (c.what == "kerbs") {  // places at the kerb: in the whole city, and near here by what holds them free
      int all[3] = {}, held[5] = {}, in = 0;
      for (auto &k : traffic.spot) all[k.kerb]++;
      for (int i : traffic.near_)
        if (auto &k = traffic.spot[i]; k.kerb) held[kerbHeld(k.p, k.yaw, VEH[k.kind].half)]++, in += k.in;
      fprintf(stderr, "kerbs: %d before shops, %d before houses; near here %d taken, %d free of trouble, hydrant %d, stop %d, no kerb %d, drive %d\n", all[1], all[2], in, held[0], held[1], held[2], held[3], held[4]);
      for (int i : traffic.near_)
        if (const auto &k = traffic.spot[i]; k.kerb && k.in && ++in % 12 == 0) fprintf(stderr, "kerbs: %.0f %.0f yaw %.0f\n", k.p.x, k.p.z, k.yaw * 180 / PI);
    } else if (c.what == "rigs") {  // counts them, and how they lie to the road and to each other
      int all = 0, near_ = 0, over = 0, hit = 0;
      float bend = 0;
      vec3 d, e;
      for (auto &a : traffic.ag)
        if (a.on && a.rig) {
          const vec3 p = Traffic::trailer(a, d);
          all++, near_ += a.tail >= 0, hit += a.st != Traffic::T_DRIVE;
          bend = std::max(bend, acosf(clampf(dot(d, a.dir), -1, 1)));
          for (auto &o : traffic.ag)
            if (o.on && &o != &a && fabsf(o.p.y - p.y) < 2.5f) if (const bool in = meet(p, d, VEH[VK_TRAILER].half, o.p, o.dir, VEH[o.kind].half) || (o.rig && meet(p, d, VEH[VK_TRAILER].half, Traffic::trailer(o, e), e, VEH[VK_TRAILER].half)); in) over++, fprintf(stderr, "trailer of #%d (lane %d, lat %.1f to %.1f, v %.1f) in %s (lane %d, lat %.1f to %.1f, v %.1f)\n", (int)(&a - &traffic.ag[0]), a.plan[0], a.lat, a.latT, a.v, VEH[o.kind].name, o.plan[0], o.lat, o.latT, o.v);
          if (n[0] > 0) fprintf(stderr, "rig #%d at %.0f %.0f v %.1f lane %d of %s turn %d bend %.0f %s\n", (int)(&a - &traffic.ag[0]), a.p.x, a.p.z, a.v, a.plan[0], gMap.road[gMap.lane[a.plan[0]].road].name, gMap.lane[a.plan[0]].turn, acosf(clampf(dot(d, a.dir), -1, 1)) * 57.3f, a.st != Traffic::T_DRIVE ? "crashed" : "");
        }
      fprintf(stderr, "t %.1f rigs %d, near %d, crashed %d, trailers in others %d, most bend %.0f\n", gTime, all, near_, hit, over, bend * 57.3f);
      if (const Vehicle *t = hero.veh >= 0 ? cars.mate(cars.v[hero.veh]) : nullptr) {
        const Vehicle &v = cars.v[hero.veh];
        fprintf(stderr, "his: v %.2f trailer %.2f bend %.1f gap %.3f up %.3f %.3f y %.2f %.2f\n", v.speed() * 3.6f, t->speed() * 3.6f, wrapPi(t->yaw() - v.yaw()) * 57.3f, len(flat(v.at(HITCH) - t->at(KINGPIN))), v.up().y, t->up().y, v.p.y, t->p.y);
        for (auto &q : life.npc)
          if (const vec3 l = t->local(q.p); q.on && fabsf(l.z) < 2.5f && fabsf(l.x) < 14) fprintf(stderr, "npc %d mode %d at %.2f %.2f %.2f from the trailer\n", (int)(&q - life.npc), (int)q.mode, l.x, l.y, l.z);
        fprintf(stderr, "his trailer: engine %d driver %d idle %.1f %.1f mode %d; stars %.2f karma %.0f answers %d\n", t->engine, t->driver, v.idle, t->idle, (int)t->mode, hero.heat, karma.v, cars.culprit(*t));
      }
    } else if (c.what == "points") {  // points=n,p: n tricks of p points each in the running combo
      for (int i = 0; i < (int)n[0]; i++) bikeTrick(i & 1 ? "Drift 48 m" : "NEAR MISS", n[1]);
    } else if (c.what == "paint") {
      if (hero.veh >= 0) cars.v[hero.veh].stolen = false;
    } else if (c.what == "ride") {
      const int i = cars.spawn(std::min(VK_N - 1, (int)n[0]), hero.p, hero.yaw);
      if (i >= 0 && n[1] > 0)
        while ((cars.v[i].gen * 2654435761u >> 12 & 3) != (unsigned)n[1] - 1) cars.v[i].gen += 4096;  // as crash.h picks the writing
      if (i >= 0 && cars.v[i].kind == VK_BUS && n[2] > 0) {
        for (int j = 0; j < (int)gTown.line.size(); j++)
          if (gTown.line[j].name == (int)n[2]) {
            BusSigns::gen = cars.v[i].gen, BusSigns::line = j;
            fprintf(stderr, "ride: %s\n", gTown.text(gTown.line[j].name));
            break;
          }
      }
      if (i >= 0) player.enter(i);
    } else if (c.what == "beam" || c.what == "beamrun" || c.what == "beamall" || c.what == "beamno" || c.what == "tap") {
      beamWord(c);
    } else if (c.what == "at") {
      vec3 p{n[0], gTown.on ? gTown.lift(n[0], n[1]) : 0, n[1]};
      ::W.stream(p, {0, 0, 0}, true);
      player.toFoot(onLand(p + vec3{0, 1, 0}), n[2] * PI / 180);
      mcam.yaw = cam.yaw = n[2] * PI / 180;
    } else if ((c.what == "geese" || c.what == "squirrel") && wild.somebody(c.what == "geese").y > -40) {
      const vec3 q = wild.somebody(c.what == "geese"), d = norm(flat(hero.p - q) + vec3{.01f, 0, 0});
      player.toFoot(onLand(q + d * n[0] + vec3{0, 1, 0}), atan2f(-d.z, -d.x));
      mcam.yaw = cam.yaw = hero.yaw;
    } else if (c.what == "hour") {
      gEnv.hour = n[0], gEnv.day += (int)n[1];
    } else if (c.what == "spare") {
      const Traffic::Spot *b = nullptr;
      for (int i : traffic.near_)
        if (const auto &k = traffic.spot[i]; k.home && !k.in && (!b || len(k.p - hero.p) < len(b->p - hero.p))) b = &k;
      if (b && hero.veh >= 0) cars.v[hero.veh].p = b->p + vec3{0, .1f, 0}, cars.v[hero.veh].q = qaxis({0, 1, 0}, -b->yaw), cars.v[hero.veh].v = {0, 0, 0}, fprintf(stderr, "spare: at %.0f %.0f\n", b->p.x, b->p.z);
    } else if (c.what == "drives") {
      int all = 0, wall = 0, both = 0, homes = 0, with = 0;
      std::vector<Traffic::Spot> o;
      const auto pts = [](const Traffic::Spot &k, float grow) {  // points all over its floor
        std::vector<vec2> p;
        const vec3 f = yawDir(k.yaw), h = VEH[k.kind].half;
        for (int i = -8; i <= 8; i++)
          for (int j = -4; j <= 4; j++) p.push_back(vec2{k.p.x, k.p.z} + vec2{f.x, f.z} * (i / 8.f * h.x * grow) + vec2{-f.z, f.x} * (j / 4.f * h.z * grow));
        return p;
      };
      const auto in = [](const std::vector<vec2> &p, vec2 q) {
        bool o = false;
        for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++)
          if ((p[i].y > q.y) != (p[j].y > q.y) && q.x < (p[j].x - p[i].x) * (q.y - p[i].y) / (p[j].y - p[i].y) + p[i].x) o = !o;
        return o;
      };
      std::map<std::pair<int, int>, std::vector<Traffic::Spot>> near_;
      for (int b = 0; b < gTown.nz; b++)
        for (int a = 0; a < gTown.nx; a++) {
          o.clear();
          traffic.homeCars(a, b, o);
          for (auto &h : gTown.get(a, b).house)
            if (Kit::Drive d; h.kind == TB_HOUSE) homes++, with += Kit::houseDrive(h, d);
          for (auto &k : o) {
            all++;
            const auto p = pts(k, 1);
            bool bad = false;
            for (int j = std::max(0, b - 1); j <= std::min(gTown.nz - 1, b + 1); j++)
              for (int i = std::max(0, a - 1); i <= std::min(gTown.nx - 1, a + 1); i++)
                for (auto &h : gTown.get(i, j).house)
                  if (!bad && h.y0 <= 0 && h.kind != TB_CANOPY && len(h.p[0] - p[0]) < 200)
                    for (vec2 q : p) bad |= in(h.p, q);
            if (bad && wall++ < 5) fprintf(stderr, "drives: in a wall at %.0f %.0f\n", k.p.x, k.p.z);
            const int x = (int)floorf(k.p.x / 16), z = (int)floorf(k.p.z / 16);
            bool twice = false;
            for (int j = -1; j <= 1; j++)
              for (int i = -1; i <= 1; i++)
                if (const auto e = near_.find({x + i, z + j}); e != near_.end())
                  for (auto &m : e->second) {
                    const vec3 f = yawDir(m.yaw), h = VEH[m.kind].half;
                    for (vec2 q : p) {
                      const vec2 w = q - vec2{m.p.x, m.p.z};
                      twice |= fabsf(w.x * f.x + w.y * f.z) < h.x && fabsf(w.y * f.x - w.x * f.z) < h.z;
                    }
                  }
            both += twice;
            near_[{x, z}].push_back(k);
          }
        }
      fprintf(stderr, "drives: %d houses, %d with a drive, %d cars at them, %d in a wall, %d in another car\n", homes, with, all, wall, both);
    } else if (c.what == "backing") {
      backing((int)n[0], n[1] < 0 ? -1 : 1, n[2] > 0 ? (int)n[2] : 60, (int)n[3], (int)n[4]);
    } else if (c.what == "tour") {  // every house for sale: in at the door, up the stairs, into every room
      int bad = 0, rooms = 0;
      for (auto &h : Homes::all()) {
        W.stream(h.at(0, 0, 0), {0, 0, 0}, true);
        const auto walk = [&](vec3 a, vec3 b, const char *what) {
          vec3 p = a, n;
          p.y = W.ground(p.x, p.z, p.y + .5f).y;
          for (int k = 0; k < 400 && len(flat(b - p)) > .12f; k++) {
            p += norm(flat(b - p)) * .05f;
            W.collide(p, .27f, .42f, 1.6f, n);
            p.y = W.ground(p.x, p.z, p.y + .45f).y;
          }
          if (len(b - p) < .45f) return;
          bad++;
          fprintf(stderr, "tour: %s %s, %s: ends %.2f m away, %.2f m too low\n", Homes::key(h).c_str(), h.street.c_str(), what, len(flat(b - p)), b.y - p.y);
        };
        walk(h.at(-2.2f, .1f, 0), h.at(h.N - .8f, Kit::HF, 0), "hall");
        if (h.floors > 1) {
          const float z = h.h0 + .05f + Kit::Home::SW * .5f, m = (h.h0 + Kit::Home::SW + h.h1) * .5f;
          walk(h.at(h.s0 - .6f, Kit::HF, z), h.at(h.s1 + .5f, Kit::Home::fy(1), z), "stairs");
          walk(h.at(h.s1 + .5f, Kit::Home::fy(1), z), h.at(h.s1 + .6f, Kit::Home::fy(1), m), "landing");
          walk(h.at(h.s1 + .6f, Kit::Home::fy(1), m), h.at(.8f, Kit::Home::fy(1), m), "upper hall");
          walk(h.at(h.s1 + .5f, Kit::Home::fy(1), z), h.at(h.s0 - .5f, Kit::HF, z), "stairs down");
        }
        static const char *const what[] = {"living room", "kitchen", "dining room", "bedroom", "bathroom", "powder room", "study"};
        for (auto &r : h.room) {
          rooms++;
          const float y = Kit::Home::fy(r.fl);
          walk(h.at(r.d, y, r.right() ? r.z0 - .5f : r.z1 + .5f), h.at(r.d, y, r.right() ? r.z0 + .6f : r.z1 - .6f), what[r.kind]);
        }
      }
      fprintf(stderr, "tour: %zu houses, %d rooms, %d ways that are no good\n", Homes::all().size(), rooms, bad);
    } else if (c.what == "knees") {
      knees();
    } else if (c.what == "stocktest") {
      dealerTest((int)n[0]);
    } else if (c.what == "streets") {
      streets((int)n[0]);
    } else if (c.what == "walknet") {
      walkNet();
    } else if (c.what == "walkers") {
      walkers(n[0]);
    } else if (c.what == "sidewalks") {
      stroll((int)n[0], std::max(1, (int)n[1]));
    } else if (c.what == "inroad") {
      const int part = (int)n[0], parts = std::max(1, (int)n[1]);
      std::map<std::pair<int, int>, std::vector<std::array<float, 4>>> at;  // by tile: x, y, z of points on the lanes, and the lane
      size_t all = 0, hit = 0;
      for (size_t l = 0; l < gMap.lane.size(); l++) {
        const Lane &q = gMap.lane[l];
        if (gTown.road[std::max(0, q.road)].tunnel() && !q.link) continue;
        for (float s = 1; s < q.len; s += 2.5f) {
          vec3 d;
          const vec3 p = gMap.at((int)l, s, &d), o{-d.z, 0, d.x};
          for (float w : {-1.2f, 0.f, 1.2f}) at[{gTown.ix(p.x), gTown.iz(p.z)}].push_back({p.x + o.x * w, p.y, p.z + o.z * w, (float)l});
        }
      }
      for (size_t r = 0; r < gTown.road.size(); r++) {  // and from kerb to kerb
        const TownRoad &q = gTown.road[r];
        if (q.tunnel()) continue;
        for (size_t i = 0; i + 1 < q.p.size(); i++) {
          const vec3 e = q.p[i + 1] - q.p[i];
          const float L = len(flat(e));
          for (float s = 1; s < L; s += 2.5f)
            for (float w = 1.4f; w < q.hw - .4f; w += 1.2f)
              for (float g : {w, -w}) {
                const vec3 p = q.p[i] + e * (s / L) + vec3{-e.z, 0, e.x} * (g / L);
                at[{gTown.ix(p.x), gTown.iz(p.z)}].push_back({p.x, p.y, p.z, -1.f - r});
              }
        }
      }
      int k = 0;
      const double t0 = now();
      for (auto &t : at) {
        if ((k++ * parts) / (int)at.size() != part) continue;  // neighbours go together: less to load
        ::W.stream({t.second[0][0], t.second[0][1], t.second[0][2]}, {0, 0, 0}, true);
        std::map<std::pair<int, int>, bool> told;
        for (auto &p : t.second) {
          all++;
          bool bad = false;
          Solid by;
          ::W.near(p[0], p[2], .3f, [&](int, const Solid &s) {
            float u, v;
            const float g = p[1];
            if (s.prop >= 0 || std::max(s.ya, s.yb) < g + .6f || s.y0 > g + 2.6f) return false;
            if (s.t == SOL_POLY ? s.edge(p[0] - s.cx, p[2] - s.cz) > 0 : !s.local(p[0], p[2], u, v)) return false;
            by = s;
            return bad = true;
          });
          const TownTile &T = gTown.get(gTown.ix(p[0]), gTown.iz(p[2]));
          int in = -1;
          for (size_t h = 0; h < T.house.size() && in < 0; h++) {
            const TownHouse &H = T.house[h];
            if (H.y0 > 2.6f || H.base + H.y0 > p[1] + 2.6f || H.base + H.H < p[1] + .6f) continue;
            bool c = false;
            for (size_t a = 0, b = H.p.size() - 1; a < H.p.size(); b = a++)
              if ((H.p[a].y > p[2]) != (H.p[b].y > p[2]) && p[0] < (H.p[b].x - H.p[a].x) * (p[2] - H.p[a].y) / (H.p[b].y - H.p[a].y) + H.p[a].x) c = !c;
            if (c) in = (int)h;
          }
          if (!bad && in < 0) continue;
          hit++;
          bool &q = told[{(int)floorf(p[0] / 12), (int)floorf(p[2] / 12)}];
          if (q) continue;
          q = true;
          const bool lane = p[3] >= 0;
          const int road = lane ? gMap.lane[(int)p[3]].road : -1 - (int)p[3];
          fprintf(stderr, "inroad %.1f %.1f %s %s", p[0], p[2], lane && gMap.lane[(int)p[3]].link ? "junction" : road >= 0 && gTown.road[road].name >= 0 ? gTown.text(gTown.road[road].name) : "-", bad ? "solid" : "outline");
          if (bad) fprintf(stderr, " t%d house %d half %.1f %.1f from %.1f to %.1f", (int)by.t, by.house, by.hx, by.hz, by.y0 - p[1], std::max(by.ya, by.yb) - p[1]);
          if (in >= 0) fprintf(stderr, " building kind %d %.0f high look %d", T.house[in].kind, T.house[in].H, T.house[in].look);
          fprintf(stderr, "\n");
        }
      }
      fprintf(stderr, "inroad: part %d, %zu points, %zu in something, %.0f s\n", part, all, hit, now() - t0);
    } else if (c.what == "piece" && !Wrecks::pieces().empty()) {
      const auto &a = Wrecks::pieces();
      const auto &q = a[(size_t)std::max(0, std::min((int)n[0], (int)a.size() - 1))];
      size_t most = 0;
      for (int z = 0; z < gTown.nz; z++)
        for (int x = 0; x < gTown.nx; x++) most = std::max(most, gTown.get(x, z).house.size());
      fprintf(stderr, "piece %d of %zu: number %d, thing %d row %d at %.1f %.1f, light %d, down %d; at most %zu houses in a tile\n", (int)n[0], a.size(), q.id, q.thing, q.row, q.p.x, q.p.z, q.light, gWrecks.of(q.id).down, most);
      if (n[1] > 0) {
        const float yaw = n[2] * PI / 180;
        const vec3 p = gTown.up(vec3{q.p.x, 1, q.p.z} - yawDir(yaw) * n[1]);
        ::W.stream(p, {0, 0, 0}, true);
        player.toFoot(onLand(p), yaw), mcam.yaw = cam.yaw = yaw;
      }
    } else if (c.what == "plays") {  // round every playground on the concrete, and up its slide from there: nothing to stop a board
      int pits = 0, bare = 0, bad = 0, slides = 0, steep = 0;
      float run = 0, hard = 0;
      for (auto &q : gTown.thing) {
        const TownLook &k = gTown.looks[q.look];
        if (!k.is("type", "playground") || k.has("wet")) continue;
        ::W.stream(gTown.up({q.p.x, 0, q.p.y}), {0, 0, 0}, true);
        pits++;
        const auto p = Kit::playLine(k, "pit");
        float area = 0;
        for (size_t i = 0; i < p.size(); i++) area += p[i].x * p[(i + 1) % p.size()].y - p[(i + 1) % p.size()].x * p[i].y;
        const float base = gTown.lift(q.p.x, q.p.y) + CURB;
        int hits = 0;
        float on = 0;
        std::string by;
        const auto step = [&](vec3 &at, vec3 to) {  // as wheels: false where a kerb or a wall stops them
          vec3 b = to, n;
          int who = -1;
          b.y = at.y;
          const bool wall = ::W.collide(b, .2f, .16f, 1.5f, n, -1, &who);
          const Ground g = ::W.ground(to.x, to.z, at.y + .16f);
          const bool ok = !wall && !(g.n.y > .985f && g.y - at.y > .09f);
          if (!ok) {
            const Solid *o = who >= 0 ? &::W.sol[who] : g.id >= 0 ? &::W.sol[g.id] : nullptr;
            by = !o ? "land" : o->prop >= 0 ? PROPS[::W.props[o->prop].kind].name : fmt("solid %d of %.1f by %.1f, %.2f up, house %d", (int)o->t, o->hx * 2, o->hz * 2, std::max(o->ya, o->yb) - base, o->house);
          }
          at = {to.x, g.y, to.z};
          return ok;
        };
        for (size_t i = 0; i < p.size(); i++) {
          const vec2 a = p[i], e = p[(i + 1) % p.size()] - a, d = norm(e), o = vec2{d.y, -d.x} * (area > 0 ? 1.05f : -1.05f);
          vec3 at{a.x + o.x, base, a.y + o.y};
          for (float s = 0; s < len(e); s += .1f) {
            const vec2 v = a + d * s + o;
            run += .1f;
            if (gTown.at(v.x, v.y) != TC_WALK && gTown.at(v.x, v.y) != TC_PATH) {
              at = {v.x, base, v.y};
              continue;
            }
            hard += .1f, on += .1f;
            if (!step(at, {v.x, at.y, v.y})) hits++;
          }
        }
        bare += on < 6;
        if (hits) bad++, fprintf(stderr, "plays: %.0f %.0f stopped %d times on its way round by %s\n", q.p.x, q.p.y, hits, by.c_str());
        const auto set = k.nums("set");
        for (size_t i = 0; i + 8 < set.size(); i += 9) {
          if ((int)set[i] != Kit::PK_FRAME) continue;
          slides++;
          const vec3 d = yawDir(set[i + 3] * PI / 180);
          const float h = (int)set[i + 4] == 1 ? 1.2f : 1.5f;
          vec3 at = vec3{set[i + 1], base, set[i + 2]} + d * (h * 1.9f + 3.2f);
          bool ok = true;
          for (float s = h * 1.9f + 3.2f; s > 0 && ok; s -= .05f) ok = step(at, vec3{set[i + 1], at.y, set[i + 2]} + d * s);
          if (!ok || fabsf(at.y - base - h) > .05f) steep++, fprintf(stderr, "plays: %.0f %.0f slide stops %.2f up at %.1f %.1f, %s\n", q.p.x, q.p.y, at.y - base, at.x, at.z, by.c_str());
        }
      }
      fprintf(stderr, "plays: %d pits, %.0f m round them, %.0f m of it concrete, %d with next to none, %d where something stops a board; %d slides, %d not to be ridden\n", pits, run, hard, bare, bad, slides, steep);
    } else if (c.what == "letters") {
      Letters::run(n[0] > 0);
    } else if (c.what == "churches") {
      int n_ = 0, built = 0, open = 0, doors = 0, bad = 0;
      for (auto &q : gTown.poi) {
        if (q.kind != 12) continue;
        n_++;
        deeds.find(&q);
        const auto &A = deeds.at;
        built += A.built, open += A.built && A.c.open;
        if (!A.built || !A.c.open) {
          fprintf(stderr, "church shut: %s at %.0f %.0f, %s\n", gTown.text(q.name), q.p.x, q.p.y, !A.built ? "not built as one" : fmt("room %.1f by %.1f, eave %.1f, tower %s", A.c.x1 - A.c.x0, 2 * A.c.bi, A.c.eave, A.c.tw.c_str()).c_str());
          continue;
        }
        ::W.stream(A.spot({0, 0}), {0, 0, 0}, true);
        for (auto &d : A.c.door) {
          doors++;
          const vec2 to[] = {d.p + d.n * .4f, d.p - d.n * (d.in + 1.1f), {d.p.x - d.n.x * (d.in + 1.1f), 0}, {A.c.x0 + 4.2f, 0}};
          vec3 p = A.spot(d.p + d.n * 2.6f), nn;
          p.y = ::W.ground(p.x, p.z, p.y + 1).y;
          int leg = 0;
          for (vec2 t : to) {
            const vec3 b = A.spot(t);
            for (int k = 0; k < 2500 && len(flat(b - p)) > .3f; k++) {
              p += norm(flat(b - p)) * .05f;
              ::W.collide(p, .27f, .42f, 1.6f, nn);
              p.y = ::W.ground(p.x, p.z, p.y + .45f).y;
            }
            if (len(flat(b - p)) > .4f) break;
            leg++;
          }
          if (leg == 4 && fabsf(p.y - A.base - CURB - A.c.floor) < .1f) continue;
          bad++;
          fprintf(stderr, "church %s door %d (%.1f %.1f): stops on leg %d at %.1f %.1f, %.2f over the floor\n", gTown.text(q.name), (int)(&d - &A.c.door[0]), A.spot(d.p).x, A.spot(d.p).z, leg, p.x, p.z, p.y - A.base - CURB - A.c.floor);
          ::W.near(p.x, p.z, .5f, [&](int, const Solid &s) {
            if (std::max(s.ya, s.yb) > p.y + .45f && s.y0 < p.y + 1.6f) fprintf(stderr, "    beside it: t%d prop %d kind %d house %d half %.1f %.1f from %.1f to %.1f\n", (int)s.t, s.prop, s.prop >= 0 ? (int)::W.props[s.prop].kind : -1, s.house, s.hx, s.hz, s.y0 - p.y, std::max(s.ya, s.yb) - p.y);
            return false;
          });
        }
      }
      fprintf(stderr, "churches: %d, %d built as such, %d to walk into by %d doors, %d of them no good\n", n_, built, open, doors, bad);
    } else if (c.what == "rooms") {  // where indoorsAt() is wrong: churches and homes inside and before the door, and along the streets
      int in_ = 0, of = 0, out = 0, before = 0, street = 0, roads = 0;
      const auto miss = [](const char *w, vec3 p) { fprintf(stderr, "rooms: %s at %.1f %.1f %.1f\n", w, p.x, p.y, p.z); };
      for (auto &q : gTown.poi) {
        if (q.kind != 12) continue;
        deeds.find(&q);
        const auto &A = deeds.at;
        if (!A.built || !A.c.open) continue;
        ::W.stream(A.spot({0, 0}), {0, 0, 0}, true);
        vec3 p = A.spot({(A.c.x0 + A.c.x1) * .5f, 0});
        p.y = A.base + CURB + Kit::Church::FL + 1.6f;
        int shut = 0;  // the three walls that made a room before
        for (vec3 e : {vec3{1, 0, 0}, vec3{-1, 0, 0}, vec3{0, 0, 1}, vec3{0, 0, -1}}) shut += ::W.ray(p, e, 30) < 29.9f;
        of++, indoorsAt(p) ? in_++ : (miss(shut > 2 && ::W.ray(p, {0, 1, 0}, 30) < 29.9f ? "church not a room, was one before" : "church not a room, nor before", p), 0);
        p = A.spot(A.c.door[0].p + A.c.door[0].n * 3.5f), p.y = ::W.ground(p.x, p.z, p.y + 1).y + 1.6f;
        before++, indoorsAt(p) ? (miss("before a church", p), out++) : 0;
      }
      for (auto &h : Kit::homes()) {
        const float y = h.up + CURB + 1.6f;
        const vec2 a = h.door + h.in * 3.f, b = h.door - h.in * 3.f;
        ::W.stream({a.x, y, a.y}, {0, 0, 0}, true);
        of++, indoorsAt({a.x, y, a.y}) ? in_++ : (miss("home not a room", {a.x, y, a.y}), 0);
        before++, indoorsAt({b.x, y, b.y}) ? (miss("before a home", {b.x, y, b.y}), out++) : 0;
      }
      for (int l = 0; l < (int)gMap.lane.size(); l += std::max(1, (int)gMap.lane.size() / 300)) {
        const vec3 p = gMap.at(l, gMap.lane[l].len * .5f) + vec3{0, 1.6f, 0};
        ::W.stream(p, {0, 0, 0}, true);
        roads++, indoorsAt(p) ? (miss("a street", p), street++) : 0;
      }
      int rides = 0, off = 0, offWas = 0;
      std::set<const Mall *> seen;
      for (int k = 0; k < gTown.nz; k++)
        for (int i = 0; i < gTown.nx; i++)
          for (auto &h : gTown.get(i, k).house) {
            const Mall *a = Mall::building(h);
            if (!a || !seen.insert(a).second) continue;
            ::W.stream(a->world(a->origin), {0, 0, 0}, true);
            for (; a && a->above; a = a->above)
              for (auto &g : a->galleries) {
                if (g.kind != Mall::Gallery::STEPS && g.kind != Mall::Gallery::PAIR) continue;
                for (float t = 0; t <= 1; t += .05f) {  // up the steps: his head, and the camera three metres behind it
                  const vec3 lo = a->world(g.a), hi = a->world(g.b), head = lerp(lo, hi, t) + vec3{0, a->roof * t + 1.6f, 0}, eye = head - norm(flat(hi - lo)) * 3.f + vec3{0, .5f, 0};
                  ::W.hallAt = gTime;
                  rides++, offWas += !::W.mallAt(head) || !::W.mallAt(eye), indoorsAt(head) ? 0 : (miss("on the steps of a mall", head), off++);
                }
              }
          }
      fprintf(stderr, "rooms: %d of %d wrong on the steps of %zu malls (%d by the camera before)\n", off, rides, seen.size(), offWas);
      int shops = 0, under = 0, lid = 0, was = 0, nth = 0;
      for (int k = 0; k < gTown.nz; k++)
        for (int i = 0; i < gTown.nx; i++)
          for (auto &h : gTown.get(i, k).house)
            for (auto &q : h.shop) {
              Shopping::Door d;
              if (!q.sells || nth++ % 40 || !Shopping::doorOf(h, q, d) || d.mall) continue;
              ::W.stream(d.p, {0, 0, 0}, true);
              for (float a : {.6f, 1.2f, 2.f}) {
                vec3 p = d.p + yawDir(d.yaw) * a;
                p.y = ::W.ground(p.x, p.z, d.p.y + 1).y + 1.6f;
                const bool over = ::W.ray(p, {0, 1, 0}, 30) < 29.9f;
                int shut = 0;  // the three walls that made a room before
                for (vec3 e : {vec3{1, 0, 0}, vec3{-1, 0, 0}, vec3{0, 0, 1}, vec3{0, 0, -1}}) shut += ::W.ray(p, e, 30) < 29.9f;
                shops++, lid += over, was += over && shut > 2, indoorsAt(p) ? (miss("before a shop", p), under++) : 0;
              }
            }
      fprintf(stderr, "rooms: %d of %d wrong before a shop (%d before), %d with something overhead\n", under, shops, was, lid);
      fprintf(stderr, "rooms: %d of %d inside, %d of %d wrong before the door, %d of %d wrong on a street\n", in_, of, out, before, street, roads);
    } else if (c.what == "trackside") {
      trackside(n);
    } else if (c.what == "army") {
      police.raise(9, 5), army.clock = n[0] > Army::CALL ? -1 : Army::CALL - n[0], army.told = 0;
    } else if (c.what == "train") {
      if (!trains.built) trains.build();
      static bool listed = false;
      for (auto &q : trains.cross)
        if (!listed && len(flat(q.p)) < 2500 && !q.on.empty()) {
          const vec3 r = trains.on(trains.line[q.on[0].first], q.on[0].second), d = trains.on(trains.line[q.on[0].first], q.on[0].second + 3) - r;
          fprintf(stderr, "crossing %.1f %.1f, rails %.1f %.1f run %.0f degrees\n", q.p.x, q.p.z, r.x, r.z, atan2f(d.z, d.x) * 180 / PI);
        }
      listed = true;
      const float h0 = gEnv.hour, lead = n[3] * Env::FAST / 60;
      const vec3 p{n[0], gTown.lift(n[0], n[1]), n[1]};
      float h = -1;
      for (float k = lead; k < 24 && h < 0; k += .0003f) {
        trains.table(fmodf(h0 + k, 24.f));
        for (int i = 0; i < trains.runs && h < 0; i++) {
          const auto &r = trains.run[i];
          float s = 0;
          if (n[4] > 0 && r.kind != (int)n[4] - 1) continue;
          if (fabsf(r.head - n[2]) > 1e5f || trains.dist(trains.line[r.line], p, s) > 25 || fabsf(r.head - s - n[2]) > 1) continue;
          h = fmodf(h0 + k - lead, 24.f);
          fprintf(stderr, "train: at %.3f, kind %d, %d cars, %.1f m/s, line %d\n", h, (int)r.kind, r.cars, r.v, r.line);
        }
      }
      gEnv.hour = h < 0 ? h0 : h;
      if (h < 0) fprintf(stderr, "train: none today\n");
    } else if (c.what == "siren") {
      if (const int i = put >= 0 ? put : hero.veh; i >= 0) cars.v[i].siren = true;
    } else if (c.what == "medic") {
      if (const int i = hero.veh >= 0 ? hero.veh : put; i >= 0) cars.v[i].col = MEDIC;
      for (auto &o : traffic.spot)
        if (o.medic) fprintf(stderr, "ambulance waits at %.0f %.0f yaw %.0f\n", o.p.x, o.p.z, o.yaw * 57.3f);
    } else if (c.what == "ramp") {
      const auto &q = RAMPS[(int)n[0] % JUMP_N];
      vec3 p = q.p - yawDir(q.yaw) * n[1];
      ::W.stream(p, {0, 0, 0}, true);
      player.toFoot(onLand(p + vec3{0, 1, 0}), q.yaw);
      mcam.yaw = cam.yaw = q.yaw;
    } else if (c.what == "crush" && hero.veh >= 0) {
      Vehicle &v = cars.v[hero.veh];
      float full = 0;
      for (float x : {-.35f, -.1f}) dent(v, -1, v.s().seat + vec3{x, v.s().cy + v.s().half.y - v.s().seat.y, 0}, {0, -1, 0}, n[0], full);
    } else if (c.what == "stuntcheck" && recd.count - recd.low > 122) {
      auto tape = std::make_unique<ClipTape>();
      const long end = recd.count - 1;
      const double before = Cost::ms();
      tape->grab(end - std::max(0L, lroundf(clampf(n[0], 0, 30) / DT) - 201), end, nullptr);
      const double grabbed = Cost::ms();
      tape->gather();
      const double gathered = Cost::ms();
      TapeOut out;
      tape->each(out);
      fprintf(stderr, "stuntcheck: %s x %.0f to %.0f z %.0f to %.0f, %ld ticks available, Snap %zu, head %zu, slots %d\n",
              gTown.file.c_str(), gTown.x0, gTown.x1, gTown.z0, gTown.z1, recd.count - recd.low, sizeof(Snap), Recorder::HEAD, Recorder::SLOTS);
      fprintf(stderr, "stuntcheck: %zu ticks, %zu bytes, data %zu tables %zu, grab %.2f gather %.2f pack %.2f ms\n", tape->tick.size(), out.o.size(),
              tape->data.size(), tape->tab.size() * 4, grabbed - before, gathered - grabbed, Cost::ms() - gathered);
      fprintf(stderr, "stuntcheck: %ld to %ld, %ld points, bail %d, %s, heat %.1f health %.2f\n", sk8.last.t0, sk8.last.t1,
              sk8.last.pts, sk8.last.bail, sk8.last.title.c_str(), hero.heat, hero.hp);
      if (n[1]) for (long i = tape->a; i <= end; i += 12) {
        const Snap &s = recd.at(i);
        float reach = 0;
        int people = 0, traffic_ = 0;
        for (vec3 j : s.sk.j) reach = std::max(reach, len(j - s.pos));
        for (auto &q : s.npc) if (q.id >= 0 && len(q.p - s.pos) < 20) people++;
        for (auto &q : s.veh_) if (q.kind >= 0 && len(q.p - s.pos) < 30) traffic_++;
        const VehS *v = s.veh >= 0 ? &s.veh_[s.veh] : nullptr;
        const auto &mark = stunts.ring[i % Recorder::CAP];
        fprintf(stderr, "run %ld mode %d flags %03x clean %d wheels %x near %d+%d at %.2f %.2f %.2f speed %.1f vy %.1f reach %.2f veh %d off %.2f up %.2f slip %.2f move %d\n",
                i, s.mode, s.flags, mark.clean, mark.wheels, people, traffic_, s.pos.x, s.pos.y, s.pos.z, len(s.vel), s.vel.y, reach,
                v ? v->kind : -1, v ? len(v->p - s.pos) : len(s.boardP - s.pos), v ? qrot(v->q, {0, 1, 0}).y : s.up.y,
                v ? dot(flat(s.vel),qrot(v->q,{0,0,1}))/std::max(1.f,len(flat(s.vel))) : 0,
                (int)StuntScore::move(s.mode,s.flags,mark.wheels,s.vel,v ? v->q : quat()));
      }
    } else if (c.what == "sq") {
      if (n[0] == 7 && !std::string(Net::server()).compare(0,15,"ws://127.0.0.1:")) {
        contest.tick();
        int id = contest.rows.empty() ? 0 : contest.rows[0].id;
        auto *a = contest.card(id);
        auto *local = squirrel.order.empty() ? nullptr : &squirrel.local[squirrel.order.front()];
        fprintf(stderr,"contest: on %d share %d name %d fresh %d, busy %s done %s id %d, %zu rows first %d %d pts approved %d mine %d named %d, film %zu, %s\n",
                contest.on(),contest.sharing,contest.named,local && contest.recent(*local),contest.pending.c_str(),contest.done.c_str(),contest.id,
                contest.rows.size(),id,a?a->points:0,a&&a->approved,a&&a->mine,a&&!a->name.empty(),contest.film.find.tape.size(),contest.error.c_str());
        switch ((int)n[1]) {
        case 1: case 2: contest.settings(true,n[1]==2); break;
        case 3: if (local) contest.post(*local); break;
        case 4: contest.list("mine"); break;
        case 5: if (id) contest.watch(id); break;
        case 6: contest.list("day"); break;
        case 7: if (id) contest.remove(id); break;
        case 8: contest.settings(false,false); break;
        }
      }
      if (n[0] == 8) {
        // Exercise replies without touching the account, the phone or the wire.
        Contest test;
        int checks = 0, errors = 0;
        auto check = [&](bool ok) {
          checks++;
          if (!ok) errors++, fprintf(stderr,"sq: check %d failed\n",checks);
        };
        test.seq = 12, test.pending = "settings", test.wantShare = true;
        test.reply(Js::read(R"({"do":"settings","seq":11,"sharing":true,"named":false})"));
        check(test.busy() && !test.sharing);
        test.sent = net.clock-12;
        test.tick();
        check(!test.busy() && !test.error.empty());
        for (auto v : {"true","null","1","truth"}) {
          test.pending = "settings";
          test.reply(Js::read(fmt(R"({"do":"settings","seq":12,"sharing":true,"named":%s})",v)));
          check(!test.busy() && !test.error.empty() && !test.sharing && !test.named);
        }
        test.pending = "settings";
        test.reply(Js::read(R"({"do":"settings","seq":12,"sharing":true,"named":false})"));
        check(test.sharing && !test.named && test.error.empty());
        test.requested = "day";
        std::string good = R"({"id":3,"points":700,"day":20816,"mode":1,"length":46,"links":2,"x":0,"z":0,"name":"","title":"Deck flip","approved":1,"mine":0,"liked":0,"likes":1,"winner":1})";
        auto page = [&](std::string rows) {
          return test.show(Js::read(fmt(R"({"which":"day","today":20816,"day":20816,"page":0,"more":false,"l":[%s]})",rows.c_str())));
        };
        check(page(good) && test.card(3));
        check(!page(good+","+good));
        auto change = [&](std::string key,std::string value) {
          auto copy = good;
          check(!page(copy.replace(copy.find(key),key.size(),value)) && test.card(3));
        };
        change("700","499"), change("700","true"), change("700","1e99");
        change("20816","20815"), change("46","-2"), change("46","81");
        change("Deck flip","bad\\u0000title"), change("approved\":1","approved\":0");
        test.target = 3, test.pending = "like", test.wantLike = true;
        test.reply(Js::read(R"({"do":"like","seq":12,"id":4,"likes":2,"liked":1,"winner":1})"));
        check(!test.error.empty() && test.card(3) && !test.card(3)->liked);
        test.pending = "like";
        test.reply(Js::read(R"({"do":"like","seq":12,"id":3,"likes":2,"liked":1,"winner":1})"));
        check(test.error.empty() && test.card(3) && test.card(3)->liked && test.card(3)->winner);
        test.pending = "like", test.wantLike = false;
        test.reply(Js::read(R"({"do":"like","seq":12,"id":3,"likes":1,"liked":0,"winner":2})"));
        check(!test.error.empty() && test.card(3) && test.card(3)->liked && test.card(3)->winner);
        test.pending = "like";
        test.reply(Js::read(R"({"do":"like","seq":12,"id":3,"likes":1,"liked":0,"winner":0})"));
        check(test.error.empty() && test.card(3) && !test.card(3)->liked && !test.card(3)->winner);
        auto tape = stunts.recent.tape;
        ClipTape::Pocket cut;
        if (cut.read(tape) && test.card(3)) {
          StuntScore score(cut);
          auto &f = cut.frames[score.peak];
          auto &r = test.rows.front();
          r.points = score.points, r.day = cut.env.day, r.mode = cut.mode;
          r.length = ((int)cut.frames.size()-1)/3, r.links = score.links, r.title = score.title(cut);
          r.x = (int)floor(f.x/1000.+.5), r.z = (int)floor(f.z/1000.+.5);
          uint32_t clock = 1;
          memcpy(&tape[7],&clock,4);
          uint32_t sum = cut.sum(tape.data(),tape.size()-4);
          memcpy(&tape[tape.size()-4],&sum,4);
          Packer b;
          b.u8(6), b.u32(3), b.u32(12), b.s += tape;
          test.pending = "watch";
          test.receive(b.s.substr(0,6));
          b.s[5]--;
          test.receive(b.s);
          b.s[5]++;
          check(test.busy() && test.film.find.tape.empty());
          test.receive(b.s.substr(0,b.s.size()-1));
          check(!test.busy() && !test.error.empty() && test.film.find.tape.empty());
          for (int *field : {&r.x,&r.z,&r.mode,&r.points,&r.length,&r.links}) {
            (*field)++;
            test.pending = "watch";
            test.receive(b.s);
            check(!test.error.empty() && test.film.find.tape.empty());
            (*field)--;
          }
          test.pending = "watch";
          test.receive(b.s);
          check(test.error.empty() && test.film.find.tape == tape);
        }
        fprintf(stderr,"sq: %d reply checks, %d errors, film %zu\n",checks,errors,test.film.find.tape.size());
      }
      if (n[0] == 9 && squirrelReplay.on && !squirrelReplay.loading) squirrelReplay.plan(0,true);
      if (n[0] == 1 && !gigs.phone()) nuts.open();
      if (n[0] == 2) stunts.recent.date -= (int)n[1];
      if (n[0] == 3 && !gigs.phone()) squirrel.reset();
      if (n[0] == 4 && !gigs.phone() && nuts.newOne()) {
        // For a full list, put this take on several dates. Never write these.
        squirrel.begin();
        while (squirrel.reading()) squirrel.scan();
        for (int i = 0; i < (int)n[1] && squirrel.vacant() >= 0; i++) {
          auto &c = squirrel.local[squirrel.vacant()];
          c = squirrel.fresh;
          c.find.date -= 1+i;
        }
        squirrel.rank();
      }
      fprintf(stderr,"sq: on %d page %d at %zu/%zu %s, slot %d plays %d, %zu kept %zu days, %d bad, %d busy, disk %d, %s\n",
              nuts.on(),(int)nuts.page,gigs.at,gigs.row.size(),gigs.at < gigs.row.size() ? gigs.row[gigs.at].s.c_str() : "-",
              nuts.slot,nuts.watch,squirrel.order.size(),squirrel.leaders.size(),squirrel.lost,squirrel.busy(),!saves.dir.empty(),squirrel.note.c_str());
      if (n[0] == 5) {
        int errors = 0;
        for (int i : squirrel.order) {
          Squirrel::Clip c;
          auto &a = squirrel.local[i];
          std::string s = a.bytes();
          if (!c.load(s) || c.find.score != a.find.score || c.find.date != a.find.date || c.find.tape != a.find.tape) errors++;
          s[5] ^= 1;
          if (c.load(s) || c.load(s.substr(0,s.size()-1))) errors++;
        }
        int mids = 0;
        for (int d : {Env::dayOf(2026,3,8),Env::dayOf(2026,3,9),Env::dayOf(2026,11,1),Env::dayOf(2026,11,2)}) {
          int h = (mids == 0 || mids == 3) ? 5 : 4;
          time_t midnight = (time_t)d*86400+h*3600;
          if (Stunts::day(midnight-1) != d-1 || Stunts::day(midnight) != d) errors++;
          mids++;
        }
        fprintf(stderr,"sq: %zu round trips, %d midnights, %d errors\n",squirrel.order.size(),mids,errors);
      }
    } else if (c.what == "findcheck") {
      if (n[0]) {
        stunts.mode = -1, stunts.cue = -1, stunts.recent = {};
        stunts.seen = stunts.rejects = stunts.fault = 0;
      } else {
        auto &q = stunts.recent;
        fprintf(stderr,"found: at %ld, %d finds %d rejects (line %d), last %d points at %ld on day %d, %zu bytes, %s\n",
                recd.count,stunts.seen,stunts.rejects,stunts.fault,q.score,q.tick,q.date,q.tape.size(),q.title.c_str());
        ClipTape::Pocket cut;
        if (cut.read(q.tape)) {
          if (cut.clock) {
            int gap = 0, drift = 0;
            for (int i = 1; i < (int)cut.frames.size(); i++) {
              int ms = cut.frames[i].ms;
              gap = std::max(gap,ms-cut.frames[i-1].ms);
              drift = std::max(drift,std::abs(ms-i*1000/30));
            }
            fprintf(stderr,"timing: %d ms, largest gap %d ms, drift %d ms\n",cut.frames.back().ms,gap,drift);
          }
          StuntScore sc(cut);
          fprintf(stderr,"found: %d frames clock %d, %d guests, %d links %d rotations %d hard %d passes, %d..%d..%d\n",
                  (int)cut.frames.size(),cut.clock!=0,(int)cut.others.size(),sc.links,sc.rotations,sc.hard,sc.passes,sc.start,sc.peak,sc.end);
        }
      }
    } else if (c.what == "pocket") {
      using Cut = ClipTape::Pocket;
      long b = (recd.count-1)/12*12, a = b - lroundf(clampf(n[0],1,8)*10)*12;
      double before = Cost::ms();
      std::string data = Cut::gather(a,b);
      double then = Cost::ms();
      Cut cut;
      bool ok = cut.read(data);
      if (net.on() && a >= recd.oldest()) {
        auto start = stunts.ring[a % Recorder::CAP].clock;
        fprintf(stderr,"timing: ");
        for (long i = a; i <= b; i += 4) fprintf(stderr,"%u ",stunts.ring[i % Recorder::CAP].clock - start);
        fprintf(stderr,"\n");
      }
      fprintf(stderr,"pocket: %ld..%ld %zu bytes, %s in %.3f + %.3f ms, %zu frames, %zu cars, %zu people, %zu guests, day %d, online %d\n",
              a,b,data.size(),ok ? "OK" : "rejected",then-before,Cost::ms()-then,cut.frames.size(),cut.traffic.size(),cut.crowd.size(),cut.others.size(),gEnv.day,cut.clock != 0);
      if (!ok && !data.empty()) {
        fprintf(stderr,"pocket: refused line %d\n",cut.fault);
        if (!cut.frames.empty()) {
          auto &f = cut.frames.back();
          fprintf(stderr,"pocket: ms %d flags %x speed %.3f up %.4f bones",f.ms,f.flags,len(f.vel),len(f.up));
          for (int j = 1; j < J_N; j++) fprintf(stderr," %.3f",len(f.sk.j[j]-f.sk.j[PARENT[j]]));
          fprintf(stderr,"\n");
        }
      }
      if (ok) {
        StuntScore sc(cut);
        fprintf(stderr,"judge: %d points, %s, %d links %d rotations %d hard %d passes, %d..%d..%d\n",
                sc.points,sc.title(cut).c_str(),sc.links,sc.rotations,sc.hard,sc.passes,sc.start,sc.peak,sc.end);
        static Snap x,y,z;
        float err = 0, joints = 0, between = 0;
        for (long i = a; i <= b; i += 4) {
          cut.picture((int)(i-a)/4,y);
          auto &s = recd.head(i);
          err = std::max(err,len(y.pos-s.pos));
          for (int j = 0; j < J_N; j++) joints = std::max(joints,len(y.sk.j[j]-s.sk.j[j]));
          if (i > a) {
            mixSnap(z,x,y,.5f);
            between = std::max(between,len(z.pos-recd.head(i-2).pos));
          }
          x = y;
        }
        fprintf(stderr,"pocket: worst error in mm, position %.1f joints %.1f midpoint %.1f\n",1000*err,1000*joints,1000*between);
        if (n[1] == 2) {
          std::vector<double> costs;
          int points = 0;
          for (int j = 0; j < 100; j++) {
            double start = Cost::ms();
            {
              auto bytes = Cut::gather(a,b);
              Cut copy;
              if (copy.read(bytes)) points += StuntScore(copy).points;
            }
            costs.push_back(Cost::ms()-start);
          }
          std::sort(costs.begin(),costs.end());
          fprintf(stderr,"pocket: gather, read and judge %d points, median %.3f ms, p95 %.3f ms, worst %.3f ms, ring %zu bytes\n",
                  points/100,costs[50],costs[94],costs.back(),sizeof(Stunts));
        }
        if (n[1]) {
          int failed = 0, count = 0;
          auto reject = [&](std::string bad) {
            Packer w;
            w.s = bad, w.u32(Cut::sum(bad.data(),bad.size()));
            if (Cut().read(w.s)) fprintf(stderr,"pocket: accepted mutation %d length %zu\n",count,bad.size()), failed++;
            count++;
          };
          for (size_t i = 0; i < data.size()-4; i += 239) reject(data.substr(0,i));
          reject(data.substr(0,data.size()-5));
          reject(data.substr(0,data.size()-4) + "!");
          reject(data+std::string(Cut::LIMIT,0));
          int head = cut.riding() ? 116 : 112;
          for (int i : {0,4,5,6,11,13,26,107,111,head+2,head+14,head+20,head+28,head+30,head+31,head+48}) {
            std::string bad = data.substr(0,data.size()-4);
            bad.replace(i,4,4,i == 11 ? (char)0xff : (char)0x7f);
            reject(bad);
          }
          int stride = cut.mode == PM_BIKE ? 219 : cut.mode == PM_CAR ? 206 : (cut.frames.front().flags & SNF_BOARD) ? 183 : 169;
          if (!cut.traffic.empty() && cut.traffic.size() < Cut::CARS) {
            size_t pos = head + stride*cut.frames.size();
            size_t bytes = 7 + 20*cut.traffic.front().path.size();
            if (pos+bytes+1 < data.size()-4 && (unsigned char)data[pos] == cut.traffic.size()) {
              auto dup = data.substr(0,data.size()-4);
              dup.insert(pos+1,data,pos+1,bytes);
              dup[pos]++;
              reject(dup);
            }
          }
          // Both recorded positions miss. A car crosses a walker between them.
          Packer w;
          w.s = data.substr(0,head+stride*cut.frames.size());
          w.u8(1), w.u8(0), w.u8(1), w.u8(VK_SEDAN), w.u32(0);
          for (int i : {-1,1}) {
            w.v16({4.f*i,0,12},256), w.q16({}), w.u16(0), w.u32(0);
          }
          w.u8(1), w.u8(0), w.u8(1), w.s.append(25,char(0)), w.u8(100);
          for (int j = 0; j < 2; j++) w.v16({0,0,12},256), w.u32(0), w.u16(0);
          w.u8(0);
          reject(w.s);
          std::string wrong = data;
          wrong[15] ^= 1;
          if (Cut().read(wrong)) failed++;
          fprintf(stderr,"pocket: %d bad tapes accepted of %d\n",failed,count+1);
        }
      }
    } else if (c.what == "clipset") {
      clips.wide = n[0] > 0, clips.mark = n[1] > 0, clips.secs = std::max(3, (int)n[2]);
    } else if (c.what == "clipnow") {
      fprintf(stderr, "clipnow: tick %ld at %.0f %.0f, %s, replay %d\n", recd.count - 1, hero.p.x, hero.p.z, ClipTape::standing(recd.now.pos).c_str(), game.mode == Game::REPLAY);
    } else if (c.what == "clipwait") {
      const double t0 = now();
      fprintf(stderr, "clip: the game gave %.2f ms for the last one\n", clips.grabMs);
      while (clips.left > 0) usleep(20000);
      clips.step(0, false, false, false);
      fprintf(stderr, "clip: %s %s, waited %.1f s; loading %.1f, filming %.1f (%.1f ms a picture), packing %.1f\n", clips.say == Clips::SAVED ? "saved" : "not saved,", clips.say == Clips::SAVED ? clips.last.c_str() : clips.news.c_str(), now() - t0, clips.took[0], clips.took[1], clips.took[3], clips.took[2]);
    } else if (c.what == "clipquit") {
      clips.leave();
      fprintf(stderr, "quit with %d clips to be made\n", (int)clips.left);
      fflush(stderr), _exit(0);
    } else if (c.what == "lend") {
      fprintf(stderr, "lend: %s\n", clips.phone.url.empty() ? clipPage.note.c_str() : clips.phone.url.c_str());
      usleep((useconds_t)(n[0] * 1e6));
      fprintf(stderr, "lend: page %d times, clip %d times\n", (int)clips.phone.looked, (int)clips.phone.sent);
    } else if (c.what == "scale") {
      points = n[0];
    } else if (c.what == "meet") {
      const char *f = getenv("GRIDLOCK_MEET");
      if (FILE *o = f ? fopen(f, "a") : nullptr) fputs("here\n", o), fclose(o);
      for (int k = 0, here = 0; f && here < n[0] && k < 1500; k++, usleep(100000))
        if (FILE *q = fopen(f, "r")) {
          here = 0;
          for (int ch; (ch = fgetc(q)) != EOF;) here += ch == '\n';
          fclose(q);
        }
    } else if (c.what == "online") {
      net.token = getenv("GRIDLOCK_TOKEN") ? getenv("GRIDLOCK_TOKEN") : "";
      net.want = (int)n[0];
      net.call();
    } else if (c.what == "say") {
      net.say(fmt("{\"t\":\"say\",\"text\":\"Meet me at \\\"Dundas\\\" no. %d\"}", (int)n[0]));
    } else if (c.what == "press") {
      account.key((int)n[0], true, "") || net.key((int)n[0], true, nullptr), account.key((int)n[0], false, "");
    } else if (c.what == "text") {
      for (size_t i = 0, k; i < c.text.size(); i += k) {
        for (k = 1; i + k < c.text.size() && (c.text[i + k] & 0xc0) == 0x80;) k++;
        account.key(-1, true, c.text.substr(i, k).c_str());
      }
    } else if (c.what == "paste") {
      account.paste(c.text);
    } else if (c.what == "click") {
      for (auto &q : Menu::spots)
        if (q.id == ((int)n[0] == 99 ? 99 : c.text.find(',') + 1 ? 1000 + 32 * (int)n[0] + (int)n[1] : 300 + (int)n[0])) front.mouse = {q.x + q.w * .5f, q.y + q.h * .5f}, front.moved = front.click = true;
    } else if (c.what == "type") {
      net.type();
      for (int k : {128 + 256, 4, 128, 34, 49, 44, 51, 128 + 256, 18, 128, 36}) k > 255 ? net.key(k - 256, true, nullptr) : net.key(k, k != 128, nullptr);  // Hi !
    } else if (c.what == "burgle") {
      burgleWord(n);
    } else if (c.what == "sale") {
      const auto &h = Homes::all()[(int)n[0] % Homes::all().size()];
      const vec3 q = Homes::porch(h);
      ::W.stream(q, {0, 0, 0}, true);
      if (n[1] && !estate.owns((int)n[0])) estate.deeds.push_back(Homes::key(h));
      player.toFoot(q, atan2f(h.door.y - q.z, h.door.x - q.x));
      mcam.yaw = cam.yaw = hero.yaw;
    } else if (c.what == "home") {
      const auto &h = Homes::all()[(int)n[0] % Homes::all().size()];
      int k = (int)n[1];
      for (auto &r : h.room)
        if (vec3 p, way; h.spot(r, p, way) && k-- == 0) {
          const bool bed = r.kind == Kit::HR_BED;
          const vec3 q = h.at(r.d, Kit::Home::fy(r.fl) + .1f, r.right() ? r.z0 + .55f : r.z1 - .55f), d = (bed ? p - way * .9f : p) - q;
          ::W.stream(q, {0, 0, 0}, true);
          player.toFoot(q, atan2f(d.z, d.x));
          mcam.yaw = cam.yaw = hero.yaw;
          fprintf(stderr, "home %s: %s, %.1f m away\n", h.street.c_str(), bed ? "bed" : "toilet", len(flat(d)));
        }
    } else if (c.what == "resave") {  // his game as it is now into place n, for load=n
      const std::string t = Saves::text(saves.take());
      Saves::write(saves.dir, fmt("%d.txt", (int)n[0]), t);
      for (const char *k : {"wrecks", "armies"})
        for (size_t a = t.find(k); a != std::string::npos; a = t.find(k, a + 1)) fprintf(stderr, "resave: %s\n", t.substr(a, t.find('\n', a) - a).c_str());
    } else if (c.what == "load") {
      std::string t(1 << 16, 0);
      FILE *f = fopen((saves.dir + fmt("/%d.txt", (int)n[0])).c_str(), "rb");
      t.resize(f ? fread(&t[0], 1, t.size(), f) : 0);
      if (f) fclose(f);
      SaveData d;
      fprintf(stderr, "load: %s\n", Saves::parse(t, d) ? "read" : "no save");
      if (n[1] > 0) {
        net.save = t, net.sid = "old", saves.on = true, net.phase = Net::IN, net.clock = net.real(), game.come(), net.phase = Net::OFF, net.pretend = true;
        fprintf(stderr, "account: %.0f s played, person %s\n", saves.held.secs, shopping.me.text().c_str());
      } else
        game.load(d, false), saves.begin(d, 0, true);
    } else if (c.what == "rim") {
      if (estate.rings.empty()) return;
      const vec3 m = estate.rings.back(), p = gTown.up(m + yawDir(n[1]) * (Homes::VEIL + n[0]) + vec3{0, CURB, 0});
      ::W.stream(p, {0, 0, 0}, true);
      player.toFoot(Player::freeNear(p, p.y + 2), 0);
      fprintf(stderr, "rim: he %.1f %.1f, veiled %d, middle %.1f from his bed\n", hero.p.x, hero.p.z, estate.veiled(hero.p), len(flat(m - SAFE.p)));
    } else if (c.what == "seen") {
      estate.seen = n[0] > 0;
      fprintf(stderr, "seen %d\n", estate.seen);
    } else if (c.what == "burn") {
      if (put >= 0) cars.v[put].wrecked = true, cars.v[put].health = 0;
    } else if (c.what == "personcheck") {
      personCheck();
    } else if (c.what == "person") {
      if (n[0] > 0) {
        Rng r((uint32_t)n[0] * 7919);
        shopping.me.surprise(r), shopping.dress(0, 0);
      }
      fprintf(stderr, "looks %08x person: %s outfit %d hair %d, worn top %d legs %.2f %.2f %.2f, hair %d, tall %.2f, skirt %d skin %.3f %.3f %.3f trim %.3f %.3f %.3f\n", print(player.look), shopping.me.text().c_str(), shopping.outfit, shopping.hair, player.look.topT, player.look.pants.x, player.look.pants.y, player.look.pants.z, player.look.hairT, player.look.scale, player.look.skirt, player.look.skin.x, player.look.skin.y, player.look.skin.z, player.look.trim.x, player.look.trim.y, player.look.trim.z);
    } else if (c.what == "litter") {  // litter=n: blows up n cars around him, 25 to 60 m away
      for (int i = 0; i < (int)n[0]; i++) {
        const float a = i * 2.4f, l = 25 + 35.f * (i % 8) / 7;
        if (const int k = cars.spawn(VK_SEDAN, onLand(hero.p + vec3{cosf(a) * l, 1, sinf(a) * l}), a, VM_SIM); k >= 0) {
          traffic.stray.push_back({k, cars.v[k].gen, gTime});
          cars.explode(k, DR_PLAYER);
        }
      }
    } else if (c.what == "farshot") {  // does a shell from here stop at the cars that are only drawn, 70 to 250 m away
      const vec3 m = hero.p + vec3{0, 2.2f, 0};
      int seen_ = 0, hit = 0;
      const auto fire = [&](int kind, vec3 p) {
        const vec3 e = p + vec3{0, VEH[kind].cy, 0} - m, d = norm(e);
        const float l = len(e);
        if (seen_ == 60 || l < 70 || l > 250 || W.ray(m, d, l, true) < l - 1) return;
        const vec3 o = m + vec3{0, 1.2f, 0}, g = norm(p + vec3{0, VEH[kind].cy, 0} - o);  // as the tank does it: along the cross first, then from the muzzle to what is there
        seen_++, traffic.harden(o, g, 300);
        hit += carsRay(m, norm(o + g * carsRay(o, g, 300) - m), l + 3) < l + 3;
      };
      for (auto &a : traffic.ag)
        if (a.on && a.car < 0) fire(a.kind, a.p);
      for (auto &k : traffic.spot)
        if (k.in && k.car < 0 && gTime - k.gone >= 900 && len(flat(k.p - hero.p)) < 250) fire(k.kind, k.p);
      fprintf(stderr, "farshot: %d of %d far cars stop a shell\n", hit, seen_);
    } else if (c.what == "lot") {  // to the place with most parked cars around it
      int best = 0;
      vec3 to = hero.p;
      for (size_t i = 0; i < traffic.spot.size(); i += 7) {
        int m = 0;
        for (auto &k : traffic.spot) m += len(flat(k.p - traffic.spot[i].p)) < 60;
        if (m > best) best = m, to = traffic.spot[i].p;
      }
      hero.p = onLand(to + vec3{0, 1, 0});
      fprintf(stderr, "lot: %d spaces within 60 m of %.0f %.0f\n", best, hero.p.x, hero.p.z);
    } else if (c.what == "solid") {  // rays at every kind of vehicle from all around: do they meet its body where the drawn one is
      for (int k = 0; k < VK_N; k++) {
        if (!shelled(k)) continue;
        Mesh m;
        CarModel f;
        CarBuild(k, 1, CarBuild::defOf(k), f).silhouette(m);
        if (gTown.on) CarModel::fit(m, gFit[k]);
        if (k == VK_WORK)
          for (auto &v : m.v) v.p.x += WORK_FWD;
        Vehicle t;
        t.kind = k, t.p = {0, 0, 0}, t.q = {0, 0, 0, 1};
        const VehSpec &q = VEH[k];
        int real = 0, through = 0, air = 0;
        std::string where;
        for (int a = 0; a < 8; a++) {
          const vec3 d = norm(yawDir(a * PI / 4 + .06f) + vec3{0, -.06f, 0}), rt = norm(cross(d, {0, 1, 0})), up = cross(rt, d), mid{0, q.cy, 0};
          int n = 0, miss = 0;
          for (float u = -q.half.x; u <= q.half.x; u += .11f)
            for (float w = -q.half.y; w <= q.half.y; w += .07f) {
              const vec3 o = mid + rt * u + up * w - d * 15.f;
              float best = 30;
              for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
                const vec3 A = m.v[m.i[i]].p, e = m.v[m.i[i + 1]].p - A, g = m.v[m.i[i + 2]].p - A, h = cross(d, g);
                const float D = dot(e, h);
                if (fabsf(D) < 1e-9f) continue;
                const vec3 s = o - A, j = cross(s, e);
                const float x = dot(s, h) / D, y = dot(d, j) / D, z = dot(g, j) / D;
                if (x >= 0 && y >= 0 && x + y <= 1 && z > 0) best = std::min(best, z);
              }
              const bool box = carRay(t, o, d, 30) < 30;
              n += best < 30, miss += best < 30 && !box, air += best >= 30 && box;
            }
          real += n, through += miss;
          where += fmt(" %.0f", 100.f * miss / std::max(1, n));
        }
        fprintf(stderr, "solid %-20s goes through %.1f %%, hits beside it %.1f %%, by side%s\n", q.name, 100.f * through / std::max(1, real), 100.f * air / std::max(1, real), where.c_str());
      }
    } else if (c.what == "volume") {  // volume=everything,radio,rest  0 to 10
      for (int i = 0; i < 3; i++) snd.vol[i] = (int)n[i];
    } else if (c.what == "soundpage") {
      game.mode = Game::PAUSE, front.openPause(), front.go(Front::OPTIONS), front.option(19, 1);
    } else if (c.what == "page") {
      game.mode = Game::PAUSE, front.openPause(), front.go(n[0] > 0 ? (Front::Page)(int)n[0] : Front::PERSON);
    } else if (c.what == "guests") {
      const vec3 f = yawDir(hero.yaw), rt{-f.z, 0, f.x};
      net.phase = Net::IN, net.entered = false;
      for (int i = 0; i < (int)n[0]; i++) {
        const bool fresh = !net.guest.count(i);
        Net::Guest &g = net.guest[i];
        const vec3 p = onLand(hero.p + vec3{0, 1, 0} + rt * ((i < n[0] / 2 ? i - n[0] / 2 : i - n[0] / 2 + 1) * .95f));
        if (fresh) {
          Rng r((uint32_t)(n[1] + i) * 7919);
          Person o;
          o.surprise(r);
          // Exercise the released row in the same scene as full length rows.
          std::string person;
          if (i) person = o.text();
          else if (n[2] > 0) person = "[1,1,1,6,3,2,4,5,7,0,2,1,9,12,4,7,2,1,0,12,6,2,1,1,93]";
          const std::string s = "{\"outfit\":0,\"hair\":0,\"karma\":0" + (person.empty() ? "" : ",\"person\":" + person) + "}";
          Net::dress(g, Js::read(s));
          fprintf(stderr, "guest %d: %s\n", i, s.c_str());
        }
        Net::Pose q;
        q.t = Net::real(), q.p = p, q.mode = PM_FOOT, q.yaw = hero.yaw;
        q.sk = walkSkel(p, q.yaw + .15f * (2.5f - i), 0, 0, 0, 0, false, g.look, i * 7);
        g.was.assign(1, q), g.off = 0, g.heard = Net::real();
      }
    } else if (c.what == "lobby") {
      game.mode = Game::PAUSE, front.openPause(), front.go(Front::ONLINE);
    } else if (c.what == "sky") {  // the real thing
      weather.still = 0, weather.jump = !(n[1] > 0), front.sky = (int)n[0];
    } else if (c.what == "air") {
      weather.still = 2, gEnv.rain = n[0], gEnv.white = n[1], gEnv.fog = n[2], gEnv.cloud = n[3], gEnv.snow = n[4], gEnv.temp = n[5], gEnv.wet = c.n[6] > 0 ? c.n[6] : sat(n[0] * 1.25f), Weather::freeze(gEnv.wet);
    } else if (c.what == "rose") {
      if (n[0] > 0) gear.need(Gear::ROSE);
      gear.wear(Gear::ROSE, !gear.on(Gear::ROSE)), weather.jump = true, shopping.dress(shopping.outfit, shopping.hair);
    } else if (c.what == "pigeons") {  // 1: all of them take fright. 0: how many fly and how long the last has been trying to come down
      int up = 0;
      float late = 0;
      for (auto &q : life.bird) {
        if (n[0] > 0 && q.st == 0) q.scare = .001f;
        if (q.st > 0) up++, late = std::max(late, -q.t);
      }
      fprintf(stderr, "pigeons: %d in the air, longest landing %.1f s, at %.0f %.0f\n", up, late, hero.p.x, hero.p.z);
    } else if (c.what == "deck") {
      gear.take(Gear::DECK, n[0] > 0);
    } else if (c.what == "first" || c.what == "book" || c.what == "figures") {
      stampWord(c);
    } else if (c.what == "things") {  // the page, its tab, the row or card
      game.mode = Game::PAUSE, front.openPause(), front.go(Front::THINGS);
      thingsPage.tab = (int)n[0], (thingsPage.tab == 2 ? thingsPage.stamp : thingsPage.tab ? thingsPage.at : thingsPage.row) = (int)n[1];
    } else if (c.what == "gear") {  // gear=k,on
      gear.need((int)n[0]), gear.take((int)n[0], n[1] >= 0), gear.wear((int)n[0], n[1] > 0), shopping.dress(shopping.outfit, shopping.hair);
    } else if (c.what == "wagon") {
      const Trains::Train *b = nullptr;
      int j = 0;
      float bd = 1e9f;
      for (int i = 0; i < trains.runs; i++)
        for (int k = trains.run[i].locos; k < trains.run[i].n(); k++)
          if (const float d = len(trains.pose(trains.run[i], k).c - hero.p); d < bd) bd = d, b = &trains.run[i], j = k;
      if (b && bd < 400) {
        const Rails::Axes a = Rails::axes(*b, j);
        const vec3 at = a.at({n[1], 0, n[0]});
        player.toFoot(onLand(at + vec3{0, 1.2f, 0}), atan2f(a.f.z, a.f.x)), player.hv = norm(flat(a.f)) * n[2];
        mcam.yaw = cam.yaw = hero.yaw;
        fprintf(stderr, "wagon: car %d of train %d, %.1f m off before, train %.1f m/s, he %.1f %.1f %.1f\n", j, b->id, bd, b->v, hero.p.x, hero.p.y, hero.p.z);
      }
    } else if (c.what == "arm") {
      places.take((int)n[0]);
    } else if (c.what == "newest") {
      bool *const P[] = {&Parts::limit, &Parts::wares, &Parts::cards, &Parts::fair, &Parts::coach, &Parts::freight};
      if (n[0] >= 0 && n[0] < 6) *P[(int)n[0]] = n[1] > 0;
    } else if (c.what == "swim") {  // to the nearest water wide enough
      for (float r = 0, a = 0; r < 600; a += 6 / std::max(r, 6.f), r += .15f) {
        const vec2 q{hero.p.x + cosf(a) * r, hero.p.z + sinf(a) * r};
        bool all = true;
        for (int k = 0; k < 8; k++) all &= gTown.wet(q.x + cosf(k * .785f) * 9, q.y + sinf(k * .785f) * 9);
        if (!all) continue;
        player.toFoot({q.x, gTown.waterAt(q.x, q.y) + 1, q.y}, hero.yaw);
        break;
      }
    } else if (c.what == "bridge") {  // into the water 14 m before the n[0]-th bridge of a street, facing it
      int k = 0;
      vec3 was{1e9f, 0, 0};
      for (auto &l : gMap.lane)
        for (size_t i = 0; i + 1 < l.p.size(); i++) {
          const vec3 a = l.p[i], d = norm(flat(l.p[i + 1] - a)), m = (a + l.p[i + 1]) * .5f, o{-d.z, 0, d.x};
          bool all = true;
          for (float t = -22; t <= 22; t += 2) all &= gTown.wet(m.x + o.x * t, m.z + o.z * t);
          if (!all || len(flat(m - was)) < 60) continue;
          was = m;
          const float up = m.y - gTown.waterAt(m.x, m.z);
          if (n[0] < 0) {
            swimAcross(k++, m, o, up);
            continue;
          }
          if (k++ != (int)n[0]) continue;
          const vec3 way = n[1] ? -o : o, q = m - way * 14.f;
          ::W.stream(q, {0, 0, 0}, true);
          player.toFoot({q.x, gTown.waterAt(q.x, q.z) + .3f, q.z}, atan2f(way.z, way.x));
          mcam.yaw = cam.yaw = hero.yaw;
          if (n[2]) police.person(AR_COP, m, 0, WP_PISTOL);
          fprintf(stderr, "bridge: %d at %.0f %.0f, %.1f m over the water\n", (int)n[0], m.x, m.z, up);
        }
      fprintf(stderr, "bridge: %d in all\n", k);
    } else if (c.what == "border") {  // n[0] m past the border, on the n[1]-th wide road out
      int k = 0;
      for (auto &w : gTown.ways) {
        if (w.rank > 1 || k++ != (int)n[1]) continue;
        size_t i = 1;
        while (i + 1 < w.p.size() && gTown.outside(w.p[i].x, w.p[i].y) < n[0]) i++;
        const vec2 q = w.p[i], d = norm(q - w.p[i - 1]);
        ::W.stream({q.x, 0, q.y}, {0, 0, 0}, true), edge.stream({q.x, 0, q.y}, true);
        player.toFoot({q.x, gTown.lift(q.x, q.y) + 1.2f, q.y}, atan2f(d.y, d.x)), mcam.yaw = cam.yaw = hero.yaw;
        if (const vec2 b = q - d * (n[0] + 500); n[2] > 0) gDash.pin = {b.x, gTown.lift(b.x, b.y), b.y}, gDash.pinOn = true;
        fprintf(stderr, "border: %.0f m past it at %.0f %.0f, of %zu roads\n", gTown.outside(q.x, q.y), q.x, q.y, gTown.ways.size());
      }
    } else if (c.what == "railride") {  // in a vehicle of kind n[0] on the nearest track, along it, or across it with n[1] 1, at n[2] m/s
      float best = 1e9f;
      vec3 a, d;
      for (auto &t : gTown.rail)
        for (size_t i = 1; i < t.p.size(); i++)
          if (const float l = len(flat(t.p[i - 1] - hero.p)); l < best && !t.bridge) best = l, a = t.p[i - 1], d = norm(flat(t.p[i] - a));
      if (n[1] > 0) d = {-d.z, 0, d.x}, a = a - d * 12.f;
      if (n[3] > 0) d = d * -1.f;
      vec3 p = gTown.onLand(a);
      ::W.stream(p, {0, 0, 0}, true);
      p.y = std::max(p.y, ::W.ground(p.x, p.z, p.y + 1).y) + .8f;
      fprintf(stderr, "railride: %.0f m off at %.1f %.1f %.1f\n", best, p.x, p.y, p.z);
      const int i = cars.spawn((int)n[0], p, atan2f(d.z, d.x), VM_SIM);
      if (i >= 0) player.enter(i), cars.v[i].v = d * n[2], gBikes[i].s = n[2];
    } else if (c.what == "railwalk") {  // what stands across the tracks within n[0] m of him, and the height of a driver
      int found = 0;
      float metres = 0;
      std::set<std::pair<int, int>> told;
      for (auto &t : gTown.rail)
        for (size_t i = 1; i < t.p.size(); i++) {
          const vec3 a = t.p[i - 1], e = t.p[i] - a, d = norm(flat(e)), n_{-d.z, 0, d.x};
          if (len(flat(a - hero.p)) > n[0]) continue;
          metres += len(flat(e));
          const vec3 on = gTown.onLand(a);
          ::W.stream(on, {0, 0, 0}, true);
          for (float s = 0; s < len(flat(e)); s += .25f)
            for (float w : {-.9f, -.45f, 0.f, .45f, .9f}) {
              const vec3 q = gTown.onLand(a + e * (s / len(flat(e)))) + n_ * w;
              ::W.near(q.x, q.z, .1f, [&](int, const Solid &k) {
                float u, v;
                if (!k.local(q.x, q.z, u, v, .05f) || k.top(clampf(u, -k.hx, k.hx)) < q.y + .55f || k.y0 > q.y + 2.2f) return false;
                if (!told.insert({(int)floorf(q.x / 4), (int)floorf(q.z / 4)}).second) return false;
                found++;
                fprintf(stderr, "railwalk: at %.1f %.1f %.1f, %.2f to %.2f over the rails, solid %d half %.1f %.1f, prop %s house %d%s\n", q.x, q.y, q.z, k.y0 - q.y, k.top(clampf(u, -k.hx, k.hx)) - q.y, (int)k.t, k.hx, k.hz,
                        k.prop >= 0 ? PROPS[::W.props[k.prop].kind].name : "none", k.house, t.bridge ? ", on a bridge" : "");
                return false;
              });
            }
        }
      fprintf(stderr, "railwalk: %d places in %.0f m\n", found, metres);
    } else if (c.what == "spans") {
      for (size_t w = 0; w < trains.line.size(); w++) {
        const auto &L = trains.line[w];
        float last = -999, first = -999, least = 99;
        const auto tell = [&] {
          if (least < 90) fprintf(stderr, "spans: line %d from %.0f to %.0f of %.0f m at %.0f %.0f, least %.2f m over the rails\n", (int)w, first, last, L.len(), trains.on(L, first).x, trains.on(L, first).z, least);
          least = 99;
        };
        for (float s = 30; s < L.len() - 30; s += 3) {
          const vec3 q = trains.on(L, s);
          if (fmodf(s, 60) < 3) ::W.stream(q, {0, 0, 0}, true);
          const float r = 3 + ::W.ray(q + vec3{0, 3, 0}, {0, 1, 0}, 5);
          if (r > 7.9f) continue;
          if (s - last > 12) tell(), first = s;
          last = s, least = std::min(least, r);
        }
        tell();
      }
    } else if (c.what == "booth") {
      player.toFoot(Fair::stand((int)n[0], 2.2f), Kit::fairFace((int)n[0]) + PI), mcam.yaw = cam.yaw = hero.yaw;
    } else if (c.what == "hand") {
      shopping.handed((int)n[0]);
    } else if (c.what == "bed") {
      player.toFoot(Player::freeNear(SAFE.p + yawDir(SAFE.yaw) * 2.f, SAFE.p.y + 1), SAFE.yaw + PI), mcam.yaw = cam.yaw = hero.yaw;
    } else if (c.what == "cards") {
      if (n[0] < 0) {
        for (vec2 m : {vec2{-7400, 4700}, vec2{-7400, 5200}}) {  // hilltops
          vec2 b = m;
          for (float x = -600; x < 600; x += 10)
            for (float z = -600; z < 600; z += 10)
              if (gTown.lift(m.x + x, m.y + z) > gTown.lift(b.x, b.y)) b = m + vec2{x, z};
          fprintf(stderr, "cards: top at %.0f %.0f, %.1f\n", b.x, b.y, gTown.lift(b.x, b.y));
        }
        for (int i = 0; i < Cards::N; i++) {
          const vec2 q = Cards::place(Cards::card(i));
          hero.p = gTown.up({q.x, .3f, q.y});
          ::W.stream(hero.p, {0, 0, 0}, true);
          cards.seat(i);
          const vec3 a = cards.at[i];
          float s = 0;
          const int l = gMap.nearest(a, &s, {0, 0, 0}, false, 400);
          fprintf(stderr, "cards %d %s: %s %.1f %.1f, %.1f m off, %+.1f over the ground, road %.0f m away, height %.1f, inside %d\n", i, Cards::card(i).name, cards.ready[i] == 1 ? "lies at" : "HAS NO PLACE", a.x, a.z, len(vec2{a.x, a.z} - q), a.y - gTown.lift(a.x, a.z),
                  l < 0 ? 999.f : len(flat(gMap.at(l, s) - a)), gTown.lift(a.x, a.z), ::W.ray(a + vec3{0, .4f, 0}, {0, 1, 0}, 40) < 39);
          {  // from how many sides at 3 and 7 m does somebody standing see it, and can he walk here from a street without a jump
            int see[2] = {}, free_[2] = {};
            for (int j = 0; j < 32; j++) {
              const float r = j < 16 ? 3 : 7, y = (j % 16) * TAU / 16;
              const vec3 b = a + vec3{cosf(y) * r, .5f, sinf(y) * r}, f = Player::freeNear(b, a.y + 1);
              if (len(flat(f - b)) > .6f) continue;
              free_[j / 16]++, see[j / 16] += ::W.ray(f + vec3{0, 1.6f, 0}, norm(a + vec3{0, .15f, 0} - f - vec3{0, 1.6f, 0}), 20, true) > len(a + vec3{0, .15f, 0} - f - vec3{0, 1.6f, 0}) - .25f;
            }
            const int R_ = 80, D = 2 * R_ + 1;
            std::vector<float> h(D * D, -1e9f);
            std::vector<int> q{R_ * D + R_};
            h[q[0]] = a.y;
            bool street = false;
            size_t e = 0;
            for (; e < q.size() && !street; e++) {
              const int c0 = q[e], cx = c0 % D, cz = c0 / D;
              const vec3 at{a.x + cx - R_, h[c0], a.z + cz - R_};
              float s2;
              if (const int l2 = gMap.nearest(at, &s2, {0, 0, 0}, false, 5); l2 >= 0 && len(flat(gMap.at(l2, s2) - at)) < 4) street = true;
              for (int d = 0; d < 4; d++) {
                const int nx = cx + (d == 0) - (d == 1), nz = cz + (d == 2) - (d == 3);
                if (nx < 0 || nz < 0 || nx >= D || nz >= D || h[nz * D + nx] > -1e8f) continue;
                const vec3 dir{float(nx - cx), 0, float(nz - cz)};
                const float y = ::W.ground(at.x + dir.x, at.z + dir.z, at.y + .9f).y;
                if (y - at.y > .5f || at.y - y > 1.2f || ::W.ray(at + vec3{0, .75f, 0}, dir, 1.2f, true) < 1.15f || (gTown.wet(at.x + dir.x, at.z + dir.z) && y < gTown.waterAt(at.x + dir.x, at.z + dir.z) + .5f)) continue;
                h[nz * D + nx] = y, q.push_back(nz * D + nx);
              }
            }
            fprintf(stderr, "cards %d seen from %d of %d at 3 m, %d of %d at 7 m, a street on foot: %s, %d m2 walked\n", i, see[0], free_[0], see[1], free_[1], street ? "yes" : "NO", (int)e);
          }
        }
      } else if (n[1] > 0) {  // cards=k,m: he stands m before tin k
        const int k = (int)n[0];
        const vec2 q = Cards::place(Cards::card(k));
        ::W.stream({q.x, 0, q.y}, {0, 0, 0}, true);
        cards.seat(k);
        vec3 b = cards.at[k];
        float y = 0;
        for (int j = 0; j < 16; j++) {
          y = j * TAU / 16;
          const vec3 at = cards.at[k] - yawDir(y) * n[1];
          if (b = Player::freeNear(at + vec3{0, .5f, 0}, at.y + 1); len(flat(b - at)) < .5f && ::W.clear(b + vec3{0, 1.5f, 0}, cards.at[k] + vec3{0, .3f, 0})) break;
        }
        player.toFoot(b, y), mcam.yaw = cam.yaw = y + .42f, mcam.pitch = .45f;  // a little past him, or he stands before it
      } else cards.have = n[0] >= Cards::N ? (1ull << Cards::N) - 1 : (1ull << (int)n[0]) - 1;
    } else if (c.what == "story") {
      missions.begin((int)n[0], false);
    } else if (c.what == "date") {
      gEnv.day = Env::dayOf((int)n[0], (int)n[1], (int)n[2]);
      if (n[3] > 0) gEnv.hour = n[3];
    } else if (c.what == "heaven") {
      R.night.show = (int)n[0], R.night.force = n[1];
    } else if (c.what == "stands") {
      static const char *N[] = {"sun", "moon", "mercury", "venus", "mars", "jupiter", "saturn"};
      const Heaven::Now &o = heavens();
      fprintf(stderr, "stands: %s %.3f, city light %.3f, moonlight %.3f, eye %.2f of %.2f, sun covered %.3f, moon in shadow %.3f\n", Env::date(gEnv.day, false).c_str(), gEnv.hour, R.night.glow, R.night.moonlight, R.night.faintest,
              R.night.open, o.covered, o.dimmed);
      if (n[0] > 0)
        for (int i = 0; i < Heaven::BODIES; i++) fprintf(stderr, "stands: %s az %.2f up %.2f mag %.1f lit %.0f%%\n", N[i], o.body[i].az, o.body[i].up, o.body[i].mag, o.body[i].lit * 100);
    } else if (c.what == "suns") {
      Env e = gEnv;
      e.real = gTown.on;
      for (int m = 1; m <= 12; m++)
        for (int d : {8, 21}) {
          e.day = Env::dayOf(2026, m, d);
          const vec2 l = Env::daylight(e.day);
          float on = 14;
          while (e.hour = on, !e.lamps()) on += 1 / 60.f;
          const auto at = [&](float h) { const vec3 q = e.sunAt(e.day, h); return fmt("%.0f up %.0f", fmodf(atan2f(q.x, -q.z) * 57.29578f + 360, 360.f), asinf(q.y) * 57.29578f); };
          fprintf(stderr, "suns: 2026-%02d-%02d up %d:%02d down %d:%02d lamps %d:%02d | 9: %s, 13: %s, 17: %s\n", m, d, (int)l.x, (int)(l.x * 60) % 60, (int)l.y, (int)(l.y * 60) % 60, (int)on, (int)(on * 60) % 60, at(9).c_str(), at(13).c_str(), at(17).c_str());
        }
    } else if (c.what == "months") {
      for (int m = 1; m <= 12; m++) {
        int all = 0, wet = 0, white = 0, fog = 0, lies = 0, spells = 0, grey = 0;
        float temp = 0, falls = 0;
        bool was = false;
        for (int y = 2026; y < 2036; y++)
          for (int d = 1; d <= 28; d++)
            for (int h = 0; h < 24; h++) {
              const int day = Env::dayOf(y, m, d);
              const Weather::Sky q = Weather::spell(day, h);
              const bool f = q.fall > .1f;
              all++, wet += f, white += f && q.white > .5f, fog += q.fog > .3f, grey += q.cloud > .6f, spells += f && !was, was = f, temp += q.temp, falls += q.fall;
              if (h % 6 == 0) lies += Weather::depth(day, h) > 2.2f;
            }
        fprintf(stderr, "month %2d: wet %.0f%% (%.1f a day, %.1f h each), of it snow %.0f%%, grey %.0f%%, fog %.1f%%, snow lies %.0f%%, %.1f degrees\n", m, 100. * wet / all, spells / 280., wet / std::max(1., (double)spells), 100. * white / std::max(1, wet), 100. * grey / all, 100. * fog / all, 600. * lies / all, temp / all);
      }
    } else if (c.what == "decks") {
      int on = 0, lost = 0, under = 0, leak = 0;
      for (int id = 0; id < (int)gMap.lane.size(); id++) {
        const Lane &l = gMap.lane[id];
        const TownRoad *r = townOf(l);
        if (!r || r->tunnel()) continue;
        for (float s = 3; s < l.len - 3; s += 4) {
          const vec3 p = gMap.at(id, s);
          const Snow::Level &q = Snow::level(p.x, p.z);
          if (q.deck <= Snow::NONE) continue;
          const bool deck = Snow::road(p.x, p.z, p.y) & Snow::DECK;
          if (r->bridge()) {
            if (on++; !deck && ++lost < 12) fprintf(stderr, "decks: a bridge without ice at %.0f %.0f, lane %.1f, limit %.1f\n", p.x, p.z, p.y, q.deck);
          } else if (p.y < q.deck + 2.2f - 3) {
            if (under++; deck) leak++;
            if (under % 60 == 1) fprintf(stderr, "decks: a road below a bridge at %.0f %.0f, %.1f under it, ice %.2f and up there %.2f\n", p.x, p.z, q.deck + 2.2f - p.y, Snow::ice(p.x, p.z, p.y), Snow::ice(p.x, p.z));
          }
        }
      }
      const double t0 = now();
      int n = 0, sum = 0;
      for (int a = 0; a < 128; a++)
        for (int b = 0; b < 128; b++) sum += Snow::survey({hero.p.x + a * 2 - 128, hero.p.z + b * 2 - 128}).top, n++;
      fprintf(stderr, "decks: %d points on bridges, %d of them without; %d on roads below, %d of them as if on the bridge; %d squares in %.1f ms (%d)\n", on, lost, under, leak, n, (now() - t0) * 1000, sum);
    } else if (c.what == "score") {
      while (!snd.songUp.load(std::memory_order_acquire)) usleep(1000);
      if (FILE *f = fopen((saves.dir + "/score.wav").c_str(), "wb")) {
        const uint32_t rate = (uint32_t)Tape::SR, bytes = (uint32_t)snd.song.size() * 2;
        const uint32_t header[] = {0x46464952, bytes + 36, 0x45564157, 0x20746d66, 16, 0x10001, rate, rate * 2, 0x100002, 0x61746164, bytes};
        std::vector<int16_t> pcm;
        pcm.reserve(snd.song.size());
        for (float x : snd.song) pcm.push_back((int16_t)(clampf(x, -1, 1) * 32767));
        fwrite(header, 4, 11, f), fwrite(pcm.data(), 2, pcm.size(), f), fclose(f);
      }
    } else if (c.what == "sound") {
      const int k = (int)n[0];
      while (!snd.up[k]) usleep(1000);
      if (FILE *f = fopen((saves.dir + fmt("/sound%d.f32", k)).c_str(), "wb")) {
        for (auto &w : snd.bank[k]) fwrite(w.data(), 4, w.size(), f);
        fclose(f);
      }
    } else if (c.what == "told") {
      const Js j = Js::read(n[1] < 0 ? "{\"day\":20812,\"hour\":13,\"sky\":{\"fall\":0,\"cloud\":1,\"temp\":-3,\"wind\":14}}" : fmt("{\"day\":20812,\"hour\":13,\"sky\":{\"fall\":0,\"cloud\":1,\"temp\":-3,\"wind\":14,\"wet\":%.3f}}", n[0]));
      net.sky(j);
      if (!(n[1] > 0)) weather.still = 0, net.sky();
    } else if (c.what == "rink") {
      Snow::rink = n[0] > 0;
    } else if (c.what == "icy") {
      int found = 0, road = 0, bits[3] = {}, k = (int)n[0], thick = 0;
      vec3 at;
      for (float r = 6; r < 400 && !(k >= 0 && found > k); r += 3)
        for (float a = 0; a < TAU && !(k >= 0 && found > k); a += 3 / r) {
          const vec3 p = hero.p + yawDir(a) * r;
          const int q = Snow::road(p.x, p.z);
          if ((q & 15) == Snow::PACKED && !(q & ~15)) continue;
          road++, bits[0] += (q & Snow::DECK) > 0, bits[1] += (q & Snow::STOPS) > 0, bits[2] += (q & Snow::HOLLOW) > 0, thick += Snow::ice(p.x, p.z) > .5f;
          if (k >= 0 && Snow::ice(p.x, p.z) > .9f && (!(n[1] > 0) || q & (int)n[1]) && (!found || len(p - at) > 20)) found++, at = p;
        }
      fprintf(stderr, "icy: of %d looked at %.1f%% on a bridge, %.1f%% where they stop, %.1f%% in a hollow; ice on %.2f%%; ice %.2f %.2f %.2f\n", road, 100. * bits[0] / road, 100. * bits[1] / road, 100. * bits[2] / road, 100. * thick / road, gEnv.ice.x, gEnv.ice.y, gEnv.ice.z);
      if (k >= 0 && found > k) {
        fprintf(stderr, "icy: %.1f %.1f, road %d\n", at.x, at.z, Snow::road(at.x, at.z));
        W.stream(at, {0, 0, 0}, true);
        player.toFoot(onLand(at + vec3{0, .5f, 0}), hero.yaw);
      }
    } else if (c.what == "dries") {  // how long roads stay wet, and what loading a game makes of the hours before against having lived through them
      struct { const char *say; Weather::Sky s; float up, wind; } K[] = {{"sunny 24", {0, 0, 0, .1f, 0, 24}, .9f, 1}, {"grey 24", {0, 0, 0, 1, 0, 24}, .9f, 1}, {"night 16", {0, 0, 0, .3f, 0, 16}, -1, 1}, {"grey 8", {0, 0, 0, 1, 0, 8}, .4f, 1}, {"windy grey 8", {0, 0, 0, 1, 0, 8}, .4f, 2.5f}, {"night 2", {0, 0, 0, .8f, 0, 2}, -1, 1}, {"frost -5", {0, 0, 0, .3f, 0, -5}, -1, 1}};
      for (auto &q : K) fprintf(stderr, "dries: %s: %.1f h\n", q.say, 1 / Weather::drying(q.s, q.up, q.wind));
      const float was = gEnv.hour;
      const int day0 = gEnv.day;
      double off = 0, wet = 0, most = 0;
      int n = 0;
      for (int m = 0; m < 12; m++) {
        gEnv.day = Env::dayOf(2026, 1, 15) + m * 30;
        float w = 0;
        for (int t = 0; t < 8 * 24 * 60; t++) {
          const float h = t / 60.f - 24 * (t / 1440);
          const int d = gEnv.day + t / 1440 - 4;
          const Weather::Sky s = Weather::spell(d, h);
          w = Weather::soak(w, s, gEnv.sunAt(d, h).y, len(breeze(h, d, 0)), 1 / 60.f);
          if (t > 3 * 1440 && t % 97 == 0) {
            const double e = fabs(w - Weather::left(d, h));
            off += e, most = std::max(most, e), wet += w > .02f, n++;
          }
        }
      }
      fprintf(stderr, "dries: wet %.0f%% of the year; loaded against lived: %.3f off on average, %.2f at most\n", 100 * wet / n, off / n, most);
      gEnv.day = day0, gEnv.hour = was;
    } else if (c.what == "grips") {
      const float was = gEnv.snow;
      for (float k : {.4f, .5f, .51f, .6f, .75f, 1.f}) gEnv.snow = k, fprintf(stderr, "snow %.2f: lies %d, road %.3f, lawn %.3f, pavement %.3f\n", k, Snow::lies(), Snow::at(hero.p.x, hero.p.z, SF_ASPHALT, 1, false, 1300).grip, Snow::at(hero.p.x, hero.p.z, SF_GRASS, .6f, false, 1300).grip, Snow::at(hero.p.x, hero.p.z, SF_CONCRETE, 1, false, 1300).grip);
      gEnv.snow = was;
    } else if (c.what == "token") {
      net.token = getenv("GRIDLOCK_TOKEN") ? getenv("GRIDLOCK_TOKEN") : "";
    } else if (c.what == "real") {
      real = true;
    } else if (c.what == "games") {
      if (game.mode != Game::TITLE) game.mode = Game::PAUSE, front.openPause();
      front.openGames();
    } else if (c.what == "game") {
      if (game.mode != Game::TITLE) game.mode = Game::PAUSE, front.openPause();
      front.play = (int)n[0] - 1, front.fresh = n[1] > 0;
    } else if (c.what == "cut") {  // the line breaks, for good with cut=1
      wire0 = getenv("GRIDLOCK_SERVER");
      net.wire.hang(), net.wire.state = Wire::DOWN;
      if (n[0] > 0) setenv("GRIDLOCK_SERVER", "ws://127.0.0.1:1/play", 1);
    } else if (c.what == "mended") {
      setenv("GRIDLOCK_SERVER", wire0.c_str(), 1);
    } else if (c.what == "dump") {
      dump((int)n[0]);
    } else if (c.what == "bye") {
      account.quit();
      net.bye();
    } else if (c.what == "census") {
      int n_[14] = {}, no[14] = {}, far_ = 0, step[5] = {};
      for (int i = 0; i < gTown.nx * gTown.nz; i++)
        for (auto &h : gTown.get(i % gTown.nx, i / gTown.nx).house)
          if (Kit::dwelling(h)) {
            Kit::Home o;
            n_[h.kind]++;
            if (!Kit::homeAt(h, o)) {
              if (no[h.kind]++ % 200 == 0) fprintf(stderr, "census: nobody lives at %.0f %.0f, kind %d\n", h.p[0].x, h.p[0].y, h.kind);
            } else
{
              far_ += gMap.nearest(o.at(0, 0, 0), nullptr, {0, 0, 0}, false, 90) < 0;
              int k = 0;  // which of the places of Homes::wake() is off the road
              for (float d : {4.5f, 3.1f, 2.4f, 1.7f}) {
                const vec3 q = o.at(-d, 0, 0);
                if (!Town::low(gTown.at(q.x, q.z))) break;
                k++;
              }
              step[k]++;
              if (k == 4 && step[4] % 100 == 1) fprintf(stderr, "census: wakes on asphalt at %.0f %.0f\n", o.door.x, o.door.y);
            }
          }
      fprintf(stderr, "census: houses %d (%d not), rows %d (%d not), flats %d (%d not), %d with no lane near; wakes at the usual place %d, nearer %d %d %d, on asphalt %d\n", n_[TB_HOUSE], no[TB_HOUSE], n_[TB_ROW], no[TB_ROW], n_[TB_FLATS], no[TB_FLATS], far_, step[0], step[1], step[2], step[3], step[4]);
    } else if (c.what == "onward") {
      front.settle = 0, estate.asked = true, front.go(Front::HOME), game.mode = Game::PLAY;
    } else if (c.what == "newer") {  // as if version 9.n were offered at the title
      update.version = fmt("9.%d", (int)n[0]), update.phase = Update::THERE;
    } else if (c.what == "title") {
      game.mode = Game::TITLE, front.title = true;
    } else if (c.what == "armed") {
      for (int i = 0; i < (int)n[0]; i++) {
        const vec3 o = hero.p + yawDir(hero.yaw) * 6.f + cross(yawDir(hero.yaw), vec3{0, 1, 0}) * ((i - (n[0] - 1) * .5f) * .85f);
        police.person(AR_SWAT, {o.x, ::W.ground(o.x, o.z, hero.p.y + 1).y, o.z}, hero.yaw, i & 1 ? WP_SMG : WP_PISTOL);
      }
    } else if (c.what == "floor") {
      int k = -1;
      for (int i = 0; i < NPC_N; i++)
        if (const auto &q = life.npc[i]; q.on && q.mode == Life::M_WALK && q.rag < 0 && len(q.p - hero.p) < 60 && (k < 0 || len(q.p - hero.p) < len(life.npc[k].p - hero.p))) k = i;
      if (k < 0) return;
      const vec3 p = life.npc[k].p, f = yawDir(life.npc[k].yaw), side{-f.z, 0, f.x};
      player.toFoot(p + side * 4.5f, atan2f(-side.z, -side.x));
      mcam.yaw = cam.yaw = hero.yaw;
      life.hit(k, p + vec3{0, .6f, 0}, f * n[0], .3f);
      fprintf(stderr, "floor: %d at %.1f %.1f, limp %d\n", k, p.x, p.z, life.npc[k].rag);
    } else if (c.what == "fit") {
      fit();
    } else if (c.what == "weigh") {
      weigh();
    } else if (c.what == "quit") {
      saves.quit();
      fprintf(stderr, "quit: %d writes, page %d, mode %d\n", saves.writes, (int)front.page, (int)game.mode);
    } else if (c.what == "legend") {
      for (auto &r : Menu::spots)
        if (r.id == 200 + (int)n[0]) {
          Input none;
          if (n[1] > 0) {  // drag the land and let go over the switch
            front.mouse = {ink.W * .5f, ink.H * .5f}, front.moved = front.press = true;
            front.steer(none, 0);
          }
          front.mouse = {r.x + r.w * .5f, r.y + r.h * .5f}, front.moved = true;
          if (front.press) front.steer(none, 0);
          front.press = false, front.click = true;
          front.steer(none, 0);
          break;
        }
      fprintf(stderr, "map: off %lx need %lx\n", chart.off, chart.need);
    } else if (c.what == "live") {
      if (game.mode != Game::PAUSE) game.mode = Game::PAUSE, front.openMap(true);
      chart.look = {n[0], n[1]}, chart.mag = chart.magTo = n[2];
    } else if (c.what == "lives") {
      fprintf(stderr, "lives: %s%s, last deed %s of %zu, moved %d, $%ld, bed %.1f %.1f, ride %.1f %.1f, he %.1f %.1f, aim %d %s, map says %s\n", estate.renting ? "rents " : estate.home >= 0 ? "owns " : "first flat", estate.renting ? estate.rent.street.c_str() : estate.home >= 0 ? Homes::all()[estate.home].street.c_str() : "",
              estate.deeds.empty() ? "none" : estate.deeds.back().c_str(), estate.deeds.size(), estate.moved, hero.cash, SAFE.p.x, SAFE.p.z, AT_RIDE.x, AT_RIDE.z, hero.p.x, hero.p.z, (int)estate.aim.kind, estate.aim.h.street.c_str(), chart.flash.c_str());
    } else if (c.what == "jail") {
      hero.busted = true, hero.deadT = 0;
    } else if (c.what == "mend") {
      for (int id : gWrecks.hurt()) Net::mend(id);
    } else if (c.what == "tallwall") {  // the tank (or that kind), n[0] m from the middle of the nearest noise wall panel, facing it; n[1] the kind, n[2] m to its side
      vec2 at{0, 0}, to{1, 0};
      float best = 1e9f;
      for (auto &t : Kit::noiseWalls().in)
        for (auto &q : t) {
          const vec2 d = q.b - q.a, m = (q.a + q.b) * .5f;
          const float l = len(m - vec2{hero.p.x, hero.p.z});
          if (len(d) > 30 && l < best) best = l, at = m, to = norm(vec2{-d.y, d.x});
        }
      ::W.stream({at.x, 0, at.y}, {0, 0, 0}, true);
      float near_ = 1e9f;
      for (auto &q : ::W.props)
        if (q.tall() && !q.broken && len(vec2{q.p.x, q.p.z} - at) < near_) near_ = len(vec2{q.p.x, q.p.z} - at), gTallAt = q.p;
      const vec2 p = vec2{gTallAt.x, gTallAt.z} - to * n[0] + vec2{-to.y, to.x} * n[2];
      fprintf(stderr, "tallwall: panel %.1f m off the middle at %.0f %.0f\n", near_, gTallAt.x, gTallAt.z);
      const int i = cars.spawn(n[1] > 0 ? (int)n[1] : VK_TANK, onLand({p.x, terrainY(p.x, p.y) + 1, p.y}), atan2f(to.y, to.x));
      if (i >= 0) player.enter(i);
    } else if (c.what == "tallshot") {  // a shell there
      cars.blast(gTallAt + vec3{0, 1.2f, 0}, DR_PLAYER, hero.veh);
    } else if (c.what == "mallrail") {  // beside the longest rail of the nearest mall: n[0] 1 on the board along it at n[1] m/s, 0 on foot facing it
      const Rail *q = nullptr;
      for (int i : ::W.railList(hero.p, 60))
        if (const Rail &r = ::W.rails[i]; r.name && !strcmp(r.name, "Mall Railing") && fabsf(r.p[0].y - hero.p.y) < 2 && (!q || r.total > q->total)) q = &r;
      fprintf(stderr, "mallrail: %.1f m long\n", q ? q->total : 0.f);
      if (q) {
        const vec3 d = norm(flat(q->p[1] - q->p[0]));
        vec3 o{-d.z, 0, d.x};
        const vec3 mid = q->p[0] + d * (n[0] > 0 ? 1.f : q->total * .5f);
        if (::W.ground(mid.x + o.x, mid.z + o.z, mid.y).y < mid.y - 2) o = o * -1.f;  // the side with a floor
        hero.p = mid + o * (n[0] > 0 ? .75f : 1.f);
        hero.p.y = ::W.ground(hero.p.x, hero.p.z, mid.y).y;
        hero.yaw = n[0] > 0 ? atan2f(d.z, d.x) : atan2f(-o.z, -o.x);
        hero.look = yawDir(hero.yaw);
        player.hv = {};
        if (n[0] > 0) player.toBoard(), sk8.pos = hero.p, sk8.yaw = hero.yaw, sk8.vel = norm(d - o * tanf(n[2] * PI / 180)) * n[1], sk8.yaw = atan2f(sk8.vel.z, sk8.vel.x);
      }
    } else if (c.what == "wall") {  // the tank, 9 m from the n-th wall about: n[1] 0 a low one, 1 one too high for it, 2 a low one end on
      std::vector<std::pair<float, int>> w;
      for (int i = 0; i < (int)::W.sol.size(); i++) {
        const Solid &q = ::W.sol[i];
        const float d = len(vec2{q.cx, q.cz} - vec2{hero.p.x, hero.p.z}), up = q.yb - terrainY(q.cx, q.cz);
        if (d < 200 && q.thin && q.t == SOL_WEDGE && q.house == -1 && q.prop < 0 && q.hx > 3 && q.hz < .2f && lowWall(q, 1e9f, n[2] == VK_LAV ? .60f : .72f) == (n[1] != 1) && up < 1.3f) w.push_back({d, i});
      }
      std::sort(w.begin(), w.end());
      if (!w.empty()) {
        const Solid &q = ::W.sol[w[(size_t)n[0] % w.size()].second];
        const bool end = n[1] == 2;  // at its end, along it
        const vec2 to = end ? vec2{q.cs, q.sn} : vec2{-q.sn, q.cs}, at = vec2{q.cx, q.cz} - to * (end ? q.hx + 8 : 9.f);
        const float yaw = atan2f(to.y, to.x);
        fprintf(stderr, "wall: %zu, %.2f high at %.0f %.0f\n", w.size(), q.yb - terrainY(q.cx, q.cz), q.cx, q.cz);
        const int i = cars.spawn(n[2] > 0 ? (int)n[2] : VK_TANK, onLand({at.x, terrainY(at.x, at.y) + 1, at.y}), yaw);
        if (i >= 0) player.enter(i);
      }
    } else if (c.what == "pairs") {
      int all[3] = {}, across[3] = {}, close[3] = {}, tight[3] = {};
      for (auto &j : gMap.node)
        for (int a : j.in)
          for (int b : j.in) {
            const Lane &A = gMap.lane[a], &B = gMap.lane[b];
            if (a == b || A.road != B.road || A.against != B.against || !(A.bay ? !B.bay : !B.bay && A.idx < B.idx)) continue;  // b lies to the right of a
            for (int k : A.next)
              for (int q : B.next) {
                const Lane &K = gMap.lane[k], &Q = gMap.lane[q], &X = gMap.lane[K.next[0]], &Y = gMap.lane[Q.next[0]];
                if (&X == &Y || K.turn == 2 || K.turn != Q.turn || X.road != Y.road || X.against != Y.against) continue;
                float d = 99;
                for (float s = 0; s <= K.len; s += .5f)
                  for (float u = 0; u <= Q.len; u += .5f) d = std::min(d, len(flat(gMap.at(k, s) - gMap.at(q, u))));
                const float e = std::min(len(flat(A.p.back() - B.p.back())), len(flat(X.p[0] - Y.p[0])));  // what the roads give them
                const bool cut = Y.bay ? !X.bay : !X.bay && X.idx > Y.idx;
                const int t = K.turn + 1;
                all[t]++, across[t] += cut, close[t] += !cut && d < 2.8f, tight[t] += !cut && d < e - .3f;
                if (cut || d < 2.8f) fprintf(stderr, "pair: %s at %.0f %.0f, turn %d, lanes %d%s and %d%s of %d go on as %d%s and %d%s of %d, %.2f m apart, %.2f at the ends%s%s\n", gTown.text(gTown.road[A.road].name), j.p.x, j.p.z, K.turn, A.idx, A.bay ? "b" : "", B.idx, B.bay ? "b" : "", gMap.laneOf(a), X.idx, X.bay ? "b" : "", Y.idx, Y.bay ? "b" : "", gMap.laneOf(K.next[0]), d, e, cut ? ", ACROSS" : "", gMap.over[A.road * 2 + A.against] ? ", over" : "");
              }
          }
      int told = 0, fit = 0, single = 0;
      for (auto &r : gTown.road) {
        single += (int)r.marks.size();
        for (int d : {0, 1})
          if (const int n = (int)r.arrows[d].size()) told++, fit += n == (d ? r.back : r.fwd) + (r.back && r.mid > 2.5f && r.bay[d]);
      }
      fprintf(stderr, "arrows: %d approaches, on %d of them there are as many lanes as arrows; %d on the way\n", told, fit, single);
      for (int t : {0, 1, 2}) fprintf(stderr, "pairs, turn %d: %d side by side, %d cross each other, %d under 2.8 m, %d closer than at their ends\n", t - 1, all[t], across[t], close[t], tight[t]);
    } else if (c.what == "gaps") {
      for (size_t i = 0; i < gTown.road.size(); i++) {
        const TownRoad &r = gTown.road[i];
        const size_t m = r.p.size();
        for (int e = 0; e < 2; e++) {
          const vec3 q = e ? r.p[m - 1] : r.p[0];
          if (q.y < 1) continue;
          float bd = 99, dy = 0;
          int bi = -1;
          for (size_t k = 0; k < gTown.road.size(); k++)
            for (int f = 0; f < 2; f++) {
              const TownRoad &o = gTown.road[k];
              if ((k == i && f == e) || (f ? o.n1 : o.n0) != (e ? r.n1 : r.n0)) continue;
              const vec3 w = f ? o.p.back() : o.p[0];
              if (const float d = len(flat(w - q)); d < bd) bd = d, dy = w.y - q.y, bi = (int)k;
            }
          if (bd > .3f || fabsf(dy) > .3f) fprintf(stderr, "gap: road %zu %s flags %d end %d at %.0f %.0f up %.1f, next %d %.1f m away and %.1f higher\n", i, gTown.text(r.name), r.flags, e, q.x, q.z, q.y, bi, bd, dy);
        }
        for (int e = 0; e < 2; e++)
          if (const vec3 q = e ? r.p[m - 1] : r.p[0]; q.y > 2.5f) {
            const vec3 d = norm(flat((e ? r.p[m - 2] : r.p[1]) - q));
            fprintf(stderr, "end: %d %zu %d %.1f %.1f %.1f %.3f %.3f %.1f %s\n", e ? r.n1 : r.n0, i, (int)r.bridge(), q.x, q.z, q.y, d.x, d.z, r.hw, gTown.text(r.name));
          }
        for (int e = 0; e < 2 && !r.bridge(); e++) {  // banks that are cut short right behind a bridge
          const vec3 q = e ? r.p[m - 1] : r.p[0], d = norm(flat((e ? r.p[m - 2] : r.p[1]) - q));
          if (q.y < 2.5f) continue;
          for (float s : {-1.f, 1.f}) {
            const vec3 o = vec3{-d.z, 0, d.x} * s;
            float lo = 9, hi = 0;
            for (float w = 0; w < 14; w += 1) {
              const float f = Kit::bankRoom(r, gTown.up(q + d * w) + o * r.hw, o, 1.6f * q.y) / (1.6f * q.y);
              lo = std::min(lo, f), hi = std::max(hi, f);
            }
            if (lo < .6f && hi > .9f) fprintf(stderr, "cut: road %zu %s at %.0f %.0f up %.1f side %.0f %.0f along %.2f %.2f, %.2f to %.2f\n", i, gTown.text(r.name), q.x, q.z, q.y, o.x * 100, o.z * 100, d.x, d.z, lo, hi);
          }
        }
        for (size_t k = 0; k + 1 < m; k++) {
          const vec3 c = (r.p[k] + r.p[k + 1]) * .5f;
          if (c.y < .3f || c.x < gTown.x0 || c.z < gTown.z0 || c.x >= gTown.x1 || c.z >= gTown.z1) continue;
          const auto &in = gTown.roadsIn[(size_t)gTown.iz(c.z) * gTown.nx + gTown.ix(c.x)];
          if (std::find(in.begin(), in.end(), (int)i) == in.end()) fprintf(stderr, "gap: road %zu %s not in the tile of %.0f %.0f\n", i, gTown.text(r.name), c.x, c.z);
        }
      }
    } else if (c.what == "karma") {
      karma.v = n[0];
    } else if (c.what == "church" || c.what == "kitchen") {
      if (const auto *q = Deeds::nearest(c.what == "church" ? 12 : 13)) {
        ::W.stream(Deeds::door(*q), {0, 0, 0}, true);
        const vec3 p = Player::freeNear(gTown.up({q->p.x + n[0], .3f, q->p.y + n[1]}), gTown.lift(q->p.x + n[0], q->p.y + n[1]) + 1.2f);
        player.toFoot(p, PI), mcam.yaw = cam.yaw = PI;
        fprintf(stderr, "%s at %.0f %.0f\n", gTown.text(q->name), p.x, p.z);
      }
    } else if (c.what == "lady") {
      deeds.ladySt = 0;
      for (int k = 0; k < 200 && !deeds.ladySt; k++) deeds.seat();
      if (deeds.ladySt) {
        const vec3 d = norm(flat(deeds.b - deeds.a));
        player.toFoot(onLand(deeds.a - d * 1.6f + vec3{0, 1, 0}), atan2f(d.z, d.x)), mcam.yaw = cam.yaw = hero.yaw;
      }
    } else if (c.what == "kerb") {  // before the nearest bank the plough left that is so high, square to it, with room behind
      float bd = 1e9f, yaw = 0;
      vec3 to;
      for (auto &e : Kit::banksOf(gTown.get(gTown.ix(hero.p.x), gTown.iz(hero.p.z)))) {
        const vec2 m = (e.a + e.b) * .5f, a = m - e.n * std::max(3.f, n[1]), b = m + e.n * 9.f;
        const auto up = [](vec2 q, float h) { return vec3{q.x, gTown.lift(q.x, q.y) + h, q.y}; };
        const float d = len(m - vec2{hero.p.x, hero.p.z});
        if (d > bd || std::min(e.ha, e.hb) < n[0] || gTown.at(a.x, a.y) != TC_ROAD) continue;
        bool ok = true;
        for (float s : {-1.1f, 0.f, 1.1f})
          for (float h : {.5f, 1.2f}) ok &= ::W.clear(up(a + vec2{-e.n.y, e.n.x} * s, h), up(b + vec2{-e.n.y, e.n.x} * s, h));
        if (ok) bd = d, to = up(a, .3f), yaw = atan2f(e.n.y, e.n.x);
      }
      if (bd > 1e8f) return;
      fprintf(stderr, "bank before him at %.0f %.0f yaw %.0f\n", to.x, to.z, yaw * 57.3f);
      player.toFoot(to, yaw);
      mcam.yaw = cam.yaw = yaw;
    } else if (c.what == "rider") {
      gRideGen = put >= 0 ? cars.v[put].gen : 0;
    } else if (c.what == "aside") {
      Listen::aside(n[0], (int)n[1]);
    } else if (c.what == "stoops") {
      int doors = 0, shut = 0, drives = 0, full = 0, wings = 0, shared = 0;
      std::vector<Kit::Drive> strip;
      for (int b = gTown.iz(hero.p.z - 110); b <= gTown.iz(hero.p.z + 110); b++)
        for (int a = gTown.ix(hero.p.x - 110); a <= gTown.ix(hero.p.x + 110); a++)
          for (auto &h : gTown.get(a, b).house) {
            if (!h.plan.style || len(h.p[0] - vec2{hero.p.x, hero.p.z}) > 110) continue;
            vec2 r;
            const vec2 door = Kit::homeDoor(h, &r), out{-r.y, r.x};
            vec3 p{door.x + out.x * 5, 0, door.y + out.y * 5}, n;
            p.y = W.ground(p.x, p.z, terrainY(p.x, p.z) + .5f).y;
            for (int i = 0; i < 400; i++) {
              const vec2 to = door + out * .4f - vec2{p.x, p.z};
              if (len(to) < .12f) break;
              const vec2 d = norm(to) * .03f;
              p.x += d.x, p.z += d.y;
              W.collide(p, .29f, .43f, 1.62f, n);
              p.y = W.ground(p.x, p.z, p.y + .45f).y;
            }
            doors++;
            if (len(door - vec2{p.x, p.z}) > .9f) {
              int who = -1;
              const vec2 d = norm(door - vec2{p.x, p.z}) * .1f;
              vec3 e{p.x + d.x, p.y, p.z + d.y};
              W.collide(e, .29f, .43f, 1.62f, n, -1, &who);
              shut++, fprintf(stderr, "stoops: door at %.1f %.1f, he stands %.1f m off, year %d, prop %d, surface %d, %.2f above him\n", door.x, door.y, len(door - vec2{p.x, p.z}), h.plan.year, who < 0 || W.sol[who].prop < 0 ? -1 : W.props[W.sol[who].prop].kind, who < 0 ? -1 : W.sol[who].surf, who < 0 ? 0 : W.sol[who].yb - p.y);
            }
            for (size_t k = 1; k < h.plan.box.size() && wings < 3; k++)
              if (h.plan.box[k].z1 > h.plan.box[0].z1 + 1 && h.plan.box[k].form == 1) wings++, fprintf(stderr, "stoops: a wing to the street at %.1f %.1f, seen from %.1f %.1f\n", door.x, door.y, door.x + out.x * 14, door.y + out.y * 14);
            Kit::Drive g;
            if (!Kit::houseDrive(h, g)) continue;
            for (auto &o : strip)
              if (len(o.at(3, 0) - g.at(3, 0)) < 5 && dot(o.out, g.out) > .9f && shared++ < 3) fprintf(stderr, "stoops: one strip for two drives at %.1f %.1f, out %.2f %.2f\n", g.at(3, 0).x, g.at(3, 0).y, g.out.x, g.out.y);
            strip.push_back(g);
            drives++;
            for (float s = g.from + .5f; s < g.to; s += .3f) {
              const vec2 q = g.at(s, 0);
              vec3 e{q.x, gTown.lift(q.x, q.y), q.y};
              int who = -1;
              if (W.collide(e, .85f, .3f, 1.4f, n, -1, &who)) {
                full++, fprintf(stderr, "stoops: something on the drive at %.1f %.1f, prop %d, house %d, surface %d, top %.2f, half %.2f\n", q.x, q.y, W.sol[who].prop < 0 ? -1 : W.props[W.sol[who].prop].kind, W.sol[who].house, W.sol[who].surf, W.sol[who].yb - gTown.lift(q.x, q.y), g.half);
                break;
              }
            }
          }
      fprintf(stderr, "stoops: %d doors, %d out of reach; %d drives, %d with something on them\n", doors, shut, drives, full);
    } else if (c.what == "lawn") {  // where the next n m to the east are open grass
      for (float r = 0; r < 120; r += 4)
        for (float a = 0; a < 6.2f; a += .4f) {
          const float x = hero.p.x + cosf(a) * r, z = hero.p.z + sinf(a) * r;
          bool ok = true;
          for (float u = -4; u < n[0] && ok; u += 1.5f)
            for (float w : {-1.2f, 1.2f}) ok &= ::W.groundTown(x + u, z + w, 1e9f).surf == SF_GRASS;
          for (float w : {-1.2f, 0.f, 1.2f}) ok = ok && ::W.clear({x - 3, gTown.lift(x - 3, z + w) + .7f, z + w}, {x + n[0], gTown.lift(x + n[0], z + w) + .7f, z + w});
          if (!ok) continue;
          fprintf(stderr, "lawn at %.0f %.0f\n", x, z);
          player.toFoot(gTown.up({x, .3f, z}), 0);
          mcam.yaw = cam.yaw = 0;
          return;
        }
      fprintf(stderr, "no lawn here\n");
    } else if (c.what == "sport") {
      sportsTry((int)n[0], n[1]);
    } else if (c.what == "slope") {  // where grass (n[1]: a road) climbs by n[0] in a hundred over 14 m, facing up it
      const int on = n[1] > 0 ? SF_ASPHALT : SF_GRASS;
      for (float r = 0; r < 900; r += 6)
        for (float a = 0; a < 6.2f; a += 6 / std::max(6.f, r)) {
          const float x = hero.p.x + cosf(a) * r, z = hero.p.z + sinf(a) * r;
          const vec3 g = gTown.on && ::W.groundTown(x, z, 1e9f).surf == on ? ::W.groundTown(x, z, 1e9f).n : vec3{0, 1, 0}, u = norm(flat(g) * -1.f + vec3{1e-6f, 0, 0});
          if (len(flat(g)) < n[0] * .009f || len(flat(g)) > n[0] * .013f) continue;
          bool ok = true;
          for (float s = -3; s < 14 && ok; s += 1) ok = ::W.groundTown(x + u.x * s, z + u.z * s, 1e9f).surf == on;
          const float up = gTown.lift(x + u.x * 14, z + u.z * 14) - gTown.lift(x, z);
          if (!ok || up < n[0] * .125f || up > n[0] * .16f) continue;
          fprintf(stderr, "slope at %.0f %.0f, %.1f m up over 14 m\n", x, z, up);
          player.toFoot(gTown.up({x, .3f, z}), atan2f(u.z, u.x));
          mcam.yaw = cam.yaw = hero.yaw;
          return;
        }
      fprintf(stderr, "no slope here\n");
    } else if (c.what == "plow") {
      const Traffic::Agent *b = nullptr;
      for (auto &a : traffic.ag)
        if (a.on && ploughs(a.kind, a.col) && (!b || len(a.p - hero.p) < len(b->p - hero.p))) b = &a;
      if (!b) {
        fprintf(stderr, "no snowplow about\n");
        return;
      }
      const vec3 rt{-b->dir.z, 0, b->dir.x}, p = b->p + b->dir * n[0] + rt * n[1], d = b->p - p;
      fprintf(stderr, "snowplow at %.0f %.0f, %.1f m/s, he at %.0f %.0f yaw %.0f\n", b->p.x, b->p.z, b->v, p.x, p.z, atan2f(d.z, d.x) * 57.3f);
      player.toFoot(onLand(p + vec3{0, 1, 0}), atan2f(d.z, d.x));
      mcam.yaw = cam.yaw = hero.yaw;
      traffic.last = hero.p;  // or it starts all over
    } else if (c.what == "swipe") {
      const auto &d = rounds.duty[n[0] > 0];
      if (d.ag < 0 || !traffic.ag[d.ag].on || traffic.ag[d.ag].car < 0) {
        fprintf(stderr, "swipe: no such truck near him\n");
        return;
      }
      const Vehicle &v = cars.v[traffic.ag[d.ag].car];
      player.toFoot(onLand(v.at(v.s().door + vec3{0, 1, 0})), v.yaw() + PI / 2);
      mcam.yaw = cam.yaw = hero.yaw;
      traffic.last = hero.p;
    } else if (c.what == "lamps") {
      const Env env = gEnv;
      const double rail0 = n[0];
      gEnv.live = true, net.rail = rail0;
      if (n[1] > 0) net.skyT = net.real(), net.lamps(0, true);
      const float was = gTime;
      std::vector<std::array<float, 4>> gold(gMap.node.size(), {0, 0, 0, 0});
      std::vector<std::array<int, 4>> had(gMap.node.size(), {-1, -1, -1, -1});
      int snap = 0;
      double away = 0;
      for (int i = 0; i <= 60 * 2400; i++) {
        const bool map = i == 60 * 1000;  // two minutes on the map: his clock stands still, the others' does not
        if (map) away = 120, had.assign(had.size(), {-1, -1, -1, -1});
        gTime = was + i * DT;
        net.skyT = net.real() - i * (double)DT - away, net.tockT = net.real() - (map ? 120 : DT);
        if (!i) net.railT = net.railNow();
        net.tock(DT);
        uint32_t h = 0;
        for (size_t k = 0; k < gMap.node.size(); k++)
          if (gMap.node[k].signal)
            for (int p = 0; p < 4; p++) {
              if (p > 1 && gMap.node[k].arrow[p - 2] <= 0) continue;
              const int g = gMap.light((int)k, p, gTime);
              snap += had[k][p] == SG_GREEN && g == SG_RED, snap += had[k][p] == SG_YELLOW && g == SG_RED && gold[k][p] < 2.2f;
              gold[k][p] = g == SG_YELLOW ? had[k][p] < 0 ? 9 : gold[k][p] + DT : 0, had[k][p] = g, h = h * 31 + g;
            }
        if (i % 18000 == 0 || map) fprintf(stderr, "lamps: %.0f s on, own clock %.1f, off by %.3f s, all lights %08x, went out without a yellow %d\n", i * DT + away, gTime, net.railNow() * 60 / Env::FAST - gTime - gSignals, h, snap);
      }
      gTime = was, gEnv = env;
    } else if (c.what == "apart") {  // the clock of the trains, as if he were online; then the others' goes on by n[1] s while his stands
      if (!gEnv.live) gEnv.live = true, net.rail = n[0], net.skyT = net.real();
      net.skyT -= n[1], net.tockT = 0;
    } else if (c.what == "sweeps") {
      int near_ = 0, open = 0, stand = 0;
      for (auto &q : gMap.swept)
        for (int k : q)
          for (size_t o = 0; o < gMap.lane.size(); o++) {
            const Lane &a = gMap.lane[k], &b = gMap.lane[o];
            if (!b.link || b.turn != 0 || traffic.geo[o].shut || traffic.geo[b.next[0]].left || len(a.p[0] - b.p[0]) > 60) continue;  // who turns left himself is looked after by sweep()
            const vec3 d0 = norm(flat(gMap.lane[q[0]].p[1] - gMap.lane[q[0]].p[0])), d1 = norm(flat(b.p.back() - b.p[0]));
            if (dot(d0, d1) > -.7f) continue;
            float best = 99, at = 0;
            for (float s = 0; s <= a.len; s += .5f)
              for (float u = 0; u <= b.len; u += .5f)
                if (const float w = len(flat(gMap.at(k, s) - gMap.at((int)o, u))); w < best) best = w, at = s;
            if (best > 2.3f) continue;
            near_++;
            bool known = false;
            for (auto &c : traffic.clash[k]) known |= c.o == (int)o;
            if (known) continue;
            open++, stand += k == q[1];
            fprintf(stderr, "sweeps: %s %d comes within %.1f m of the straight %d at %.0f %.0f, %.1f of %.1f m along, nodes %d %d, no clash\n", k == q[1] ? "piece" : k == q[0] ? "in" : "out", k, best, (int)o, gMap.at(k, at).x, gMap.at(k, at).z, at, a.len, a.n0, b.n0);
          }
      int facing = 0, bigs = 0;  // pairs of left turns before each other's nose: all that come near, and those only a bus has to mind
      for (size_t k = 0; k < gMap.lane.size(); k++)
        if (const Lane &l = gMap.lane[k]; l.link && l.turn == -1)
          for (auto &c : traffic.clash[k])
            if (const Lane &o = gMap.lane[c.o]; o.turn == -1 && dot(norm(flat(l.p[1] - l.p[0])), norm(flat(o.p[1] - o.p[0]))) < -.5f) facing++, bigs += c.big;
      if (n[0] > 0)
        for (auto &c : traffic.clash[(int)n[0]]) {
          float best = 99;
          for (float s = 0; s <= gMap.lane[(int)n[0]].len; s += .5f)
            for (float u = 0; u <= gMap.lane[c.o].len; u += .5f) best = std::min(best, len(flat(gMap.at((int)n[0], s) - gMap.at(c.o, u))));
          fprintf(stderr, "sweeps: %d with %d of lane %d, turn %d phase %d: %.1f to %.1f and %.1f to %.1f, merge %d big %d, %.1f m apart, rights %.0f and %.0f\n", (int)n[0], c.o, traffic.geo[c.o].from, gMap.lane[c.o].turn, gMap.lane[c.o].phase, c.a0, c.a1, c.b0, c.b1, c.merge, c.big, best, traffic.geo[(int)n[0]].pr, traffic.geo[c.o].pr);
        }
      fprintf(stderr, "sweeps: %d left turns meet one from the other side, %d of them only as a bus\n", facing, bigs);
      fprintf(stderr, "sweeps: %zu turns changed, %d of their paths near an oncoming straight one, %d of those not in clash, %d in the middle\n", gMap.swept.size(), near_, open, stand);
    } else if (c.what == "rejoin") {
      int all = 0, strict = 0, loose = 0, both = 0;
      Traffic::Agent *a = nullptr;
      for (auto &q : traffic.ag)
        if (q.on && q.car >= 0 && q.st == Traffic::T_DRIVE && q.bus < 0 && !q.rig && VEH[q.kind].cls == VC_CAR) a = &q;
      if (!a) return void(fprintf(stderr, "rejoin: nobody there\n"));
      const Traffic::Agent was = *a;
      Vehicle &v = cars.v[a->car];
      for (size_t i = 0; i < gMap.lane.size() && all < 400; i += 7)
        if (const Lane &l = gMap.lane[i]; !l.link && l.len > 40 && l.n1 >= 0 && !l.next.empty())
          for (float turn : {0.f, .5f, 1.f}) {  // in his lane 10 m before its end, more or less across it
            vec3 d;
            const vec3 p = gMap.at((int)i, l.len - 10, &d);
            const auto set = [&] {
              *a = was;
              v.q = qaxis({0, 1, 0}, -atan2f(d.z, d.x) - turn), v.v = v.w = {0, 0, 0}, v.mode = VM_SIM;
              v.p = p, v.p.y += was.p.y - gMap.at(was.plan[0], was.s, nullptr).y;
            };
            set();
            const bool s_ = traffic.rejoin(*a);
            set();
            const bool l_ = traffic.rejoin(*a, true);
            all++, strict += s_, loose += l_, both += s_ || l_;
          }
      fprintf(stderr, "rejoin: %d cars set 10 m before a junction: back at once %d, loosely %d, one or the other %d\n", all, strict, loose, both);
    } else if (c.what == "day") {
      gEnv.day += (int)n[0];
    } else if (c.what == "world") {  // as if he had joined others, whose clock says so; below 0: back home
      static Env was;
      if (n[0] < 0) return net.pretend = false, net.home(), void((gEnv = was, gEnv.live = false));
      if (!gEnv.live) was = gEnv;
      net.pretend = true;
      net.wall = (was.day + n[1]) * 24. + n[0], net.skyT = net.real(), net.sky();
      fprintf(stderr, "world: day %d hour %.2f\n", gEnv.day, gEnv.hour);
    } else if (c.what == "heap" && hero.veh >= 0) {
      const Rounds::Set *o = nullptr;
      for (auto &q : rounds.set)
        if (q.shown && q.n > 2 && (!o || len(q.p - hero.p) < len(o->p - hero.p))) o = &q;
      if (!o) return;
      Vehicle &v = cars.v[hero.veh];
      const vec3 p = o->p - o->along * n[0];
      const float yaw = atan2f(o->along.z, o->along.x);
      v.p = onLand(p + vec3{0, 1, 0}), v.q = qaxis({0, 1, 0}, -yaw), v.v = o->along * n[1], v.w = {0, 0, 0};
      hero.p = v.p, mcam.yaw = cam.yaw = yaw, traffic.last = hero.p;
      fprintf(stderr, "heap: %d things at %.0f %.0f\n", o->n, o->p.x, o->p.z);
    } else if (c.what == "prop") {
      gShown.clear();
      hero.weapon = (int)clampf(n[0], 0, WP_N - 1);
      hero.has[hero.weapon] = true;
      if (hero.weapon >= WP_PISTOL) hero.ammo[hero.weapon] = 60;
      player.board = true, player.onBack = false, player.stow = player.stowT = 0;
      gear.take(Gear::DECK, n[1] > 0);
      player.deckOut = n[1] == 2;
    } else if (c.what == "notch") {
      for (int &q : hero.ammo) q = std::max(q, 60);
      std::fill(hero.has, hero.has + WP_N, true);
      const int was = hero.weapon;
      game.in.wheel = n[0], player.turnedT = 0, player.arms(game.in, 0), game.in.wheel = 0;
      fprintf(stderr, "notch: weapon %d to %d\n", was, hero.weapon);
    } else if (c.what == "customshop") {
      const vec3 f = yawDir(CustomShop::at.yaw), q = CustomShop::at.p + f * n[0];
      player.toFoot(q + vec3{0, .2f, 0}, CustomShop::at.yaw + (n[1] > 0 ? 0 : PI)), mcam.yaw = CustomShop::at.yaw + PI;
      fprintf(stderr, "customshop at %.1f %.1f yaw %.2f\n", CustomShop::at.p.x, CustomShop::at.p.z, CustomShop::at.yaw);
    } else if (c.what == "wears" && hero.veh >= 0) {  // n[0]: one of the looks below; n[1]: its paint
      static const uint8_t w[][Custom::N] = {{0}, {1, 0, 0, 0, 1, 1}, {0, 7, 0, 0, 0, 0, 0, 1, 44, 12, 0, 0, 5, 1, 0, 11, 1}, {2, 0, 4, 1, 0, 0, 0, 5, 50, 20, 2, 0, 1, 2, 5}, {3, 12, 0, 0, 2, 249, 0, 0, 0, 0, 0, 0, 7, 2, 0, 0, 1}, {0, 7, 0, 0, 0, 0, 0, 7, 44, 12, 0, 0, 9, 1, 6}, {5, 6, 1, 7, 3, 12, 2, 0, 0, 0, 0, 0, 3, 3, 6, 12}, {1, 148, 0, 0, 0, 0, 0, 4, 2, 5, 2, 0, 10, 2, 0, 12}, {0, 1, 2, 148, 0, 0, 0, 2, 44, 12, 1, 1, 6, 0, 1, 0, 1}, {1, 180, 0, 0, 4, 1, 0, 3, 3, 1, 0, 2, 2, 2, 249, 0, 0}, {4, 5, 0, 0, 5, 250, 1, 6, 12, 7, 0, 1, 8, 1, 0, 12, 2}, {2, 84, 3, 7, 0, 0, 0, 0, 0, 0, 0, 0, 4, 1, 251}, {5, 7, 0, 0, 0, 0, 0, 1, 44, 12, 0, 0, 4, 1, 0, 12}, {0, 12, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1}};
      Custom k;
      memcpy(k.v, w[(int)n[0] % (int)(sizeof w / sizeof *w)], Custom::N);
      if (n[1] > 0) k.v[Custom::PAINT] = (uint8_t)n[1];
      k.mend();
      Vehicle &v = cars.v[hero.veh];
      v.kit = (int16_t)gKits.of(k);
      if (k.v[Custom::PAINT]) v.col = Custom::colour(k.v[Custom::PAINT]);
      missions.wear(v.own, k, v.col);
    } else if (c.what == "worn") {
      for (size_t i = 0; i < missions.owns.size(); i++) fprintf(stderr, "worn %zu: kind %d %06x %s\n", i, missions.owns[i].first, missions.owns[i].second, i < missions.dress.size() ? missions.dress[i].hex().c_str() : "");
      if (hero.veh >= 0) fprintf(stderr, "worn: sits in kind %d own %d kit %d %s, $%ld, page %d\n", cars.v[hero.veh].kind, cars.v[hero.veh].own, cars.v[hero.veh].kit, gKits.at(cars.v[hero.veh].kit).hex().c_str(), hero.cash, (int)front.page);
    } else if (c.what == "honest") {  // what is shady, and how near it comes to a real garage
      float best = 1e9f;
      std::string who;
      const auto see = [&](vec3 p, const std::string &s) {
        for (auto &g : Kit::garages())
          if (const float d = len(flat(p - g.p)); d < best) best = d, who = s;
      };
      const auto tell = [&](const char *what) { fprintf(stderr, "honest: nearest %s %s, %.0f m\n", what, who.c_str(), best), best = 1e9f, who.clear(); };
      for (auto &q : SPRAY) see(q.p, q.name);
      tell("spray shop");
      for (auto &q : PICKS) see(q.p, std::to_string(q.kind));
      see(STALL[0].p, STALL[0].name), see(MOTORS.p, MOTORS.name), see(WANTED.p, WANTED.name);
      tell("weapon or dealer");
      for (int m = 0; m < DEF_N; m++) see(DEF[m].at, DEF[m].name);
      tell("story job");
      for (auto &q : RACES)
        if (!q.gate.empty()) see(q.gate[0], q.name);
      tell("start of a race");
      for (auto &q : RACES)
        for (vec3 g : q.gate) see(g, q.name);
      tell("gate of a race");
      const Vehicle *v = missions.cur == Missions::VIGIL ? missions.veh(0) : nullptr;
      if (v) see(v->p, v->name()), tell("suspect");
      else fprintf(stderr, "honest: no suspect\n");
      if (hero.veh >= 0) fprintf(stderr, "honest: the car he sits in is %s\n", missions.his(cars.v[hero.veh]) ? "his" : "somebody's");
    } else if (c.what == "own" && hero.veh >= 0) {
      Vehicle &v = cars.v[hero.veh];
      missions.owns.push_back({v.kind, 0x8a1c1c}), missions.dress.resize(missions.owns.size()), v.own = (int16_t)(missions.owns.size() - 1);
      missions.bought_.push_back(v.gen), v.health = n[0] > 0 ? n[0] : v.health, v.fireT = n[1];
    } else if (c.what == "cash") {
      hero.cash = (long)n[0];
    } else if (c.what == "shop") {  // n[1] m from its door, in the car he drives or on foot
      const Shopping::Door *at = nullptr;
      shopping.mid.x = 1e9f, shopping.look_(hero.p);
      for (auto &d : shopping.door)
        if (d.sells == (char)n[0] && (n[2] <= 0 || d.week) && (!at || len2(d.p - hero.p) < len2(at->p - hero.p))) at = &d;
      Shopping::Door far_, o;
      if (!at)  // none here: the nearest of the whole city
        for (int j = 0; j < gTown.nz; j++)
          for (int i = 0; i < gTown.nx; i++)
            for (auto &h : gTown.get(i, j).house)
              for (auto &s : h.shop)
                if (Shopping::doorOf(h, s, o) && o.sells == (char)n[0] && (!at || len2(o.p - hero.p) < len2(far_.p - hero.p))) far_ = o, at = &far_;
      if (!at) {
        fprintf(stderr, "no such shop here\n");
        return;
      }
      const vec3 p = at->p + yawDir(at->yaw) * std::max(.6f, n[1]);
      fprintf(stderr, "shop %s at %.0f %.0f\n", at->title(), p.x, p.z);
      if (hero.veh >= 0)
        cars.v[hero.veh].p = onLand(p + vec3{0, 1, 0}) + vec3{0, .5f, 0}, cars.v[hero.veh].v = {0, 0, 0};
      else
        player.toFoot(onLand(p + vec3{0, 1, 0}), at->yaw + PI), mcam.yaw = at->yaw + PI;
    } else if (c.what == "bank" && n[0] < 0) {
      for (int j = 0; j < gTown.nz; j++)
        for (int i = 0; i < gTown.nx; i++)
          for (auto &h : gTown.get(i, j).house)
            for (auto &s : h.shop) {
              Shopping::Door o;
              if (!Shopping::doorOf(h, s, o) || o.sells != 'm') continue;
              const vec3 p = Player::freeNear(onLand(o.p), o.p.y + 1.2f);
              fprintf(stderr, "      {%.1ff, %.1ff, \"%s\"},  // %c %d\n", o.p.x, o.p.z, gTown.text(s.name), s.trade, (int)gTown.at(p.x, p.z));
            }
    } else if (c.what == "bank") {
      const auto &L = Bank::all();
      for (int i = 0; i < (int)L.size(); i++) {
        if ((int)n[0] != i && n[0] < 900) continue;
        shopping.mid.x = 1e9f, shopping.look_({L[i].x, 0, L[i].z});
        const Shopping::Door *at = nullptr;
        for (auto &d : shopping.door)
          if (d.sells == 'm' && (!at || len(vec2{d.p.x - L[i].x, d.p.z - L[i].z}) < len(vec2{at->p.x - L[i].x, at->p.z - L[i].z}))) at = &d;
        if (!at) {
          fprintf(stderr, "bank %d: no door\n", i);
          continue;
        }
        const vec3 p = onLand(at->p + yawDir(at->yaw) * std::max(.6f, n[1]) + vec3{0, 1, 0});
        ::W.stream(p, {0, 0, 0}, true);
        fprintf(stderr, "bank %d %s: door %.1f off the list, moved %.2f, ground %d\n", i, at->title(), len(vec2{at->p.x - L[i].x, at->p.z - L[i].z}), len(flat(Player::freeNear(p, p.y + 1.2f) - p)), (int)gTown.at(p.x, p.z));
        player.toFoot(p, at->yaw + PI), mcam.yaw = cam.yaw = hero.yaw;
      }
    } else if (c.what == "bankset") {
      bank.has[0] = (long)n[0], bank.has[1] = (long)n[1], bank.rest = n[2];
    } else if (c.what == "turn") {
      Bank::turned = (int)n[0];
    } else if (c.what == "work") {  // n[0] below 0: is each of them ground to stand on, and out of reach of a shop?
      const auto &L = Work::jobs();
      for (size_t i = 0; i < L.size(); i++) {
        if (n[0] >= 0 && (int)n[0] != (int)i) continue;
        const vec3 p = Work::at(L[i]);
        ::W.stream(p, {0, 0, 0}, true);
        shopping.mid.x = 1e9f, shopping.look_(p);
        float shop = 1e9f;
        for (auto &d : shopping.door) shop = std::min(shop, len(flat(d.p - p)));
        fprintf(stderr, "work %zu %s at %.1f %.1f: moved %.2f, ground %d, a shop at %.1f\n", i, L[i].what, p.x, p.z, len(flat(Player::freeNear(p, p.y + 1.2f) - p)), (int)gTown.at(p.x, p.z), shop);
        if (n[0] >= 0) player.toFoot(p + vec3{0, .1f, 0}, 0);
      }
    } else if (c.what == "clock") {
      fprintf(stderr, "clock: live %d, %s of %s, hour %.5f day %d utc %.1f, trains %.4f of %d, rain %.2f fog %.2f, $%ld, shifts %d on %d, prayed %d\n", gEnv.live, Env::clock(gEnv.hour).c_str(), Env::date(gEnv.day).c_str(), gEnv.hour, gEnv.day, gEnv.utc,
              gEnv.railHour(), gEnv.railDay, gEnv.rain, gEnv.fog, hero.cash, work.shifts, work.day, deeds.prayed);
      const std::string all = Saves::text(saves.take());
      if (n[0] > 0) {
        FILE *f = fopen((net.dir + fmt("/clock%d.txt", (int)n[0])).c_str(), "w");
        if (f) fputs(all.c_str(), f), fclose(f);
      }
      fprintf(stderr, "  save:");
      for (size_t a = 0, b; (b = all.find('\n', a)) != std::string::npos; a = b + 1)
        if (const std::string s = all.substr(a, b - a); !s.find("hour ") || !s.find("day ") || !s.find("prayed ") || !s.find("shift") || !s.find("weather ") || !s.find("cash ")) fprintf(stderr, " %s,", s.c_str());
      fprintf(stderr, "\n");
    } else if (c.what == "kill") {
      hero.hp = 0, hero.dead = true, hero.deadT = 0;
    } else if (c.what == "leave") {  // as LEAVE THIS WORLD; leave=1 cuts the line instead
      if (n[0] > 0) net.wire.hang(), net.wire.state = Wire::DOWN;
      else net.leave(false);
    } else if (c.what == "hours") {  // of every shop about; n[0] m: only so near
      shopping.mid.x = 1e9f, shopping.look_(hero.p);
      int no;
      for (auto &d : shopping.door)
        if (const float l = len(flat(d.p - hero.p)); l < (n[0] > 0 ? n[0] : 150))
          fprintf(stderr, "hours %.0f m %s %c: %s | %s\n", l, d.title(), d.sells ? d.sells : '-', d.week ? d.week->now(gEnv.day, gEnv.hour).c_str() : gEnv.live || !Shopping::shut(d.sells, gEnv.hour, no) ? "not known, open" : "not known, closed", d.week ? d.week->all().c_str() : "");
    } else if (c.what == "cop") {  // a patrol car so far ahead
      const int i = cars.spawn(VK_POLICE, onLand(hero.p + yawDir(hero.yaw) * n[0] + vec3{-sinf(hero.yaw), 0, cosf(hero.yaw)} * n[1] + vec3{0, 1, 0}), hero.yaw, VM_SIM);
      if (i >= 0) put = i, cars.v[i].driver = DR_COP, cars.v[i].v = yawDir(hero.yaw) * n[2];
    } else if (c.what == "officer") {  // on foot
      police.person(AR_COP, hero.p + yawDir(hero.yaw) * n[0] + vec3{-sinf(hero.yaw), 0, cosf(hero.yaw)} * n[1], hero.yaw + PI, WP_PISTOL);
    } else if (c.what == "tree") {  // his vehicle before the nearest tree of a kind, 0 street, 1 young, 2 grown; so far off, so fast
      int best = -1;
      float bd = 1e9f;
      if (n[0] < 3)
        for (size_t i = 0; i < ::W.props.size(); i++) {
          const Prop &q = ::W.props[i];
          if (q.broken || !(n[0] < 0 ? q.kind == (n[0] < -13 ? PR_BB_DIGITAL : n[0] < -12 ? PR_BB_POLE : n[0] < -11 ? PR_BB_FRAME : n[0] < -10 ? (q.kind == PR_BOARD_S ? PR_BOARD_S : PR_BOARD) : n[0] < -9 ? PR_PRICE : n[0] < -8 ? PR_MAILBOX : n[0] < -7 ? PR_BIKERACK : n[0] < -6 ? PR_PUMP : n[0] < -5 ? PR_FENCE : n[0] < -4 ? PR_LAWNSIGN : n[0] < -3 ? PR_SIGNAL : n[0] < -2 ? PR_NAMEPOST : n[0] < -1 ? PR_SHELTER : PR_BUSPOLE) : n[0] < 1 ? q.kind >= PR_TREE_A && q.kind <= PR_TREE_C : n[0] < 2 ? q.kind >= PR_YARD && q.kind <= PR_YARD_END : q.kind >= PR_BIG && q.kind <= PR_BIG_END)) continue;
          if (const float d = len(q.p - hero.p); d < bd && d > 4) bd = d, best = (int)i;
        }
      if (best >= 0 && n[0] < -7 && n[0] > -9.5f) {
        const Prop &q = ::W.props[best];
        const vec3 o{-sinf(q.yaw), 0, cosf(q.yaw)};
        player.toFoot(q.p + o * 1.6f + vec3{0, .1f, 0}, atan2f(-o.z, -o.x));
        return;
      }
      if (best < 0 || hero.veh < 0) {
        fprintf(stderr, "no such tree\n");
        return;
      }
      tree = best;
      Vehicle &v = cars.v[hero.veh];
      const Prop &q = ::W.props[best];
      float yaw = 0;
      for (float a = 0; a < 6.28f; a += .2f)
        if (::W.clear(q.p - yawDir(a) * (n[1] + v.s().half.x * 2) + vec3{0, 1, 0}, q.p - yawDir(a) * .6f + vec3{0, 1, 0})) {
          yaw = a;
          break;
        }
      v.p = q.p - yawDir(yaw) * (n[1] + v.s().half.x);
      v.p.y = q.p.y + .05f;
      v.q = qaxis({0, 1, 0}, -yaw);
      v.v = yawDir(yaw) * n[2];
      v.w = {};
      fprintf(stderr, "tree: %s %.1f m tall, %s at %.0f km/h\n", PROPS[q.kind].name, PROPS[q.kind].h, v.s().name, n[2] * 3.6f);
    } else if (c.what == "bank") {  // to the foot of the nearest raised road at least so high, facing it
      float bd = 1e9f, yaw = 0;
      vec3 to;
      for (auto &r : gTown.road)
        for (size_t i = 0; i + 1 < r.p.size(); i++) {
          const vec3 m = (r.p[i] + r.p[i + 1]) * .5f, d = norm(flat(r.p[i + 1] - r.p[i])), o{-d.z, 0, d.x};
          if (std::min(r.p[i].y, r.p[i + 1].y) < n[0] || (r.bridge() && m.y > 1.4f) || len(flat(m - hero.p)) >= bd) continue;
          bd = len(flat(m - hero.p));
          to = flat(m) + o * (r.hw + 1.6f * m.y + 3);
          yaw = atan2f(-o.z, -o.x);
        }
      if (bd > 1e8f) return;
      ::W.stream(to, {0, 0, 0}, true);
      player.toFoot(gTown.up(to + vec3{0, .3f, 0}), yaw);
      mcam.yaw = cam.yaw = yaw;
    } else if (c.what == "station") {
      vec2 to{1e9f, 1e9f};
      const auto far_ = [&](vec2 q) { return len(q - vec2{hero.p.x, hero.p.z}); };
      for (auto &q : gTown.poi)
        if (q.kind == 1 && far_(q.p) < far_(to)) to = q.p;
      ::W.stream({to.x, 0, to.y}, {0, 0, 0}, true);
      player.toFoot(gTown.up({to.x, 1, to.y}), 0);
    } else if (c.what == "garage") {
      player.toFoot(AT_RIDE + yawDir(YAW_RIDE + 2.2f) * 7.f, YAW_RIDE + 2.2f - PI);
      mcam.yaw = cam.yaw = hero.yaw;
      ::W.stream(hero.p, {0, 0, 0}, true);
    } else if (c.what == "resume") {
      const int i = std::max(0, saves.newest());
      game.load(saves.place[i].d, false), saves.begin(saves.place[i].d, i, true);
    } else if (c.what == "grades") {
      struct Hill { float len, pct, worst; vec3 p; float yaw; int road; };
      std::vector<Hill> h;
      for (auto &l : gMap.lane) {
        if (l.link || l.idx || l.len < 150 || l.road < 0) continue;
        const vec3 a = l.p[0], e = l.p.back(), d = norm(flat(e - a));
        const float L = len(flat(e - a));
        if (L < l.len * .995f) continue;
        const float up = gTown.lift(e.x, e.z) - gTown.lift(a.x, a.z);
        float worst = 0;
        for (float s = 0; s < L; s += 10) {
          const vec3 q = a + d * s;
          worst = std::max(worst, fabsf(gTown.lift(q.x, q.z) - gTown.lift(a.x, a.z) - up * s / L));
        }
        h.push_back({L, up / L * 100, worst, a, atan2f(d.z, d.x) * 57.3f, l.road});
      }
      const auto tell = [&](const char *w) {
        for (int k = 0; k < 8 && k < (int)h.size(); k++) fprintf(stderr, "grades %s: %s %.0f m at %.1f %%, off a line by %.1f m, from %.0f %.0f yaw %.0f\n", w, gTown.road[h[k].road].name >= 0 ? gTown.text(gTown.road[h[k].road].name) : "?", h[k].len, h[k].pct, h[k].worst, h[k].p.x, h[k].p.z, h[k].yaw);
      };
      std::sort(h.begin(), h.end(), [](auto &a, auto &b) { return a.len / (1 + 6 * fabsf(a.pct) + 6 * a.worst) > b.len / (1 + 6 * fabsf(b.pct) + 6 * b.worst); }), tell("level");
      std::sort(h.begin(), h.end(), [](auto &a, auto &b) { return a.pct > b.pct; }), tell("steep");
    } else if (c.what == "vr") {  // vr=yaw,pitch,roll,ahead,up,right,wide: the head in degrees and centimetres, points across an eye (0: 1440)
      Headset &q = visor.set;
      if (!q.fake) q.fake = true, views.vr = 1, visor.recentre();
      const quat head = qmul(qmul(qaxis({0, 1, 0}, -c.n[0] * PI / 180), qaxis({0, 0, 1}, c.n[1] * PI / 180)), qaxis({1, 0, 0}, c.n[2] * PI / 180));
      if (!q.w || c.n[6] > 0) q.w = c.n[6] > 0 ? (int)c.n[6] : 1440, q.h = q.w * 11 / 10, q.fullW = q.w, q.fullH = q.h;
      for (int i = 0; i < 2; i++) q.eye[i] = {vec3{c.n[3], c.n[4], c.n[5]} * .01f + qrot(head, {0, 0, i ? .032f : -.032f}), head, i ? -.92f : -1.28f, i ? 1.28f : .92f, -1.28f, 1.05f};  // about what a Quest 3 shows
      if (visor.again) visor.where();  // the middle is where the first one looks
    } else if (c.what == "screens") {  // screens=i,v: line i of Views::all() is v
      auto all = views.all();
      *all[(size_t)clampf(c.n[0], 0, all.size() - 1)].v = (int)c.n[1];
    } else if (c.what == "manual") {
      sim.manual = true;
    } else if (c.what == "arcade") {
      sim.on = false;
    } else if (c.what == "lane") {
      float at;
      vec3 d;
      const int l = gMap.nearest(hero.p, &at, yawDir(hero.yaw), false, 60);
      if (l >= 0) {
        const vec3 p = gMap.at(l, at, &d);
        player.toFoot(p + vec3{-d.z, 0, d.x} * n[1], atan2f(d.z, d.x));
        mcam.yaw = cam.yaw = hero.yaw;
        if (n[2] > 0 && gMap.lane[l].n1 >= 0) {  // Start the take in the right part of the normal signal cycle.
          const float atLight = gTime + n[2];
          for (int dt = 0; dt < 180; dt++)
            if (gMap.lamp(gMap.lane[l], atLight + dt - 4) == SG_GREEN && gMap.lamp(gMap.lane[l], atLight + dt + 4) == SG_GREEN) {
              gSignals += dt;
              fprintf(stderr, "signals: advanced %d s for green at %.1f s\n", dt, n[2]);
              break;
            }
        }
        fprintf(stderr, "lane of %s, %.0f m left, %.0f km/h\n", gTown.on && gTown.road[gMap.lane[l].road].name >= 0 ? gTown.str[gTown.road[gMap.lane[l].road].name].c_str() : "a road", gMap.lane[l].len - at, gMap.lane[l].spd * 3.6f);
      }
    } else if (c.what == "busstop") {
      if (hero.veh >= 0 && missions.cur == Missions::BUS) {
        Vehicle &v = cars.v[hero.veh];
        if (n[0] > 0) missions.busNext((int)n[0]);
        const vec3 d = missions.mark[1], p = missions.mark[0] - d * (v.s().door.x + 24);
        ::W.stream(p, {0, 0, 0}, true);
        v.q = qaxis({0, 1, 0}, -atan2f(d.z, d.x));
        v.p = onLand(p + vec3{0, 1.5f, 0}) + vec3{0, .8f, 0};
        v.v = d * 7.f, v.w = {0, 0, 0};
        const auto &b = missions.bus;
        fprintf(stderr, "bus: %s, stop %d %s, aboard %d on %d off %d, ease %.2f, earned %ld\n", b.name.c_str(), b.stop, b.stops[b.stop].name.c_str(), b.aboard, b.on, b.off, b.ease, missions.shift);
      }
    } else if (c.what == "stall") {
      const TownStalls *b = nullptr;
      const auto mid = [](const TownStalls &w) { return w.p + w.u * ((w.n / 2 + .5f) * w.W) + w.v * (w.D * .5f); };
      const vec2 h{hero.p.x, hero.p.z};
      for (auto &w : gTown.stalls)
        if (w.n > 5 && (!b || len(mid(w) - h) < len(mid(*b) - h))) b = &w;
      if (b) {
        const vec2 q = mid(*b);
        player.toFoot(onLand({q.x, gTown.lift(q.x, q.y) + 1, q.y}), atan2f(b->v.y, b->v.x));
        mcam.yaw = cam.yaw = hero.yaw;
      }
    } else if (c.what == "ads") {
      if (n[0] == 2) ads.list();
      if (n[0] < 2) ads.force = (int)n[0];
      for (size_t i = 0; n[0] == 3 && i < ads.board.size(); i++) {
        const Ads::Board &b = ads.board[i];
        const vec3 f = yawDir(b.yaw), u{-f.z, 0, f.x};
        const float w = (b.kind ? Kit::MW : Kit::BW) * .5f + .1f, y = b.kind ? Kit::MY : Kit::BY;
        ::W.stream(b.p, {0, 0, 0}, true);
        std::string bad;
        for (float o : {-2.5f, -.85f, 0.f, .85f, 2.5f})
          if (b.kind ? o == 0 : o != 0)
            if (const vec3 p = b.p + u * o; Town::low(gTown.at(p.x, p.z)) ? gTown.at(p.x, p.z) != TC_LOT && gTown.at(p.x, p.z) != TC_GRAVEL : gTown.at(p.x, p.z) == TC_WATER) bad += fmt(" post %.1f on ground %d;", o, (int)gTown.at(p.x, p.z));
        for (float o : {-w, w})
          if (const vec3 p = b.p + u * o; gTown.at(p.x, p.z) == TC_ROAD) bad += fmt(" end %.1f over a road;", o);
        for (int s = 0; s < b.faces; s++) {
          float near_ = 99;
          for (float o : {-w, -w * .5f, 0.f, w * .5f, w}) near_ = std::min(near_, ::W.ray(b.p + u * o + f * (s ? -.5f : .5f) + vec3{0, y + 1.5f, 0}, f * (s ? -1.f : 1.f), 30));
          if (near_ < 12) bad += fmt(" face %d has a wall %.1f m before it;", s, near_ + .5f);
        }
        if (b.gone) bad += " NO ROOM;";
        for (auto &q : ::W.props)
          if (const vec3 d = flat(q.p - b.p); !q.broken && q.kind < PR_COUNT && PROPS[q.kind].h > y && !(Kit::isBoard(q.kind) && len(d) < .5f) && fabsf(dot(d, f)) < .9f && fabsf(dot(d, u)) < w + .2f) bad += fmt(" %s in it;", PROPS[q.kind].name);
        if (!bad.empty()) fprintf(stderr, "board %s:%s\n", b.name.c_str(), bad.c_str());
      }
    } else if (c.what == "shot") {
      const float to = hero.veh >= 0 ? cars.v[hero.veh].yaw() : hero.yaw, y = to + n[0] * PI / 180 - (n[4] ? copysignf(PI / 2, n[4]) : 0), up = n[1] * PI / 180;
      const vec3 o = hero.p + yawDir(to + PI / 2) * n[4] + vec3{0, n[4] ? 1.1f : 1.5f, 0}, f = yawDir(y) * cosf(up) + vec3{0, sinf(up), 0};
      for (int i = 0; i < std::max(1, (int)n[2]); i++) player.bullet(o, norm(f + holes.r.dir() * (n[3] * PI / 180)), 90, .22f, DR_PLAYER, -1);
    } else if (c.what == "wound") {  // one bullet of his pistol, from 4 m off, into whoever stands nearest
      int b = -1;
      float bd = 60;
      for (int i = n[0] ? NPC_N : 0; i < NPC_ALL; i++)
        if (const float d = len(life.npc[i].p - hero.p); life.npc[i].on && life.npc[i].rag < 0 && d < bd) bd = d, b = i;
      if (b >= 0) {
        const vec3 at = life.npc[b].p + vec3{0, 1.2f, 0}, f = yawDir(hero.yaw);
        player.bullet(at - f * 1.5f, f, 90, .35f, DR_PLAYER, -1);
        woundOf = b, fprintf(stderr, "wound at %.1f: %s %d hp %.2f\n", gTime, b >= NPC_N ? "officer" : "passer-by", b, life.npc[b].hp);
      }
    } else if (c.what == "paved") {  // to the nearest place with nothing but asphalt within n[0] m
      const float R = n[0] ? n[0] : 25;
      bool done = false;
      for (float d = 0; d < 6000 && !done; d += 12)
        for (float w = 0; w < TAU && !done; w += 12 / std::max(d, 12.f)) {
          const vec3 q = hero.p + vec3{cosf(w) * d, 0, sinf(w) * d};
          bool all = true;
          for (float x = -R; x <= R && all; x += 5)
            for (float z = -R; z <= R && all; z += 5)
              if (x * x + z * z <= R * R) {
                const TownClass t = gTown.at(q.x + x, q.z + z);
                all = t == TC_LOT || t == TC_ROAD || t == TC_APRON;
              }
          if (all) done = true, player.toFoot(onLand({q.x, gTown.lift(q.x, q.z) + 1, q.z}), hero.yaw), fprintf(stderr, "paved: %.0f %.0f, %.0f m off\n", q.x, q.z, d);
        }
    } else if (c.what == "corner") {
      const std::string a = c.text.substr(0, c.text.find(',')), b = c.text.substr(c.text.find(',') + 1);
      std::map<int, int> at;
      for (auto &q : gTown.road)
        if (q.name >= 0)
          for (int k = 0; k < 2; k++)
            if (std::string(gTown.text(q.name)).find(k ? b : a) != std::string::npos) at[q.n0] |= 1 << k, at[q.n1] |= 1 << k;
      for (auto &q : at)
        if (q.second == 3) fprintf(stderr, "corner %s: %.1f %.1f%s\n", c.text.c_str(), gMap.node[q.first].p.x, gMap.node[q.first].p.z, gMap.node[q.first].signal ? ", signals" : "");
    } else if (c.what == "lanes") {
      for (size_t i = 0; i < gMap.lane.size(); i++) {
        const Lane &l = gMap.lane[i];
        if (l.link || len(flat(l.p.back() - hero.p)) > n[0]) continue;
        const TownRoad *r = gTown.on ? &gTown.road[l.road] : nullptr;
        if (getenv("PATHS"))
          for (int k : l.next) {
            fprintf(stderr, "path %d turn %d slowest %.1f:", k, gMap.lane[k].turn, traffic.geo[k].vmin);
            for (auto &p : gMap.lane[k].p) fprintf(stderr, " %.1f,%.1f", p.x, p.z);
            fprintf(stderr, "\n");
          }
        fprintf(stderr, "lane %zu of %s (road %d%s, turning lanes %d %d), idx %d%s, %.0f m, ends at %.1f %.1f, junction %d%s, phase %d%s%s:", i, gMap.road[l.road].name, l.road, l.against ? " back" : "", r ? r->left[l.against] : 0, r ? r->right[l.against] : 0, l.idx, l.bay ? " bay" : "", l.len, l.p.back().x, l.p.back().z, l.n1, gMap.node[l.n1].signal ? " with lights" : "", l.phase, traffic.geo[i].halt ? ", stop sign" : "", traffic.geo[i].tight ? ", tight" : "");
        for (int k : l.next) fprintf(stderr, " %s>%d%s by %d", gMap.lane[k].turn == 1 ? "right" : gMap.lane[k].turn == 0 ? "on" : gMap.lane[k].turn == 2 ? "round" : "left", gMap.lane[k].next[0], traffic.geo[k].shut ? " shut" : "", k);
        fprintf(stderr, "\n");
      }
    } else if (c.what == "repair") {
      for (auto &q : cars.v)
        if (q.on && len(q.p - hero.p) < n[0]) Places::mend(q);
    } else if (c.what == "holes") {
      holes.tell();
      if (n[0] > 0) holes.clear();
    } else if (c.what == "fell") {
      int k = -1;
      for (auto &t : ::W.tile)
        if (t->state == Tile::LIVE)
          for (int i = t->prop0; i < t->prop0 + t->nprop; i++)
            if (const Prop &q = ::W.props[i]; !q.broken && q.kind == (int)n[0] && (k < 0 || len(q.p - hero.p) < len(::W.props[k].p - hero.p))) k = i;
      if (k >= 0) fprintf(stderr, "fell: %s at %.1f %.1f yaw %.0f\n", PROPS[::W.props[k].kind].name, ::W.props[k].p.x, ::W.props[k].p.z, ::W.props[k].yaw * 57.3f);
      if (k >= 0) topple(k, ::W.props[k].p + vec3{0, .5f, 0}, yawDir(hero.yaw) * -1.f, 9, yawDir(hero.yaw) * 9.f, DR_PLAYER);
    } else if (c.what == "lineup") {
      std::string row = c.text;
      std::replace(row.begin(), row.end(), ',', ' ');
      if (!folk(row.c_str())) fprintf(stderr, "play: cannot read lineup %s\n", row.c_str());
    } else if (c.what == "loadout") {
      const int i = (int)n[0];
      if (i >= 0 && i < (int)gShown.size()) {
        Look &l = gShown[i].l;
        l.hold = (int)clampf(n[1], 0, 2), l.bag = (int)clampf(n[2], 0, 4);
        l.seed = (int)clampf(n[3], 0, 99), l.bagC = rgb(0x574031);
      }
    } else if (c.what == "outfit") {
      const int i = (int)n[0];
      if (i >= 0 && i < (int)gShown.size()) {
        Look &l = gShown[i].l;
        if (n[1]>=0) {
          l.topT = (int)clampf(n[1],0,6);
          l.shirt = false, l.stripes = l.topT==6;
          l.wear &= ~(WR_TIE | WR_APRON | WR_BADGE | WR_VEST | WR_HOOD);
        }
        if (n[2]>=0) l.legT = (int)clampf(n[2],0,4), l.skirt=false, l.wear &= ~WR_SHORTS;
        if (n[3]>=0) l.pat = (int)clampf(n[3],0,12);
        if (n[4]>=0) l.hatT = (int)clampf(n[4],0,10), l.hat=l.pants;
      }
    } else if (c.what == "haircut") {
      const int i = (int)n[0];
      if (i >= 0 && i < (int)gShown.size()) {
        Look &l = gShown[i].l;
        l.hairT = (int)clampf(n[1], 0, Person::count(Person::HAIR)-1);
        l.hair = rgb(Person::hairs()[(int)clampf(n[2], 0, Person::count(Person::HAIRC)-1)]);
      }
    } else if (c.what == "gesture") {
      const int i = (int)n[0], g = (int)n[1];
      if (i >= 0 && i < (int)gShown.size() && g >= -1 && g < HP_N) gShown[i].gesture = g;
    } else if (c.what == "model") {
      const int i = (int)n[0];
      const auto sep = c.text.find(',');
      if (sep == std::string::npos || i < -1 || i >= (int)gShown.size()) return;
      if (i >= 0 && c.text.find(',', sep + 1) == std::string::npos && n[1] >= 0) {
        gShown[i].l = cast((int)n[1], false);
        return;
      }
      const Person p = Person::read(Js::read("[" + c.text.substr(sep + 1) + "]"));
      if (!p.made()) fprintf(stderr, "play: cannot read model %s\n", c.text.c_str());
      else if (i < 0) shopping.me = p, shopping.dress(0, 0);
      else gShown[i].l = p.own(), p.body(gShown[i].l);
    } else if (c.what == "rocket" && !gShown.empty()) {
      const int first = std::max(0, int(n[0])), step = std::max(1, int(n[1])), actor = int(n[2]);
      const int count = (int)gShown.size(), cols = int(n[3]);
      const vec3 f = yawDir(gShown[0].n.yaw), right = cross(f, {0, 1, 0});
      const vec3 centre = (gShown.front().n.p + gShown.back().n.p) * .5f;
      const bool use = actor >= 1 && actor <= 4 && rocketCast.load() && (actor == 4 || actor <= int(rocketCast.actor.size()));
      int nv = 0, ni = 0, total = 0;
      for (int i = 0; i < count; i++) {
        Shown &o = gShown[i];
        if (cols > 0) {
          o.keepPace = true;
          const float x = i % cols - (cols - 1) * .5f, z = i / cols - ((count - 1) / cols) * .5f;
          o.n.p = centre + right * (x * 1.15f + .26f * sinf(i * 3.7f)) - f * (z * 1.38f + .24f * sinf(i * 1.8f));
          o.n.p.y = ::W.ground(o.n.p.x, o.n.p.z, gTown.lift(o.n.p.x, o.n.p.z) + .5f).y;
        }
        if (!use || i < first || (i - first) % step) continue;
        o.rig = actor == 4 ? (total + std::max(0, int(n[4]))) % int(rocketCast.actor.size()) : actor - 1;
        o.rigTime = i * 2.13f;
        auto &a = rocketCast.actor[o.rig];
        nv += (int)a.points.size(), ni += (int)a.index.size(), total++;
      }
      fprintf(stderr, "rocket: %d of %d adults, %d bones, %d vertices, %d triangles\n", total, count, total * RocketCast::N, nv, ni / 3);
    } else if (c.what == "street") {  // no traffic within r m; the tow truck, its cars and what is parked stay
      const Vehicle *a = Trades::of(trades.bed), *b = Trades::of(trades.cargo), *d = Trades::of(trades.called), *w = Trades::wrecker();
      for (auto &o : cars.v)
        if (o.on && o.id != hero.veh && &o != a && &o != b && &o != d && &o != w && o.mode != VM_PARKED && len(o.p - hero.p) < n[0]) cars.remove(o.id);
    } else if (c.what == "clear") {
      for (auto &o : cars.v)
        if (o.on && o.id != hero.veh && len(o.p - hero.p) < n[0] && (n[1] == 0 || o.mode != VM_PARKED)) cars.remove(o.id);
    } else if (c.what == "free") {
      gStory = false;
      if (n[0] > 0) police.crookT = 1e9f;
      if (missions.cur >= 0) missions.quit("");
    } else if (c.what == "rain")
      gEnv.rain = n[0], gEnv.wet = n[1] > 0 ? n[1] : n[0];
    else if (c.what == "heat")
      n[0] > 0 ? police.crime(n[0], (int)n[0], hero.p, true) : police.clear();
    else if (c.what == "handset") {
      if (game.mode == Game::REPLAY || squirrelReplay.on) game.endReplay();
      front.go(Front::HOME), game.mode = Game::PLAY;
      riding.end(), riding.stop = -1, busPage.stopIt();
      busPage.on = busPage.wants = false;
      gigs.reset(Gigs::FIRST, 0, 0, 0);
      gigs.r = Rng((uint32_t)n[0]);
      missions.failT = missions.restT = 0;
      handset = Handset();
      handset.loadMail();
      gDash.line.clear(), gDash.lineT = 0, missions.call.clear();
      hud.phoneRoom = 0, hud.phoneKeys = hud.phoneBack = hud.phoneWrite = hud.phoneOffer = false;
    } else if (c.what == "phonecheck" && recd.count - recd.low > 2) {
      static Snap frame;
      recd.sample(recd.count - 2.5 - n[0] / DT, frame);
      const auto *j = frame.sk.j;
      const vec3 h = j[J_HAR], palm = j[J_PMR] - h;
      fprintf(stderr, "phonecheck: mode %d lift %.3f fold %.3f grip %.4f wrist error %.4f face %.2f sounds %.4f %.4f %.4f\n", frame.mode, frame.phoneLift, frame.phoneFold, len(palm),
              len(h - HandsetWorld::target(frame.sk, frame.mode == PM_CAR, frame.phoneFold)), dot(norm(palm), norm(j[J_HEAD] - h)), snd.loud[SX_BUZZ], snd.loud[SX_HINGE], snd.loud[SX_TAP]);
      fprintf(stderr, "phonecheck: bus %d list %d row %zu, page %s at %zu of %zu, pin %d, stamps %zu\n", riding.on, riding.open, riding.at,
              gigs.title.c_str(), gigs.at, gigs.row.size(), gDash.pinOn, stamps.pending.size());
      fprintf(stderr, "phonecheck: offers %zu orders %zu pad %d capture %d speed %.1f hand %d yaw %.3f look %.2f fire %d aim %d writing %d letters %zu scroll %d fade %.2f\n",
              gigs.offer.size(), gigs.job.size(), pads.on, pads.at.phone, len(hero.v), hero.veh >= 0 && cars.v[hero.veh].in.hand, mcam.yaw, mcam.freeT,
              game.in.down[K_FIRE], game.in.down[K_AIM], friends.writing(), net.typed.size(), handset.scroll, places.dark());
      if (n[1] > 0) {
        const size_t busy = hud.busy.size(), base = ink.vb.size();
        const double start = Cost::ms();
        for (int j = 0; j < 200; j++) {
          ink.vb.resize(base), hud.busy.resize(busy);
          handset.draw();
        }
        fprintf(stderr, "phonecheck: %.3f ms CPU to draw the handset in %zu vertices\n", (Cost::ms() - start) / 200, ink.vb.size() - base);
        ink.vb.resize(base), hud.busy.resize(busy);
      }
      if (n[1] > 1 && recd.count > recd.oldest() + 122) {
        auto source = std::make_unique<ClipTape>(), copy = std::make_unique<ClipTape>();
        ClipTape &tape = *source, &back = *copy;
        tape.grab(recd.count - 1, recd.count - 1, nullptr);
        tape.gather();
        TapeOut out;
        tape.each(out);
        TapeIn input{out.o.data(), out.o.data() + out.o.size()};
        back.each(input);
        int same = 0, lit = 0, half = 0;
        for (const auto &tick : back.tick) {
          const Snap &s = recd.head(back.a + same);
          if (tick.head + Recorder::HEAD > back.data.size() || memcmp(&s, &back.data[tick.head], Recorder::HEAD)) break;
          lit += s.phoneLift > .9f;
          half += s.phoneFold > 0 && s.phoneFold < 1;
          same++;
        }
        fprintf(stderr, "phonecheck: clip tape read %d, %d of %zu heads identical, %d raised, %d folding\n", input.ok, same, tape.tick.size(), lit, half);
      }
    } else if (c.what == "storycall") {
      stories.init();
      for (int i : stories.rows()) {
        const auto *ch = stories.next(i);
        if (ch && ch->call && stories.book()[i]->key == c.text)
          missions.phone(Stories::id(i, std::max(0, ch->who)), ch->call);
      }
    } else if (c.what == "inbox" && net.wire.state == Wire::IDLE && !net.again) {
      if (n[0] == 1 && net.phase == Net::OFF) {
        net.phase = Net::LOBBY;
        friends.there = true;
        friends.card = {{"0000000000000001", "Nico", "Downtown", true, 2},
                        {"0000000000000002", "Sasha", "Old North", true},
                        {"0000000000000003", "Lou", "", false}};
        friends.hear(Js::read(R"({"t":"text","ref":"0000000000000001","text":"Meet at the bridge? I saved you a seat."})"));
      } else if (n[0] == 2 && friends.who == "Nico") {
        friends.card[0].fresh = 0;
        friends.add(false, "Still coming?", 244);
        friends.add(true, "Just got off the 13.", 186);
        friends.add(false, "Meet at the bridge? I saved you a seat.", 12);
      } else if (!n[0] && net.phase == Net::LOBBY) {
        friends.close(), friends = Friends(), net.phase = Net::OFF;
      }
    } else if (c.what == "buspole" || c.what == "busseat") {
      for (const auto &s : townStops())
        if (s.of >= 0 && transit.stop[s.of].code == (n[0] > 1 ? (int)n[0] : 1501)) {
          BusTake::stand(s);
          break;
        }
      if (c.what == "busseat") {
        for (int i = 0; i < 60 * 90; i++) {
          game.advance(1 / 60.f, true);
          if (riding.on) {
            if (riding.does != Riding::WALK && riding.bus() && !riding.bus()->here) break;
            continue;
          }
          for (auto &q : buses.run)
            if (q.on && q.to() && !q.to()->last && Riding::car(q) && len(traffic.ag[q.ag].p - hero.p) < 65) {
              const Vehicle &bus = *Riding::car(q);
              hero.p = bus.at({5, .44f, .5f});
              riding.enters(q, bus);
              break;
            }
        }
        fprintf(stderr, "busseat: aboard %d at %.0f %.0f\n", riding.on, hero.p.x, hero.p.z);
      }
    } else if (c.what == "mail") {
      if (n[0] < 0) {
        stories.load({}), work.shifts = 0, work.last = 0;
        handset.loadMail();
      } else if (!n[0]) handset.mail.delay = 0;
      const auto &m = handset.mail;
      const auto &r = gigs.regular;
      fprintf(stderr, "mail: %zu texts, new %d cover %.1f wait %.1f town %d at %d, job %d story %d heat %.1f stamps %zu line %zu big %zu, cash $%ld earned $%ld rating %.2f shifts %d, pin %d at %.1f %.1f, regular %s %u taken %d trip %u\n",
              m.texts.size(), m.unread, m.cover, m.delay, m.town, m.at, missions.cur, !!stories.run_, hero.heat, stamps.pending.size(), gDash.line.size(), gDash.big.size(),
              hero.cash, gigs.earned, gigs.rating, work.shifts, gDash.pinOn, gDash.pin.x, gDash.pin.z, r.name.c_str(), r.seed, r.taken, gigs.job.empty() ? 0u : gigs.job.front().seed);
      for (auto &a : m.texts) fprintf(stderr, "mail: %s [%s] %s | %s\n", a.from.c_str(), a.when.c_str(), a.words.c_str(), a.reply.c_str());
    } else if (c.what == "gigstars") {
      gigs.rating = n[0];
      gigs.clearChoices();
    } else if (c.what == "gig") {
      gigs.clearChoices();
      gigs.as = (int)n[0], gigs.nextT = 0, missions.restT = 0;
      if (n[1] == 1) gigs.rating = 4.9f, gigs.drops = 20;
      if (n[1] == 2) gigs.rating = 3;
    } else if (c.what == "gigtwin") {
      for (int k = 0; k < 9 && gigs.offer.size() == 1; k++) gigs.second();
      if (gigs.offer.size() == 2) gigs.offer.front().kind = Gigs::STACK;
    } else if (c.what == "gigto" && gDash.goalOn && !gigs.job.empty()) {
      const auto &o = gigs.job[gigs.job.size() > 1 && gigs.job[0].done];
      const auto &q = gigs.aboard ? o.to : o.from;
      ::W.stream(q.road, {0, 0, 0}, true);
      if (n[1] > 0) {
        player.toFoot(Player::freeNear(onLand(q.p + q.out * n[0]), q.p.y + 1), atan2f(-q.out.z, -q.out.x));
        mcam.yaw = cam.yaw = hero.yaw;
      } else if (hero.veh >= 0) {
        Vehicle &v = cars.v[hero.veh];
        float s;
        const int l = gMap.nearest(q.road, &s, q.dir, false, 20);
        vec3 d, p = l < 0 ? q.road : gMap.at(l, std::max(2.f, s - n[0]), &d);
        if (l < 0) d = q.dir;
        for (auto &e : cars.v)
          if (e.on && e.id != v.id && len(e.p - p) < 9) cars.remove(e.id);
        v.p = p + vec3{0, .3f, 0}, v.p.y = std::max(v.p.y, W.ground(p.x, p.z, p.y + 1).y + .2f), v.q = qaxis({0, 1, 0}, -atan2f(d.z, d.x)), v.v = v.w = {0, 0, 0};
        mcam.yaw = cam.yaw = atan2f(d.z, d.x);
      }
    } else if (c.what == "gigtry") tryGigs((int)n[0]);
    else if (c.what == "gigrow") {
      std::map<std::string, int> k;
      const int slot = std::clamp((int)n[1], 0, gigs.placesOnPage() - 1);
      int count = 0;
      float pay = 0, tips = 0, way = 0, secs = 0;
      Rng rng{17};
      gEnv.hour = n[0];
      for (int i = 0; i < 40; i++) {
        gigs.offer.clear(), gigs.find = Gigs::Find();
        for (int q = 0; q < 4000 && !gigs.seek(slot); q++)
          if (gigs.job_.valid()) gigs.job_.wait();
        if (gigs.offer.empty()) continue;
        const auto &b = gigs.offer;
        const auto &o = b.front();
        k[Gigs::special(o)]++, count++, pay += Gigs::total(b), way += Gigs::metres(b), secs += Gigs::seconds(b);
        for (auto &order : b)
          for (int j = 0; j < 100; j++) tips += gigs.tipFor(order, 5, rng) * .01f;
        if (i < 6) fprintf(stderr, "  %s, %s: %s > %s, %s, $%ld, fetch %.0f m\n", o.who.c_str(), Gigs::special(o), o.from.name.c_str(), b.back().to.name.c_str(), Gigs::estimate(b).c_str(), Gigs::total(b), o.pickup);
      }
      gigs.offer.clear();
      std::string s;
      for (auto &q : k) s += " " + q.first + ":" + std::to_string(q.second);
      if (count) fprintf(stderr, "gigrow as %d by %d at %.1f, %d quotes: $%.0f, %.2f km, %.1f min each, $%.1f a minute, $%.1f with tips at 5 stars, $%.0f per four min |%s\n",
                         gigs.as, gigs.means(), n[0], count, pay / count, way / count / 1000, secs / count / 60, pay / secs * 60, (pay + tips) / secs * 60, (pay + tips) / secs * 240, s.c_str());
    } else if (c.what == "gpsread") {  // the turns to x, z as the dash would say them, and how many of 200 ways to anywhere say something odd
      for (auto &q : Gps::plan(hero.p, {n[0], gTown.lift(n[0], n[1]), n[1]}, Chart::facing()).turn) fprintf(stderr, "  at %.0f m: %s %s (%.0f degrees)\n", q.at, (const char *[]){"on", "keep left", "keep right", "left", "right", "roundabout", "turn round"}[q.way], Gps::call(q.onto).c_str(), q.ang * 57.3f);
      Rng q{9};
      int ways = 0, turns = 0, none = 0, round = 0, back = 0, close = 0;
      float km = 0;
      double t0 = now();
      for (int i = 0; i < 200; i++) {
        const Lane &a = gMap.lane[q.i((int)gMap.lane.size())], &b = gMap.lane[q.i((int)gMap.lane.size())];
        const auto r = Gps::plan(a.p[0], b.p[0], norm(flat(a.p[1] - a.p[0])));
        if (r.way.size() < 3) continue;
        ways++, km += r.d.back() / 1000, turns += (int)r.turn.size();
        float last = -99;
        for (auto &e : r.turn) none += e.onto.empty(), round += e.way == Gps::ROUND, back += e.way == Gps::BACK, close += e.at - last < 12, last = e.at;
      }
      fprintf(stderr, "gpsread: %d ways, %.0f km, %d turns, %d into streets without a name, %d roundabouts, %d turning round, %d within 12 m of the last, %.1f ms each\n", ways, km, turns, none, round, back, close, (now() - t0) * 1000 / 200);
    } else if (c.what == "beside") {  // beside another player, n[0] m to his right and n[1] ahead, looking at him
      for (auto &q : net.guest) {
        if (!q.second.here) continue;
        const vec3 g = q.second.now.p, f = yawDir(q.second.now.yaw), p = g + vec3{-f.z, 0, f.x} * n[0] + f * n[1];
        ::W.stream(p, {0, 0, 0}, true);
        player.toFoot(Player::freeNear(onLand(p + vec3{0, 1, 0}), p.y + 2), atan2f(g.z - p.z, g.x - p.x));
        mcam.yaw = cam.yaw = hero.yaw;
        break;
      }
    } else if (c.what == "farein") {  // on a taxi shift: somebody has got in
      if (missions.cur == Missions::TAXI && !missions.st) missions.next();
      else if (missions.cur == Missions::TAXI && missions.st == 1 && hero.veh >= 0) {  // the second time: they are there
        Vehicle &v = cars.v[hero.veh];
        ::W.stream(missions.mark[0], {0, 0, 0}, true);
        v.p = missions.mark[0] + vec3{0, .8f, 0}, v.v = v.w = {0, 0, 0};
      }
    } else if (c.what == "taxirow") {  // the same for the shift in a cab, by its own rules: a fare 45 to 125 m off, a goal 260 to 800 m off
      Rng q{5};
      float pay[3] = {}, secs = 0;
      int n_ = 0;
      const vec3 c0 = hero.p;
      std::vector<int> ln;
      gMap.around(c0, 800, ln);
      for (int i = 0; i < 4000 && n_ < 60 && !ln.empty(); i++) {
        const Lane &l = gMap.lane[ln[q.i((int)ln.size())]];
        const vec3 to = l.p[l.p.size() / 2];
        const float d = len(flat(to - c0));
        if (l.link || l.len < 40 || d < 260 || d > 800) continue;
        const float w = Gigs::length(gMap.route(c0, to));
        if (w <= 0) continue;
        const float limit = std::max(d * 1.25f, w) / 7 + 40, go = w / 8.5f + 6;
        n_++, secs += go + 3 + 85 * 1.6f / 8.5f + 12;
        for (int k = 0; k < 3; k++) pay[k] += Missions::cabFare(d) * (1 + .15f * (k == 0 ? 1 : k == 1 ? 4 : 10)) + std::max(0.f, limit - go);
      }
      fprintf(stderr, "taxirow: %d fares, %.0f s each, $ a minute: first %.1f, fourth in a row %.1f, tenth %.1f\n", n_, secs / n_, pay[0] / secs * 60, pay[1] / secs * 60, pay[2] / secs * 60);
    } else if (c.what == "linewalk" && gTown.on) {
      // Build both sides of every tile seam, without uploading the meshes.
      std::map<std::pair<int, int>, int> post, end;
      const auto key = [](vec2 p) { return std::make_pair((int)lrintf(p.x * 64), (int)lrintf(p.y * 64)); };
      int made = 0, poles = 0, risers = 0, guys = 0, drops = 0, cables = 0, tris = 0;
      int shorter = 0, low = 0, road = 0, changed = 0, grid = 0, gridLow = 0, ground = 0;
      int farTris = 0, gridTris = 0, propTris = 0, movedPower = 0;
      int missed = 0, tight = 0, crossed = 0, tightDrops = 0, tracks = 0;
      int onWalk = 0, onGrass = 0, onHard = 0, groves = 0, leaves = 0, trimmed = 0, left = 0;
      float trackRoom = 1e6f;
      std::map<std::pair<int, int>, std::vector<Kit::Cable>> lines;
      const auto det = [](vec2 a, vec2 b) { return a.x * b.y - a.y * b.x; };
      const auto wireY = [](const Kit::Cable &l, float f) { return lerp(l.from.y, l.to.y, f) - 4 * l.sag * f * (1 - f); };
      for (const auto &t : ::W.tile) {
        if (t->kind != TK_TOWN) continue;
        const auto &tile = gTown.get(t->a, t->b);
        if (tile.transmission.empty() && tile.pylon.empty() && tile.station.empty() && tile.wire.empty() && tile.service.empty() && tile.fixed.empty() && gTown.roadsIn[t->b * gTown.nx + t->a].empty()) continue;
        Kit kit;
        World::buildNear(*t, kit);
        Kit distant;
        distant.farWires(tile);
        farTris += (int)distant.mesh.i.size() / 3;
        distant.mesh = Mesh();
        distant.townGrid(tile, true);
        gridTris += (int)distant.mesh.i.size() / 3;
        for (auto &span : tile.transmission) {
          const auto &a = span.first, &b = span.second;
          const float sag = Kit::gridSag(len(a.p - b.p));
          grid++;
          for (int i = 0; i <= 100; i++) {
            const float f = i * .01f;
            const vec2 p = a.p + (b.p - a.p) * f;
            const float y = lerp(Kit::gridBase(a).y + a.lower(), Kit::gridBase(b).y + b.lower(), f) - 4 * sag * f * (1 - f);
            const float land = gTown.height(p.x, p.y);
            float room = y - land;
            Kit::housesNear(p, 70, [&](const TownHouse &h) {
              if (h.base + h.H > y - 6 && Kit::houseOff(h, p) < 7) room = std::min(room, y - h.base - h.H);
            });
            if (room < 6) {
              fprintf(stderr, "linewalk grid clearance %.1f at %.1f %.1f, ground %.1f\n", room, p.x, p.y, y - land);
              gridLow++;
              break;
            }
          }
        }
        for (auto &q : kit.props)
          if (isPole(q.kind) || World::isLamp(q.kind) || isSignal(q.kind)) {
            post[key({q.p.x, q.p.z})] = q.kind;
            if (!isPole(q.kind)) continue;
            poles++;
            propTris += ::W.propMesh[q.kind].n / 3;
            const TownClass k = gTown.at(q.p.x, q.p.z);
            if (k == TC_ROAD || k == TC_DECK || k == TC_APRON || k == TC_LOT || k == TC_WATER || k == TC_SETT || k == TC_GRAVEL)
              if (++ground <= 25) fprintf(stderr, "linewalk ground %d at %.2f %.2f\n", (int)k, q.p.x, q.p.z);
          }
        for (auto &q : kit.props)
          if (World::inWood(q.kind) && q.size.y < .8f) shorter++;
        for (auto &f : tile.fixed) {
          if (f.kind != TownTile::FX_POLE && f.kind != TownTile::FX_POLELAMP && f.kind != TownTile::FX_LAMP) continue;
          if (post.count(key(f.p))) continue;
          for (auto &s : kit.sol) {
            float u, v;
            if (!s.local(f.p.x, f.p.y, u, v)) continue;
            const float y = gTown.lift(f.p.x, f.p.y);
            if (s.top(u) > y + .5f)
              fprintf(stderr, "linewalk blocked %d %.2f %.2f at %.2f solid %d surf %d %.2f %.2f by %.2f %.2f y %.2f..%.2f\n", f.kind, f.p.x, f.p.y, y, (int)s.t, s.surf, s.cx, s.cz, s.hx, s.hz, s.y0, s.top(u));
          }
        }
        changed += (int)tile.movedPole.size();
        for (auto &m : tile.movedPole) {
          auto at = post.find(key({m.z, m.w}));
          if (at != post.end() && isPole(at->second)) movedPower++;
        }
        for (auto &s : tile.service) {
          const vec2 p{s.wall.x, s.wall.z};
          bool wall = false;
          Kit::housesNear(p, 64, [&](const TownHouse &h) {
            if (h.kind != TB_HOUSE || Kit::houseOff(h, p) > .025f) return;
            const float low = h.old() && !h.plan.style ? 3.6f : std::max(2.6f, h.low());
            wall |= s.wall.y <= h.base + CURB + low;
          });
          if (!wall && ++missed <= 10) fprintf(stderr, "linewalk eave %.2f %.2f at %.2f\n", p.x, p.y, s.wall.y);
        }
        for (auto &l : kit.overheads) {
          if (!l.can && !l.grounded) {
            const vec2 a{l.from.x, l.from.z}, d{l.to.x - l.from.x, l.to.z - l.from.z};
            const auto bin = [](vec2 p) { return std::make_pair((int)floorf(p.x / 72), (int)floorf(p.y / 72)); };
            const auto lo = bin({std::min(l.from.x, l.to.x), std::min(l.from.z, l.to.z)});
            const auto hi = bin({std::max(l.from.x, l.to.x), std::max(l.from.z, l.to.z)});
            if (!l.house)
              for (auto &r : gTown.rail) {
                if (r.hi.x < std::min(l.from.x, l.to.x) || r.hi.y < std::min(l.from.z, l.to.z) ||
                    r.lo.x > std::max(l.from.x, l.to.x) || r.lo.y > std::max(l.from.z, l.to.z)) continue;
                for (size_t j = 1; j < r.p.size(); j++) {
                  const vec3 u = r.p[j - 1], v = r.p[j];
                  const vec2 e{v.x - u.x, v.z - u.z}, w{u.x - a.x, u.z - a.y};
                  const float k = det(d, e);
                  if (fabsf(k) < .001f) continue;
                  const float f = det(w, e) / k, g = det(w, d) / k;
                  if (f < 0 || f > 1 || g < 0 || g > 1) continue;
                  const float h = wireY(l, f) - lerp(gTown.onLand(u).y, gTown.onLand(v).y, g) - .3f;
                  tracks++;
                  trackRoom = std::min(trackRoom, h);
                  if (h < 7) fprintf(stderr, "linewalk over rail %.2f at %.1f %.1f\n", h, a.x + f * d.x, a.y + f * d.y);
                }
              }
            for (int x = lo.first; x <= hi.first; x++)
              for (int z = lo.second; z <= hi.second; z++) {
                auto &cell = lines[{x, z}];
                for (auto &m : cell) {
                  if (len(l.a - m.a) < .1f || len(l.a - m.b) < .1f || len(l.b - m.a) < .1f || len(l.b - m.b) < .1f) continue;
                  const vec2 e{m.to.x - m.from.x, m.to.z - m.from.z}, w{m.from.x - a.x, m.from.z - a.y};
                  const float v = det(d, e);
                  if (fabsf(v) < .001f) continue;
                  const float f = det(w, e) / v, g = det(w, d) / v;
                  if (f < 0 || g < 0 || f > 1 || g > 1) continue;
                  const vec2 p = a + d * f;
                  if (bin(p) != std::make_pair(x, z)) continue;
                  crossed++;
                  const float clearance = fabsf(wireY(l, f) - wireY(m, g));
                  if (clearance >= .25f) continue;
                  if (l.house || m.house) tightDrops++;
                  else tight++;
                  if (tight + tightDrops <= 25)
                    fprintf(stderr, "linewalk close %.2f at %.1f %.1f from %.1f %.1f to %.1f %.1f and %.1f %.1f to %.1f %.1f heights %.2f %.2f services %d %d\n",
                            clearance, p.x, p.y, l.a.x, l.a.y, l.b.x, l.b.y, m.a.x, m.a.y, m.b.x, m.b.y, wireY(l, f), wireY(m, g), l.house, m.house);
                }
                cell.push_back(l);
              }
            for (int k = 1; k < 32; k++) {
              const float f = k / 32.f;
              const vec3 p = lerp(l.from, l.to, f);
              const float h = wireY(l, f) - gTown.height(p.x, p.z);
              const TownClass at = gTown.at(p.x, p.z);
              const bool over = at == TC_ROAD || at == TC_DECK || at == TC_SETT;
              if (h < (over ? 4.5f : l.hot ? 5.5f : 2.f)) {
                if (over) road++;
                if (++low < 45) fprintf(stderr, "linewalk low %.1f at %.1f %.1f road %d service %d\n", h, p.x, p.z, over, l.house);
                break;
              }
            }
          }
          end[key(l.a)]++;
          if (!l.house && !l.can && !l.grounded) end[key(l.b)]++;
          drops += l.house;
          if (l.grounded && l.r < .02f) {
            guys++;
            const auto foot = gTown.at(l.to.x, l.to.z);
            onGrass += foot == TC_GRASS || foot == TC_YARD || foot == TC_BANK || foot == TC_FARM || foot == TC_WOOD;
            // Sample the entire stay, including the low yellow sleeve.
            bool walk = false, hard = false;
            for (int i = 0; i <= 42; i++) {
              const vec3 p = lerp(l.from, l.to, i / 42.f);
              const auto k = gTown.at(p.x, p.z);
              walk |= k == TC_WALK || k == TC_PATH || k == TC_PAVED;
              hard |= Town::low(k) || k == TC_HARD || k == TC_WATER;
            }
            if ((walk || hard) && onWalk + onHard < 10)
              fprintf(stderr, "linewalk guy at %.2f %.2f walk %d hard %d\n", l.to.x, l.to.z, walk, hard);
            onWalk += walk;
            onHard += hard;
          }
          risers += l.grounded && l.r >= .02f;
          cables++;
        }
        // Sample the finished tree mesh beside a span. Cut leaves still
        // have vertices, but no triangle uses them.
        if (made % 12 == 0 && !tile.wire.empty()) {
          const auto &w = tile.wire.front();
          const int cell = World::woodAt(*t, {(w.x + w.z) * .5f, 0, (w.y + w.w) * .5f});
          std::vector<std::array<int, 3>> owners;
          const auto m = ::W.woodMesh(*t, kit.props.data(), (int)kit.props.size(), cell, owners);
          std::vector<bool> used(m.v.size());
          for (auto i : m.i) used[i] = true;
          if (!m.i.empty()) groves++;
          for (size_t i = 0; i < m.v.size(); i++) {
            if (m.v[i].m[0] != M_LEAF) continue;
            leaves++;
            const vec3 p = m.v[i].p;
            for (auto &l : kit.overheads) {
              if (l.can || l.grounded) continue;
              const vec2 d{l.to.x - l.from.x, l.to.z - l.from.z}, a{p.x - l.from.x, p.z - l.from.z};
              const float f = sat(dot(a, d) / std::max(.01f, dot(d, d)));
              if (len(a - d * f) > .15f || fabsf(p.y - wireY(l, f)) > .15f) continue;
              if (used[i]) left++;
              else trimmed++;
              break;
            }
          }
        }
        tris += (int)kit.overhead.i.size() / 3;
        if (++made % 1000 == 0) fprintf(stderr, "linewalk %d tiles\n", made);
      }
      int missing = 0, empty = 0;
      for (auto &q : end)
        if (!post.count(q.first)) fprintf(stderr, "linewalk missing %.3f %.3f %d ends\n", q.first.first / 64.f, q.first.second / 64.f, q.second), missing++;
      for (auto &q : post)
        if (isPole(q.second) && !end.count(q.first)) fprintf(stderr, "linewalk empty %.3f %.3f\n", q.first.first / 64.f, q.first.second / 64.f), empty++;
      fprintf(stderr, "linewalk guys %d anchors on grass, %d over walks, %d over hard ground or water\n", onGrass, onWalk, onHard);
      fprintf(stderr, "linewalk trees %d squares, %d leaf vertices, near cables %d cut %d left\n", groves, leaves, trimmed, left);
      if (tracks) fprintf(stderr, "linewalk %d over rail, least room %.2f\n", tracks, trackRoom);
      fprintf(stderr, "linewalk %d crossings, %d close, %d close services, %d missing eaves\n", crossed, tight, tightDrops, missed);
      fprintf(stderr, "linewalk detail %d pole, %d grid, %d distant distribution triangles, %d power moved, %d on hard ground\n", propTris, gridTris, farTris, movedPower, ground);
      fprintf(stderr, "linewalk grid %d spans, %d near terrain or roofs\n", grid, gridLow);
      fprintf(stderr, "linewalk terrain %d short trees, %d low lines (%d road), %d moved for ramps\n", shorter, low, road, changed);
      fprintf(stderr, "linewalk total %d tiles %d poles %d cables %d drops %d guys %d risers %d triangles %d missing %d empty\n", made, poles, cables, drops, guys, risers, tris, missing, empty);
    } else if (c.what == "linecheck") {
      // Check actual props after the kit has settled them, even across tiles.
      const vec2 centre{hero.p.x, hero.p.z};
      std::vector<vec2> posts;
      const auto kit = std::make_unique<Kit>();
      int poles = 0, lines = 0, drops = 0, tris = 0, missing = 0, distant = 0;
      for (auto &t : ::W.tile)
        if (t->state == Tile::LIVE) {
          for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
            const Prop &q = ::W.props[i];
            if (!isPole(q.kind) && !::W.isLamp(q.kind) && !isSignal(q.kind)) continue;
            posts.push_back({q.p.x, q.p.z});
            if (isPole(q.kind) && len(posts.back() - centre) < n[0]) poles++;
          }
          for (auto &ch : t->wood[16].m.ch)
            if (len(vec2{ch.c.x, ch.c.z} - centre) < n[0]) tris += ch.n[0] / 3;
        } else if (t->kind == TK_TOWN && t->afar == Tile::LIVE && t->far.n && t->dist(hero.p) < n[0] + 6) {
          for (auto &q : gTown.get(t->a, t->b).fixed) {
            if (q.kind != TownTile::FX_POLE && q.kind != TownTile::FX_POLELAMP && q.kind != TownTile::FX_LAMP) continue;
            const vec2 p = kit->wireFoot(q);
            if (len(p - centre) < n[0]) posts.push_back(p), distant++;
          }
        }
      const auto check = [&](vec2 p) {
        if (len(p - centre) >= n[0]) return;
        if (std::none_of(posts.begin(), posts.end(), [&](vec2 a) { return len(p - a) < .3f; })) {
          if (missing < 8) fprintf(stderr, "no support at %.2f %.2f\n", p.x, p.y);
          missing++;
        }
      };
      for (auto &t : ::W.tile)
        if (t->state == Tile::LIVE)
          for (auto &l : t->cable) {
            check(l.a);
            if (!l.house && !l.can && !l.grounded) check(l.b);
            if (len((l.a + l.b) * .5f - centre) < n[0]) lines++, drops += l.house;
          }
      fprintf(stderr, "linecheck %.0f %.0f r%.0f poles %d cables %d drops %d missing ends %d full detail triangles %d distant supports %d\n", centre.x, centre.y, n[0], poles, lines, drops, missing, tris, distant);
    } else if (c.what == "pole") {  // the pole or lamp nearest to him within n[0] m gives way as if a car at n[1] m/s had hit it; 0: only tells where the nearest six are
      std::vector<std::pair<float, int>> by;
      for (auto &t : ::W.tile)
        if (t->state == Tile::LIVE)
          for (int i = t->prop0; i < t->prop0 + t->nprop; i++)
            if (const Prop &q = ::W.props[i]; !q.broken && isPole(q.kind) && len(q.p - hero.p) < n[0]) by.push_back({len(q.p - hero.p), i});
      std::sort(by.begin(), by.end());
      for (size_t k = 0; k < by.size() && k < 6; k++)
        if (const Prop &q = ::W.props[by[k].second]; true) fprintf(stderr, "pole %s at %.1f %.1f, %.0f m off\n", PROPS[q.kind].name, q.p.x, q.p.z, by[k].first);
      if (n[1] > 0 && !by.empty()) topple(by[0].second, ::W.props[by[0].second].p + vec3{0, .5f, 0}, vec3{-1, 0, 0}, n[1], {n[1], 0, 0}, DR_PLAYER);
      fprintf(stderr, "pole: %zu wires down\n", wires.all.size());
    } else if (c.what == "deckfence") {  // every yard fence of the map that would stick out of a bridge or its ramp, in the whole city
      int all = 0;
      for (int i = 0; i < gTown.nx; i++)
        for (int j = 0; j < gTown.nz; j++)
          for (auto &q : gTown.get(i, j).fence) {
            const int k = std::max(1, (int)(len(q.b - q.a) / .5f));
            int on = 0;
            for (int m = 0; m <= k; m++) {
              const vec2 p = q.a + (q.b - q.a) * (float(m) / k);
              const float up = gTown.roadOver(p);
              on += up > .15f && up < 2.4f;
            }
            if (on > 1) all++, fprintf(stderr, "deckfence %.0f %.0f to %.0f %.0f, kind %d, %.1f m on the deck\n", q.a.x, q.a.y, q.b.x, q.b.y, q.kind, on * .5f);
          }
      fprintf(stderr, "deckfence: %d\n", all);
    } else if (c.what == "alight") {  // the nearest tank or LAV burns for n[0] seconds more
      Vehicle *best = nullptr;
      for (auto &v : cars.v)
        if (v.on && armoured(v.kind) && (!best || len(v.p - hero.p) < len(best->p - hero.p))) best = &v;
      if (best) best->ablaze = n[0];
    } else if (c.what == "climbing") {
      fprintf(stderr, "climbing t %.2f mode %d stage %d at %.2f in %d hp %.2f x %.2f y %.2f z %.2f\n", gTime, (int)hero.mode, (int)player.stage, player.stT, hero.veh, hero.hp, hero.p.x, hero.p.y, hero.p.z);
    } else if (c.what == "ledges") {  // where the low walls within n[0] m stand, and how many of them lie in rubble
      std::vector<std::pair<float, const Prop *>> by;
      int down = 0;
      for (auto &t : ::W.tile)
        if (t->state == Tile::LIVE)
          for (int i = t->prop0; i < t->prop0 + t->nprop; i++)
            if (const Prop &q = ::W.props[i]; q.kind == PR_LEDGE && len(q.p - hero.p) < n[0]) by.push_back({len(q.p - hero.p), &q}), down += q.broken;
      std::sort(by.begin(), by.end());
      for (size_t k = 0; k < by.size() && k < 8; k++) fprintf(stderr, "ledge at %.1f %.1f %.1f, along %.0f, %.0f m off\n", by[k].second->p.x, by[k].second->p.y, by[k].second->p.z, by[k].second->yaw * 180 / PI, by[k].first);
      fprintf(stderr, "ledges: %zu, %d down\n", by.size(), down);
    } else if (c.what == "raze") {  // as if shelled until nothing more falls: every building within n[0] m
      int fell = 0, stay = 0;
      std::set<int> ids;
      W.near(hero.p.x, hero.p.z, n[0], [&](int, const Solid &q) { return q.house >= 0 && (ids.insert(q.house), false); });
      for (int id : ids) (batter(id, hero.p, {1, 0, 0}, n[1], n[1] > 0 ? 2.5f : 0, n[1] > 0 ? 1 : 1e4f, DR_NONE) ? fell : stay)++;
      fprintf(stderr, "raze: %d fell, %d stand\n", fell, stay);
    } else if (c.what == "wreck") {
      if (n[0] == 2) cars.explode(hero.veh >= 0 ? hero.veh : gigs.last.i, DR_NONE);
      else if (put >= 0) cars.explode(put, DR_NONE);
    } else if (c.what == "slide") {
      if (hero.veh >= 0) cars.v[hero.veh].slid = n[0];
    } else if (c.what == "refill") {
      for (auto &q : traffic.spot) q.gone = -1e6f;
    } else if (c.what == "signs") {
      int nth = 0;
      for (int i = 0; i < gTown.nx * gTown.nz; i++)
        for (auto &h : gTown.get(i % gTown.nx, i / gTown.nx).house) {
          const TownLook &k = gTown.looks[h.look];
          if (h.y0 > 0 || k.sign.z <= 0) continue;
          const vec2 a = h.p[(h.main + 1) % h.p.size()], b = h.p[h.main], q = (a + b) * .5f;
          const float yaw = atan2f(b.x - a.x, a.y - b.y);  // out of the wall
          if (n[1] <= 0) fprintf(stderr, "sign %d %.2f %.2f %.1f %.1f %.1f %.1f %d %d %s | %s\n", nth, q.x, q.y, yaw * 180 / PI, len(b - a), h.H, k.num("G", -1), h.kind, h.floors, std::string(k.get("facade", "-")).c_str(), gTown.text(h.name));
          else if (nth == (int)n[0]) {
            const vec2 e = q + vec2{cosf(yaw), sinf(yaw)} * n[1];
            fprintf(stderr, "sign %d of %s\n", nth, gTown.text(h.name));
            ::W.stream({e.x, 0, e.y}, {0, 0, 0}, true);
            player.toFoot(onLand(gTown.up({e.x, 1, e.y})), yaw + PI);
            mcam.yaw = cam.yaw = hero.yaw;
            return;
          }
          nth++;
        }
    } else if (c.what == "gas") {
      for (auto &q : gTown.poi)
        if (q.kind == 1) fprintf(stderr, "gas %.0f %.0f\n", q.p.x, q.p.y);
      for (auto &w : Kit::wards()) fprintf(stderr, "hall %s, %s: door %.1f %.1f, inwards %.1f degrees\n", w.title.c_str(), w.rooms.c_str(), w.door.x, w.door.y, w.yaw() * 180 / PI);
    } else if (c.what == "fuel") {  // share of a full tank, of what he sits in or the last thing put
      if (const int i = hero.veh >= 0 ? hero.veh : put; i >= 0) cars.v[i].fuel = n[0];
    } else if (c.what == "hp")
      hero.hp = n[0];
    else if (c.what == "yards")
      yards(c.n[0] > 0);
    else if (c.what == "halls")
      halls();
    else if (c.what == "blaze")
      blaze_((int)n[0], n[1], n[2], put);
    else if (c.what == "firecall") {
      trades.setDown();
      if (Vehicle *q = Trades::pumper(); q && trades.ring_((int)n[0])) trades.alarmed(*q);
      else fprintf(stderr, "firecall: none\n");
    } else if (c.what == "crewhit")
      crewHit((int)n[0], n[1] > 0);
    else if (c.what == "enginefor")
      fprintf(stderr, "enginefor: %u\n", fires.call(onLand(hero.p + yawDir(hero.yaw) * n[0] + vec3{0, 1, 0}), n[1]));
    else if (c.what == "fireto")
      fireTo(n[0]);
    else if (c.what == "hose")
      takeHose((int)n[0]);
    else if (c.what == "docks")
      docks();
    else if (c.what == "tradeto")
      tradeTo(n[0], n[1], n[2]);
    else if (c.what == "riglane")
      rigLane();
    else if (c.what == "towto")
      towTo(n[0], n[1], n[2]);
    else if (c.what == "towside")
      trades.levers.side = n[0] < 0 ? -1 : 1;
    else if (c.what == "towman") {  // stands where the deck comes down
      if (const Vehicle *t = Trades::of(trades.bed)) missions.act[4].put(C_FARE, onLand(t->at({n[0], .5f, n[1]})), t->yaw() + PI, 5);
    } else if (c.what == "towhook")
      towHook();
    else if (c.what == "towdrop") {
      if (Vehicle *t = hero.veh < 0 ? Trades::of(trades.bed) : nullptr) return void(player.enter(t->id));  // the first time only back into the cab
      ::W.stream(trades.drop_, {0, 0, 0}, true);
      if (Vehicle *t = Trades::wrecker()) place(*t, {trades.drop_.x, trades.drop_.z}, Trades::docks()[trades.call.dock].yaw * PI / 180), hero.p = t->p;
    } else if (c.what == "towkind") {
      for (auto &q : trades.calls) q.kind = (int)n[0];
    } else if (c.what == "tradeset")
      trades.done[(int)n[0] & 3] = (int)n[1];
    else if (c.what == "calls")
      callsAll();
    else if (c.what == "bars")
      bars(n[0], n[1], n[2]);
    else if (c.what == "tradepick" && !gigs.row.empty() && n[0] < gigs.row.size())
      gigs.at = (size_t)n[0];
    else
      fprintf(stderr, "play: what is %s?\n", c.what.c_str());
  }
  void log(float t) const {
    fprintf(stderr, "%6.2f mode %d p %.2f %.2f %.2f v %.2f hp %.2f heat %.1f", t, (int)hero.mode, hero.p.x, hero.p.y, hero.p.z, len(hero.v), hero.hp, hero.heat);
    for (int i : {hero.veh, put})
      if (i >= 0) {
        const Vehicle &c = cars.v[i];
        fprintf(stderr, " | %s p %.2f %.2f %.2f v %.2f %.2f %.2f = %.2f up %.2f health %.2f", c.s().name, c.p.x, c.p.y, c.p.z, c.v.x, c.v.y, c.v.z, len(c.v), c.up().y,
                c.health);
      }
    if (tree >= 0) fprintf(stderr, " | it %s", ::W.props[tree].broken ? "fell" : "stands");
    fprintf(stderr, "\n");
  }
  // Try the recordings on the same people as stroll. No changes to street behaviour.
  static void action(int k, float seconds) {
    if (k < 1 || k > 6) return;
    for (auto &o : gShown) {
      if (o.rig >= 0) {
        if (k == 1 || k == 2) o.action = k, o.rigTime = seconds;
        continue;
      }
      if (recordedActions.clips[0].empty() && !recordedActions.load()) {
        fprintf(stderr, "play: need people.actions from tools/people/rocket_actions.py\n");
        return;
      }
      using W = RecordedWalk;
      vec3 toes[2];
      auto pose = recordedActions.sample(k, o.l.fem, seconds, toes);
      BodyIn b;
      const vec3 F = yawDir(o.n.yaw), U{0, 1, 0}, R = cross(F, U);
      auto world = [&](vec3 q) { return F * q.x + U * q.y + R * q.z; };
      b.pelvis = o.n.p + world(pose.v[W::HIPS]), b.up = U;
      b.hipR = world(pose.v[W::BELT]), b.shR = world(pose.v[W::SHOULDERS]);
      b.spine = world(pose.v[W::BACK]), b.look = world(pose.v[W::GAZE]);
      b.shW = o.l.fem ? .158f : .185f;
      for (int q = 0; q < 2; q++) {
        vec3 h{}, el{}, pm{};
        W::arm(pose, b, F, q, Bearing(o.l), .025f, h, el, pm);
        if (k == 3) {
          // On our shorter arms the resting hands land inside the thighs.
          // Keep the weight shift, resting each palm on its own knee.
          const vec3 out = R * (q ? 1.f : -1.f);
          h = b.pelvis + F * clampf(dot(h - b.pelvis, F), .225f, .31f) + out * .12f + U * .090f;
          el = -F - U + out * .32f;
          pm = -U * .07f;
        }
        (q ? b.haR : b.haL) = h, (q ? b.elbR : b.elbL) = el, (q ? b.pmR : b.pmL) = pm;
        const vec3 an = o.n.p + world(pose.v[W::SHOE + W::SIDE * q]), dir = norm(world(toes[q]));
        (q ? b.anR : b.anL) = an, (q ? b.toeR : b.toeL) = an + dir * .15f;
        (q ? b.upR : b.upL) = norm(projPlane(U, dir));
        (q ? b.kneeR : b.kneeL) = world(pose.v[W::KNEE + W::SIDE * q]);
      }
      o.n.talk = k == 2 ? .65f + .35f * sinf(seconds * 15) : 0;
      o.action = k;
      o.sample = sized(solveBody(b), o.n.p, o.l.scale);
    }
  }
  struct FilmCamera {
    float start = 0, height = 0;
    bool rolling = false, tOn = false;
    vec3 tP{}, tF{};
    int last = -999, tAg = -1;
    uint32_t gen = 0;
    std::vector<const Cue *> path;
    const Cue *fixed = nullptr, *track = nullptr;
    // Continue the first and last lines for the end tangents.
    void interpolate(float t, float *point) const {
      size_t j = 0;
      while (j + 1 < path.size() && path[j + 1]->a <= t) j++;
      const size_t e = std::min(j + 1, path.size() - 1);
      const auto at = [&](size_t q, int c) { return path[q]->n[c]; };
      const float u = e == j ? 0 : clampf((t - path[j]->a) / (path[e]->a - path[j]->a), 0, 1);
      for (int c = 0; c < 6; c++) {
        const float b = at(j, c), d = at(e, c), a = j ? at(j - 1, c) : 2 * b - d, g = e + 1 < path.size() ? at(e + 1, c) : 2 * d - b;
        point[c] = .5f * (2 * b + (d - a) * u + (2 * a - 5 * b + 4 * d - g) * u * u + (3 * b - a - 3 * d + g) * u * u * u);
      }
    }
    bool frame(View &v, float t, int put, bool hide) {
      if (track && track->span && t >= track->b) track = nullptr;
      if (fixed && fixed->span && t >= fixed->b) fixed = nullptr;
      if (!fixed && path.empty()) return false;
      float point[7] = {};
      const float *mount = fixed ? fixed->n : nullptr;
      if (!mount) {
        interpolate(t, point);
        if (path.front()->what == "boom") point[6] = path.front()->n[6], mount = point;
      }
      vec3 p = hero.p, f = hero.veh >= 0 ? norm(flat(cars.v[hero.veh].fwd())) : yawDir(hero.yaw);
      const int who = mount ? (int)mount[6] : track ? (int)track->n[2] : 0;
      if (who != last) last = who, tAg = -1, tOn = false;
      if (who == 1 && put >= 0) p = cars.v[put].p, f = norm(flat(cars.v[put].fwd()));
      if (who >= 100 && who - 100 < (int)speedway.order.size())
        if (const int q = speedway.e[speedway.order[who - 100]].car; q >= 0) p = cars.v[q].p, f = norm(flat(cars.v[q].fwd()));
      if (who == 2)  // the tow truck, also when he is on foot
        if (const Vehicle *q = Trades::of(trades.bed) ? Trades::of(trades.bed) : Trades::wrecker()) p = q->p, f = norm(flat(q->fwd()));
      if (who == 3 && wild.flock) {  // stay on the same bird when the flock takes off
        const auto &bird = wild.g[0];
        p = bird.p;
        f = yawDir(bird.yaw);
      }
      if (who >= 200) {  // 200: the nearest plough, 200 + kind: the nearest of that kind in traffic
        if (tAg < 0 || !traffic.ag[tAg].on || traffic.ag[tAg].gen != gen) {
          tAg = -1;
          for (int e = 0; e < Traffic::AG; e++)
            if (const auto &q = traffic.ag[e]; q.on && (who == 200 ? ploughs(q.kind, q.col) : q.kind == who - 200) && (tAg < 0 || len(q.p - hero.p) < len(traffic.ag[tAg].p - hero.p))) tAg = e, gen = q.gen;
        }
        if (tAg >= 0) p = traffic.ag[tAg].p, f = norm(flat(traffic.ag[tAg].dir));
      }
      const float lag = mount ? mount[5] : track ? track->n[1] : 0, k = lag > 0 ? 1 - expf(-1 / 60.f / lag) : 1;
      if (who < 0) {
        const float ground = gTown.on ? gTown.lift(p.x, p.z) : 0;
        if (!tOn) height = p.y - ground;
        p.y = ground + height;
      }
      if (!tOn) tOn = true, tP = p, tF = f;
      tP += (p - tP) * (mount ? 1 : k), tF = norm(tF + (f - tF) * k);
      v = View();
      if (mount) {
        const float *m = mount;
        v.eye = tP + tF * m[0] + vec3{-tF.z, 0, tF.x} * m[1] + vec3{0, m[2], 0}, v.at = tP + vec3{0, m[4], 0}, v.fov = m[3];
      } else {
        const float a = point[3] * PI / 180, q = point[4] * PI / 180;
        v.eye = {point[0], point[1], point[2]}, v.at = v.eye + vec3{cosf(a) * cosf(q), sinf(q), sinf(a) * cosf(q)} * 10.f;
        if (track) v.at = tP + vec3{0, track->n[0], 0};
        if (point[5] > 0) v.fov = point[5];
      }
      if (track) v.at += vec3{-tF.z, 0, tF.x} * track->n[3] + tF * track->n[4];
      player.camEye = mcam.eye = cam.eye = v.eye;
      player.camLook = norm(v.at - v.eye);
      if ((!track && !mount) || hide) hero.look = player.camLook, mcam.yaw = cam.yaw = atan2f(hero.look.z, hero.look.x);
      return true;
    }
    void expose(const View &v, float dt, int w, int h, float points, bool keep) const {
      if (!rolling) return picture(v, dt, w, h, points);
      // Hide these just for the picture. Leave the simulation alone.
      float back[PICK_N];
      bool tape[TAPE_N];
      GLsizei counts[2 * CarSigns::PLATES];
      int n = 0;
      for (auto *art : {&carArt, &carArt2})
        for (auto &plate : art->plate) counts[n++] = plate.n, plate.n = 0;
      const auto have = cards.have;
      cards.have = ~0ull;
      for (int i = 0; i < PICK_N; i++) back[i] = places.back[i], places.back[i] = 1;
      for (int i = 0; i < TAPE_N; i++) tape[i] = places.tape[i], places.tape[i] = true;
      beacons.list.clear();
      picture(v, dt, w, h, points, false, keep);
      cards.have = have;
      std::copy(back, back + PICK_N, places.back);
      std::copy(tape, tape + TAPE_N, places.tape);
      n = 0;
      for (auto *art : {&carArt, &carArt2})
        for (auto &plate : art->plate) plate.n = counts[n++];
    }
  };
  // Dress a shop with another of the city's names in a film. Do this before
  // the tile workers start and the sign painters borrow pointers to the words.
  static void filmSigns(FILE *f) {
    if (!gTown.on || !f || ftell(f) != 0) return;
    char line[4400];
    while (fgets(line, sizeof line, f)) {
      if (strncmp(line, "play ", 5) || !strstr(line, ":roll_=")) continue;
      for (const char *q = line; (q = strstr(q, " 0:shopword=")); q++) {
        int a = 0, b;
        char word[96];
        const bool literal = sscanf(q, " 0:shopword=%95[A-Z],%d", word, &b) == 2;
        if (!literal && (sscanf(q, " 0:shopword=%d,%d", &a, &b) != 2 || a <= 0 || a >= (int)gTown.str.size())) continue;
        if (b <= 0 || b >= (int)gTown.str.size() || gTown.str[b].empty()) continue;
        const char *old = literal ? word : gTown.str[a].c_str();
        if (!*old) continue;  // a retired number in the pack
        // A landmark can have the lettering on the building itself, with a second line below it.
        for (auto &look : gTown.looks)
          if (look.is("sign", old)) {
            fprintf(stderr, "film building: %s\n", gTown.text(b));
            for (auto &kv : look.kv) {
              if (kv.first == "sign") kv.second = gTown.str[b];
              if (kv.first == "subline") kv.second.clear();
            }
          }
        if (literal) continue;
        fprintf(stderr, "film sign %d: %s\n", a, gTown.text(b));
        gTown.str[a] = gTown.str[b];
        if (auto it = gTown.fronts.find(a); it != gTown.fronts.end())
          for (auto &kv : it->second.kv) {
            // The awning and projecting sign may each carry the original name.
            const auto &k = kv.first;
            if (k == "say" || k == "bsay" || k == "awnsay") kv.second = gTown.str[b];
            // Leave off the old shop's marks, taglines and hand-built lettering.
            if (k == "mark" || k == "sub" || k == "more" || k == "encore" || k == "mexican") kv.second.clear();
          }
      }
    }
    rewind(f);
  }
  void run(const std::string &name, int w, int h, float secs, int fps) {
    const bool mp4 = name.size() > 4 && name.substr(name.size() - 4) == ".mp4", draw = name != "-";
    FILE *o = nullptr;
    const int wasClean = clean;
    const double signalStart = gSignals;
    bool timedLights = false, mic = false;
    FilmCamera film;
    for (auto &c : cue) {
      if (c.what == "lane" && c.n[2] > 0) timedLights = true;
      if (c.what == "roll_") film.rolling = true, film.start = c.a;
      if (c.what == "dolly" || c.what == "boom") {
        if (c.what == "dolly" && gTown.on) c.n[1] += gTown.lift(c.n[0], c.n[2]);
        film.path.push_back(&c);
      }
      if (c.what == "plain" && c.a == 0 && c.n[0] == 2) clean = 2;
    }
    std::stable_sort(film.path.begin(), film.path.end(), [](const Cue *a, const Cue *b) { return a->a < b->a; });
    const int K = std::max(1, clean), each = std::max(1, 60 / fps), firstFrame = (int)roundf(film.start * 60);
    if (mp4)
      o = popen(fmt("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s %dx%d -r %d -i - -vf vflip,scale=%d:%d:flags=area:out_color_matrix=bt709:out_range=tv "
                    "-c:v libx264 -preset veryfast -crf 14 -pix_fmt yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv '%s'",
                    w * K, h * K, fps, w, h, name.c_str()).c_str(), "w");
    std::vector<uint8_t> px(mp4 ? (size_t)w * h * 3 * K * K : 0);
    const bool music = snd.music;
    const int station = snd.station;
    const float share = Ears::loudShare;
    if (film.rolling) snd.music = false, snd.station = ST_OFF, Ears::loudShare = 0;
    const bool hadMotion = recordedWalk.on;
    const bool hadSkin = R.skin.on;
    game.in = Input();
    if (clean) mcam.mode = 0;
    std::vector<float> took;  // pace: ms per picture, in real time as streaming threads get in a real drive
    double began = now();
    bool paced = false, beat = false, test = false;
    // The slide check assumes a single steady walk on a straight path.
    bool measureWalk = true;
    int walks = 0;
    for (auto &c : cue) {
      test |= c.what == "bench";
      if (c.what == "acting" || c.what == "action") measureWalk = false;
      if (c.what == "stroll" && (++walks > 1 || c.n[6] != 0)) measureWalk = false;
    }
    measureWalk &= !test;
    Bench bench;
    for (auto &c : cue)
      if (c.what == "bench") bench.beat = c.n[0], bench.own = c.n[2] > 0, bench.crisp = std::max(0, (int)c.n[2] - 1);
    if (test) bench.start(w, h);
    static Pacer pc;
    float sum[3] = {};
    float lens = 0;
    bool hide = false;
    int with = -1;
    uint32_t withGen = 0;
    int snaps = 0;
    bool quick = false, scriptPad = false, review = false;
    uint32_t heldButtons = 0;
    bool menuLeft = false;
    Held mouse;
    for (auto &c : cue) snaps += c.what == "snap", quick |= c.what == "snap" && c.n[0] > 0;
    for (int i = 0, shot = 0; test ? bench.t < secs : i < secs * 60; i++) {
      const float t = test ? (float)bench.t : i / 60.f, dt = test ? bench.dt : 1 / 60.f;
      if (paced)
        if (const double w = began + t - now(); w > 0) usleep((useconds_t)(w * 1e6));
      if (test) {
        bool on = false;
        for (auto &c : cue) on |= c.what == "bench" && t >= c.a && t < c.b;
        bench.before(on);
      }
      // The first mix would otherwise play the whole lead-in at once, including
      // the starter of a car already moving and the footsteps before a jump.
      if (film.rolling && i == firstFrame) snd.told = snd.notes;
      Input &in = game.in;
      bool want[K_COUNT] = {};
      int clicks = 0;
      bool skipFrames = false;
      in.still();
      const int make = hold.make;
      hold = PlatPad(), hold.make = make;
      memset(rhold.down, 0, sizeof rhold.down);
      std::vector<const Cue *> marks;
      const Cue *from = nullptr, *eye = nullptr, *strolls = nullptr, *aboard = nullptr, *closeup = nullptr, *platter = nullptr;
      bool hears = false, padtest = false;
      const Vehicle *filmed = nullptr;
      float filmD = 13, filmH = 6.5f, filmR = 0;
      for (Cue &c : cue) {
        if (t < c.a - 1e-4f || (c.done && t >= c.b)) continue;
        if (menuMiss && c.what != "menu" && c.what != "plug") continue;
        if (c.what == "padtest") {
          padtest = true;
        } else if (c.what == "pad") {
          hold.lx = c.n[0], hold.ly = c.n[1], hold.rx = c.n[2], hold.ry = c.n[3];
        } else if (c.what == "pull") {
          hold.lt = c.n[0], hold.rt = c.n[1];
        } else if (c.what == "btn") {
          hold.down |= buttons(c.text);
        } else if (c.what == "plug" && !c.done && (c.n[0] == 4 || scriptPad)) {
          scriptPad = c.n[0] == 4;
          hold.make = PAD_XBOX;
          if (!scriptPad) pads.letGo(), pads.p = PlatPad(), pads.on = false;
        } else if (c.what == "plug" && !c.done) {
          plugged = c.n[0] > 0, hold.make = std::max(0, (int)c.n[0] - 1);
          PlatPad one;
          bool can = platPadTest(plugged ? &hold : nullptr);
          for (int k = 0; can && plugged && k < 300 && !platPads(&one, 1); k++) usleep(10000);  // the system takes a moment to let us read it
          fprintf(stderr, "plug: %s\n", !can ? "no virtual device here (/dev/uinput)" : !plugged ? "pulled out" : *one.name ? one.name : platPadNote());
        } else if (c.what == "hints") {
          if (i % 30 == 0) fprintf(stderr, "hints t %.1f ctx %d pad %d %s | %s\n", t, pads.at.ctx, pads.on, game.mode == Game::PLAY ? "play" : game.mode == Game::PAUSE ? "pause" : "other", gDash.tipT > 0 ? gDash.tip.c_str() : "");
        } else if (c.what == "cruise") {
          static int l = -1;
          static float s = 0;
          if (!c.done) l = gMap.nearest(hero.p, &s, yawDir(hero.yaw), false, 60);
          if (l < 0 || hero.veh < 0) continue;
          for (s += c.n[0] * dt; s > gMap.lane[l].len;) {
            int to = -1;
            float best = 9;
            for (int k : gMap.lane[l].next)
              if (const float w = gMap.lane[k].link && gMap.lane[k].turn ? 1.f + gMap.lane[k].turn : 0.f; !traffic.geo[k].shut && w < best) best = w, to = k;
            if (to < 0) break;
            s -= gMap.lane[l].len, l = to;
          }
          vec3 d, p = gMap.at(l, std::min(s, gMap.lane[l].len), &d);
          Vehicle &v = cars.v[hero.veh];
          p.y = W.ground(p.x, p.z, v.p.y + 1).y;
          if (len(p - v.p) > 1.5f) v.p = p;
          v.v = d * c.n[0] + flat(p - v.p) * 4.f, v.health = 1;  // no speed downwards: he is put on the ground, and it would add up
          v.q = qbasis(norm(d), {0, 1, 0}), v.w = {0, 0, 0};
          mcam.yaw = atan2f(d.z, d.x);
        } else if (c.what == "bankdrive") {
          if (hero.veh < 0) continue;
          const Vehicle &car = cars.v[hero.veh];
          const vec3 f = norm(flat(car.fwd()));
          const float speed = car.speed();
          float x = 0, z = 0;
          int end = 0;
          if (!c.done) c.text.erase(0, c.text.find(',') + 1);
          in.rim = true;
          while (sscanf(c.text.c_str(), "%f,%f%n", &x, &z, &end) == 2) {
            vec3 d = vec3{x, 0, z} - flat(car.p);
            float dist = len(d);
            bool last = end == int(c.text.size());
            if (dist > (last ? 2.f : 4.8f)) {
              float turn = 2 * (f.x * d.z - f.z * d.x) / (dist * dist);
              in.steer = clampf(atanf((car.s().axF - car.s().axR) * turn) / car.s().steer, -1, 1);
              float v = std::min(c.n[0] - 2 * fabsf(in.steer), last ? dist : 20.f);
              in.gas = sat((v - speed) * .52f);
              in.brake = sat((speed - v) * .35f);
              break;
            }
            fprintf(stderr, "bankdrive %.1f %.1f at %.2f health %.2f\n", x, z, t, car.health);
            c.text.erase(0, end + 1);
          }
          if (c.text.empty()) in.hand = 1, in.brake = speed > 1.5f;
        } else if (c.what == "mallrun" || c.what == "footrun") {
          mallRun(c, want);
        } else if (c.what == "shorewalk") {
          shoreWalk(c, want, i);
        } else if (c.what == "bench") {  // see below
        } else if (c.what == "glide") {
          if (hero.veh < 0) continue;
          Vehicle &v = cars.v[hero.veh];
          static vec3 a;
          if (!c.done) a = v.p;
          const vec3 b{c.n[0], (gTown.on ? gTown.lift(c.n[0], c.n[1]) : 0) + c.n[2] + v.s().cy, c.n[1]}, d = norm(b - a);
          const float s = std::min(len(b - a), c.n[3] * (t - c.a));
          v.p = a + d * s, v.v = d * c.n[3], v.w = {0, 0, 0}, v.health = v.fuel = 1;
          v.q = qbasis(d, {0, 1, 0});
          mcam.yaw = atan2f(d.z, d.x);
        } else if (c.what == "taleman") {
          taleMan(c, want);
        } else if (c.what == "taledrive") {
          taleHands(c, want);
        } else if (c.what == "ovalran") {
          speedway.starts = std::max(speedway.starts, 1), speedway.top = (int)c.n[0];
        } else if (c.what == "hurt8") {
          hurt8((int)c.n[0]);
        } else if (c.what == "racenight") {
          raceNight(c, want);
        } else if (c.what == "ovalplay") {
          ovalHands(c, want);
        } else if (c.what == "burglar") {
          if (!c.done) thief = Thief();
          thief.step(c.n, want, i, 1 / 60.f);
        } else if (c.what == "burglog") {
          if (i % std::max(1, (int)(c.n[0] * 60)) == 0) burgleLog(t);
        } else if (c.what == "watchman") {
          watchman(want, i, 1 / 60.f);
        } else if (c.what == "oakplay") {
          oakPlay(c, want);
        } else if (c.what == "hull") {
          if (i % 12 == 0 && hero.veh >= 0) fprintf(stderr, "hull %s t %.1f kind %d health %.3f v %.1f\n", name.c_str(), t, cars.v[hero.veh].kind, cars.v[hero.veh].health, len(cars.v[hero.veh].v));
        } else if (c.what == "feel") {  // twice a second, for what gear changes
          static int k = 0;
          static float near_ = 999;  // the closest any car came since the last line
          for (auto &q : cars.v)
            if (q.on && q.driver > DR_PLAYER) near_ = std::min(near_, len(flat(q.p - hero.p)));
          if (k++ % 30 == 0) {
            fprintf(stderr, "feel %s t %.1f at %.2f %.2f v %.2f breath %.3f hp %.2f cash %ld ice %.2f temp %.1f radio %d on %d fov %.2f car %.1f load %d of %d says %s\n", name.c_str(), t, hero.p.x, hero.p.z, len(flat(hero.v)), hero.stamina, hero.hp, (long)hero.cash, Snow::ice(hero.p.x, hero.p.z, hero.p.y), gEnv.temp, (int)snd.station, (int)snd.pocket, mcam.fov, near_, gear.load(), gear.room(), gDash.tip.c_str());
            near_ = 999;
            fprintf(stderr, "feel %s has %llx worn %llx with %llx cards %llx sip %d hand %d arms %d%d%d %d %d home %d%d%d %d %d\n", name.c_str(), (unsigned long long)gear.owned, (unsigned long long)gear.worn, (unsigned long long)gear.with, (unsigned long long)cards.have, thingsPage.sip, hero.weapon, hero.has[1], hero.has[2], hero.has[3], hero.ammo[2], hero.ammo[3], gear.armHome[1], gear.armHome[2], gear.armHome[3], gear.shotsHome[2], gear.shotsHome[3]);
          }
        } else if (c.what == "ace") {  // a good hand at the stalls of the fair
          if (fair.game >= 0 && fair.fly < 0 && fair.puck == 0 && fair.puckV == 0 && fair.shots > 0 && fair.over <= 0 && fair.gt > .5f) {
            vec2 q{0, 0};
            if (fair.game == Kit::FS_BOTTLES) q = Fair::bottle(!(fair.down & 2) ? 1 : !(fair.down & 1) ? 0 : 2);
            if (fair.game == Kit::FS_DUCKS)
              for (int k = 0; k < 12; k++)
                if (const vec2 d = fair.duck(k); !(fair.down >> k & 1) && fabsf(d.x) < 1.2f) q = {d.x + (k & 1 ? -.1f : .07f), d.y + .09f};
            if (fair.game != Kit::FS_STRIKER) fair.aimX = q.x, fair.aimY = q.y;
            const vec2 h = fair.sway();
            if (fair.game == Kit::FS_STRIKER ? fair.power() > .97f : q.y > 0 && fabsf(h.x - q.x) < .05f && fabsf(h.y - q.y) < .06f) fair.shoot();
            if (fair.shots == 0) fprintf(stderr, "ace %s: game %d, cash %ld, hits %d bells %d\n", name.c_str(), fair.game, (long)hero.cash, fair.hits, fair.best);
          }
        } else if (c.what == "rail") {
          static int k = 0;
          if (k++ % 30 == 0) fprintf(stderr, "rail: t %.1f on %d car %d at %.2f %.2f %.2f, train %.1f m/s, rode %.0f, mode %d hp %.2f cash %ld, he %.1f %.1f %.1f, hour %.2f rail %.2f, room %.2f, rails %.1f m off, says %s\n", gTime, gRail.on, gRail.car, rails.l.x, rails.l.y, rails.l.z, rails.t.v, rails.rode, (int)hero.mode, hero.hp, (long)hero.cash, hero.p.x, hero.p.y, hero.p.z, gEnv.hour, gEnv.railHour(), gRail.on ? rails.room() : 0.f, *std::min_element(trains.nearD, trains.nearD + trains.line.size()), gDash.tip.c_str());
        } else if (c.what == "taleplay") {
          if (!taleDrives()) tales(c, want);
        } else if (c.what == "talemat") {
          tales(c);
        } else if (c.what == "talelog") {
          if (i % 60 == 0) tales(c);
        } else if (c.what == "giglog") {
          if (i % std::max(1, (int)(c.n[0] * 60)) == 0) {
            fprintf(stderr, "gig t %.1f at %.0f %.0f hp %.3f/%.3f soft %.1f as %d job %d phone %d offer %zu find %d/%d job %zu aboard %d clock %.0f stars %.2f rating %.2f trips %d+%d $%ld cash %ld act %d heat %.1f karma %.1f task %s", t, hero.p.x, hero.p.z, hero.veh >= 0 ? cars.v[hero.veh].health : 0, gigs.hp, gigs.soft, gigs.as, missions.cur == Missions::GIG, (int)gigs.row.size(), gigs.offer.size(), gigs.find.step, gigs.find.tries, gigs.job.size(), gigs.aboard, gigs.clock,
                    gigs.stars, gigs.rating, gigs.rides, gigs.drops, gigs.earned, hero.cash, missions.act[0].on, hero.heat, karma.v, gDash.task.c_str());
            for (auto &b : gigs.choices) fprintf(stderr, " {%s %s $%ld %s %s}", Gigs::special(b.front()), b.front().who.c_str(), Gigs::total(b), gigs.estimate(b).c_str(), b.back().to.name.c_str());
            for (auto &o : gigs.job) fprintf(stderr, " [%s %s %s $%ld heat %.2f shape %.2f done %d]", Gigs::special(o), o.who.c_str(), o.what.c_str(), o.pay, o.heat, o.shape, o.done);
            for (auto &o : gigs.offer) fprintf(stderr, " (%s: %s > %s $%ld %.0f m)", o.who.c_str(), o.from.name.c_str(), o.to.name.c_str(), o.pay, o.way);
            fprintf(stderr, " gps %s at %zu of %zu tip %s big %s line %s\n", [] {
              std::string s;
              for (auto &q : chart.route.turn) s += fmt(" %.0f:%d:%.2f:%s", q.at, q.way, q.ang, q.onto.c_str());
              return s;
            }().c_str(), chart.wayAt, chart.way.size(), gDash.tipT > 0 ? gDash.tip.c_str() : "", gDash.big.empty() ? "" : (gDash.big.front().a + ", " + gDash.big.front().b).c_str(), gDash.line.empty() ? "" : gDash.line.front().text.c_str());
          }
        } else if (c.what == "backup") {
          backUp(c.n[0], want, i);
        } else if (c.what == "tradehurt") {  // tells what each mark on the load came from (give a span)
          static float was_ = 1;
          if (trades.shape < was_ && hero.veh >= 0) {
            const Vehicle &v = cars.v[hero.veh], *b = cars.mate(v);
            fprintf(stderr, "hurt %.2f: %.3f to %.3f, felt %.1f, v %.1f, hp %.3f, hit %.1f/%.2f, trailer hp %.3f hit %.1f/%.2f bend %.0f up %.2f y %+.2f at %.0f %.0f train %d tip %s\n", t, was_, trades.shape, gigs.soft, v.speed(), v.health, v.hitV, v.hitT, b ? b->health : 0, b ? b->hitV : 0, b ? b->hitT : 0, b ? wrapPi(b->yaw() - v.yaw()) * 57.3f : 0, b ? b->up().y : 0, v.p.y - gTown.lift(v.p.x, v.p.z), v.p.x, v.p.z, [&] {
              vec3 o, w;
              bool fr;
              return b && trains.touch(b->p, 9, o, fr, w) ? (int)len(w) + 1 : 0;
            }(), gDash.tip.c_str());
          }
          was_ = trades.shape;
        } else if (c.what == "binrun") {
          binRun(i);
        } else if (c.what == "sweepall") {
          sweepAll(c.n[0], 1 / 60.f);
        } else if (c.what == "echo") {
          echo(c.n[0], c.n[1]);
        } else if (c.what == "fireplay") {
          firePlay(want, in);
        } else if (c.what == "firelog") {
          if (i % std::max(1, (int)(c.n[0] * 60)) == 0) fireLog(t);
        } else if (c.what == "view") {
          const float a = (hero.veh >= 0 ? cars.v[hero.veh].yaw() : hero.yaw) + c.n[1] * PI / 180;
          mcam.mode = (int)c.n[0], mcam.yaw = a, mcam.pitch = c.n[2] * -PI / 180, mcam.freeT = 2;
        } else if (c.what == "trainlog") {
          if (i % std::max(1, (int)(c.n[0] * 60)) == 0) trainLog(t, c.n[1] > 0);
        } else if (c.what == "armylog") {
          if (i % std::max(1, (int)(c.n[0] * 60)) == 0) armyLog(t);
        } else if (c.what == "duel") {
          duel(c, t, want);
        } else if (c.what == "range") {
          range.step(c, t, want);
        } else if (c.what == "towgap") {
          towGap(t, t + 1 / 60.f >= std::min(secs, c.b) - 1e-4f);
        } else if (c.what == "tradelog") {
          if (i % std::max(1, (int)(c.n[0] * 60)) == 0) tradeLog(t);
        } else if (c.what == "rigat") {
          if (hero.veh >= 0) {
            Vehicle &v = cars.v[hero.veh];
            ::W.stream({c.n[0], gTown.lift(c.n[0], c.n[1]), c.n[1]}, {0, 0, 0}, true);
            place(v, {c.n[0], c.n[1]}, c.n[2] * PI / 180), hero.p = v.p, mcam.yaw = v.yaw();
          }
        } else if (c.what == "reposet") {
          repoSet((int)c.n[0], (int)c.n[1], c.n[2]);
        } else if (c.what == "drivejob") {
          driveJob(c.n[0], c.n[1] > 0, want, i, t);
        } else if (c.what == "gigrun") {
          if (piloting) continue;
          if (hero.veh < 0 || !(gDash.goalOn || driveToOn) || missions.cur < 0) continue;
          if (missions.cur == Missions::STORY && c.n[2] > 0 && !(taleRoad = taleDrives(true))) continue;
          Vehicle &v = cars.v[hero.veh];
          static std::vector<vec3> w;
          static vec3 to;
          static size_t k = 0;
          static bool lastBit = false;
          const bool lastTow = missions.cur == Missions::STORY && stories.run_ && stories.run_->hook;
          float gs;
          const int gl = gigs.job.empty() ? gMap.nearest(gDash.goal, &gs, {0, 0, 0}, false, 60) : -1;  // a cab or a bus
          const vec3 end = driveToOn ? driveTo : gigs.job.empty() ? gl < 0 ? gDash.goal : gMap.at(gl, gs) : gigs.aboard ? gigs.job[gigs.job.size() > 1 && gigs.job[0].done].to.road : gigs.job[0].from.road;
          if (len(end - to) > 1 || w.empty() || !c.done) w = gMap.route(v.p, end, v.fwd()), to = end, k = 1, lastBit = false;
          if (c.n[2] > 0 && missions.cur == Missions::STORY && !lastBit && len(flat(end - v.p)) < 14) lastBit = true, w = {v.p, gDash.goal}, k = 1;  // off the street, onto the lot
          const float left = len(flat((lastBit ? gDash.goal : end) - v.p)), hand = c.n[1] <= 0 ? 3 : gigs.job.empty() ? 9 + len(v.v) * .5f : 5 + len(v.v) * .42f;
          if (gigs.job.empty()) v.health = v.fuel = 1, v.broken = 0, v.wrecked = false;  // it goes through traffic without looking: only the time is wanted
          if (gigs.job.empty() && i % 600 == 0) fprintf(stderr, "run t %.0f: job %d at step %d, %.0f m to go, %.1f m/s, $%ld on the shift, %s\n", t, missions.cur, missions.st, left, len(v.v), missions.shift, gDash.task.c_str());
          while (k + 1 < w.size() && len(flat(w[k] - v.p)) < hand) k++;
          if (k >= w.size()) continue;
          static vec3 spot;
          static float spotT = 0;
          if (len(v.p - spot) > 10 || spotT > gTime) spot = v.p, spotT = gTime;
          if (c.n[2] > 0 && hero.heat > 0) police.clear();  // it rams people, and that is not what is tested
          if (c.n[2] > 0 && gTime - spotT > 90) {  // wedged in: this driver is not clever enough. On by a stretch, and the log says so
            size_t j = k;
            while (j + 1 < w.size() && len(flat(w[j] - v.p)) < 20) j++;
            const vec3 d = norm(flat(w[j] - w[j - 1]) + vec3{1e-4f, 0, 0}), p = w[j];
            v.p = onLand(p + vec3{0, 1, 0}) + vec3{0, .2f, 0}, v.q = qbasis(d, {0, 1, 0}), v.v = v.w = {0, 0, 0}, hero.p = v.p;
            if (Vehicle *t = lastTow ? missions.veh(stories.run_->ch.step[stories.run_->at].slot) : nullptr) t->p = onLand(p - d * (v.s().half.x + t->s().half.x + 3) + vec3{0, 1, 0}) + vec3{0, .2f, 0}, t->q = v.q, t->v = t->w = {0, 0, 0};
            fprintf(stderr, "run: wedged in at %.0f %.0f, moved on by %.0f m\n", spot.x, spot.z, len(v.p - spot));
            spotT = gTime;
          }
          const float top = std::min(c.n[0], sqrtf(std::max(0.f, 2 * 3.f * (left - 3))));
          vec3 d = norm(flat(w[k] - v.p) + vec3{1e-4f, 0, 0});
          if (c.n[1] > 0) {
            const vec3 f = norm(flat(v.fwd()));
            static float moved = 1e9f, past = -99;  // stands behind somebody who never leaves: back a little, then by on the left
            float at;
            const int on = gMap.nearest(v.p, &at, f, false, 6);
            const Lane *q = on >= 0 ? &gMap.lane[on] : nullptr;
            const bool red = q && q->n1 >= 0 && gMap.node[q->n1].signal && gMap.lamp(*q, gTime) != SG_GREEN && q->len - at < 45;
            if (len(v.v) > .8f || moved > gTime || red) moved = gTime;
            if (gTime - moved > 16) past = moved = gTime;
            const float by = gTime - past;
            if (by < 7) d = norm(d + vec3{f.z, 0, -f.x} * (by < 4.5f ? .45f : 0.f));
            const float off = f.x * d.z - f.z * d.x, slow = [&] {
              float o = top, run = 0;
              vec3 was_ = f;
              for (size_t i = k; i + 1 < w.size() && run < 10 + len(v.v) * 2.4f; i++) {  // what lies ahead: bends, a red light, somebody else
                const vec3 e = flat(w[i + 1] - w[i]);
                if (len(e) < .2f) continue;
                run += len(e);
                const float g = 1 - dot(was_, norm(e));
                if (g > .12f) o = std::min(o, sqrtf((g > .5f ? 21.f : 42.f) + 2 * 2.6f * std::max(0.f, run - 6)));
              }
              if (red) o = std::min(o, sqrtf(2 * 2.6f * std::max(0.f, q->len - at - 3.5f)));
              for (auto &e : trains.cross)
                if (const vec3 r = flat(e.p - v.p); e.shut > .02f && dot(r, f) > 5 && dot(r, f) < 60 && fabsf(f.x * r.z - f.z * r.x) < 9) o = std::min(o, sqrtf(2 * 2.2f * std::max(0.f, dot(r, f) - e.half - v.s().half.x - 4)));
              for (auto &e : cars.v)
                if (const vec3 r = flat(e.p - v.p); by > 5 && e.on && e.id != v.id && dot(r, f) > 0 && dot(r, f) < 32 && fabsf(f.x * r.z - f.z * r.x) < 2.1f) o = std::min(o, std::max(0.f, dot(e.v, f)) + sqrtf(2 * 2.4f * std::max(0.f, dot(r, f) - v.s().half.x - e.s().half.x - 2.5f)));
              return o;
            }();
            want[K_RIGHT] = off > .05f + (i % 6) * .03f, want[K_LEFT] = off < -.05f - (i % 6) * .03f;
            if (by < 2) {
              want[K_DOWN] = true, want[K_LEFT] = want[K_RIGHT] = want[K_UP] = false;
              continue;
            }
            want[K_UP] = dot(v.v, f) < (by < 7 ? std::min(slow, 3.f) : slow), want[K_DOWN] = dot(v.v, f) > slow + 1.2f || (left < 6 && dot(v.v, f) > .4f);
          } else if (top > .5f) {
            v.v = d * top + vec3{0, std::min(0.f, v.v.y), 0}, v.w = {0, 0, 0};
            v.q = qlerp(v.q, qbasis(d, {0, 1, 0}), .2f);
            if (Bike &b = gBikes[hero.veh]; v.s().cls != VC_CAR && b.gen == v.gen) b.s = top, b.lastV = v.v;
          } else
            v.v = {0, v.v.y, 0};
          mcam.yaw = lerpAng(mcam.yaw, v.yaw(), .05f);
        } else if (c.what == "unreal") {
          static Backed b;
          if (!c.done) b = Backed();
          unreal(b, t);
          if (t + 1 / 60.f >= std::min(secs, c.b) - 1e-4f) fprintf(stderr, "backing: unreal in %.0f s: %d parked, %d in traffic, %.2f s in all; %d drove through something parked; at most %d in the pool, %d of them others\n", t - c.a, b.bad[0], b.bad[1], b.wild / 60.f, b.bad[2], b.touched, b.contacts);
        } else if (c.what == "parked") {  // as gather() draws them
          struct Was {
            bool on;
            vec3 p;
            int tick;
          };
          static std::map<uint32_t, Was> was;
          static int came = 0, went = 0, hid = 0, ghost = 0, ticks = 0, through = 0;
          if (!c.done) was.clear(), came = went = hid = ghost = ticks = through = 0;
          const vec3 eye = player.camEye, look = yawDir(mcam.yaw);
          int far_ = 0;
          for (int k : traffic.near_) {
            const Traffic::Spot &o = traffic.spot[k];
            const float D = len(o.p - eye);
            const bool drawn = o.car < 0 && o.in && gTime - o.gone >= 900;
            bool on = o.car >= 0 || drawn;
            for (auto &v : cars.v) on |= v.on && v.gen == o.id;  // knocked out of its place, but there
            far_ += drawn && D < 40;
            through += drawn && D < 60 && traffic.occupied(o);
            auto [e, fresh] = was.try_emplace(o.id, Was{on, o.p, i});
            const bool turned = fresh ? on && D < 248 && ticks > 0 : e->second.on != on;
            e->second = {on, o.p, i};
            if (!turned || D > 248) continue;
            const vec3 q = o.p + vec3{0, 1, 0} - eye;
            const bool front = dot(q, look) > .62f * len(q), open = front && W.clear(eye, o.p + vec3{0, 1, 0});
            if (!open) {
              hid++;
              continue;
            }
            (on ? came : went)++;
            fprintf(stderr, "parked t %.1f hour %.2f: %s %s %.0f m off at %.0f %.0f, home %d\n", t, gEnv.hour, VEH[o.kind].name, on ? "appears" : "vanishes", D, o.p.x, o.p.z, o.home);
          }
          for (auto e = was.begin(); e != was.end();)  // off the list although it could still be seen
            if (e->second.tick != i) {
              if (const float D = len(e->second.p - eye); e->second.on && D < 248) went++, fprintf(stderr, "parked t %.1f: dropped %.0f m off\n", t, D);
              e = was.erase(e);
            } else
              ++e;
          ghost = std::max(ghost, far_), ticks++;
          if (ticks % 600 == 0) fprintf(stderr, "parked t %.0f hour %.2f at %.0f %.0f v %.1f: %zu places near, %d appeared and %d vanished in the picture, %d out of it; at most %d only drawn within 40 m, %d times one drawn through something\n", t, gEnv.hour, hero.p.x, hero.p.z, len(hero.v), traffic.near_.size(), came, went, hid, ghost, through);
        } else if ((c.what == "clear" || c.what == "guests") && c.span) {
          act(c);
        } else if (c.what == "streets" && c.span) {
          streetTraffic(t);
        } else if (c.what == "swims") {
          if (fmodf(gTime, 1) < DT) fprintf(stderr, "swims: %.1f at %.1f %.1f %.1f, %.2f over the water, mode %d act %d\n", gTime, hero.p.x, hero.p.y, hero.p.z, hero.p.y - gTown.waterAt(hero.p.x, hero.p.z), (int)hero.mode, player.act);
        } else if (c.what == "under") {
          want[K_UP] = under(c, t);
        } else if (c.what == "plain") {
          clean = K;
        } else if (c.what == "shopword" || c.what == "roll_" || c.what == "dolly" || c.what == "boom") {
          // Read before the first frame.
        } else if (c.what == "mic") {
          mic = c.n[0] > 0;
        } else if (c.what == "track") {
          film.track = &c;
        } else if (c.what == "mount") {
          film.fixed = &c;
        } else if (c.what == "feature" && !c.done) {
          OvalTake::show(c.n[0], 0, false, false);
          gEnv.hour = c.n[1];
        } else if (c.what == "skin") {
          R.skin.on = c.n[0] != 0;
        } else if (c.what == "motion") {
          recordedWalk.on = hadMotion && c.n[0] != 0;
          if (c.n[0] && !hadMotion) fprintf(stderr, "play: recorded walks unavailable, check people.motion and GRIDLOCK_MOTION\n");
        } else if (c.what == "action") {
          action((int)c.n[0], c.n[1] + (t - c.a) * c.n[2]);
        } else if (c.what == "acting") {
          for (auto &o : gShown) {
            o.n.yaw += c.n[0] * PI / 180 * dt;
            o.n.talk = damp(o.n.talk, sat(c.n[1]), 4, dt);
            if (c.n[2]) {
              if (o.n.pose != PK_SIT) o.n.a = 0;
              o.n.p.y += .46f;
              o.n.pose = PK_SIT;
              o.n.a = c.n[2] == 2 ? 1.f : sat(o.n.a + 1.5f * c.n[2] * dt);
            }
          }
        } else if (c.what == "stroll") {
          strolls = &c;
          struct Contact { vec3 point{}; bool planted = false; };
          static std::vector<std::array<Contact, 2>> was;
          static double slid = 0, went = 0;
          static std::vector<Footwork> feet;
          if (!c.done || was.size() != gShown.size()) was.assign(gShown.size(), {}), feet.assign(gShown.size(), {}), slid = went = 0;
          const float pace = std::max(0.f, c.n[0] + (t - c.a) * c.n[6]);
          for (size_t k = 0; k < gShown.size(); k++) {
            NpcS &o = gShown[k].n;
            const int rig = gShown[k].rig;
            const Look &l = gShown[k].l;
            const float v = pace * (rig >= 0 || gShown[k].keepPace ? 1.f : 1 - .32f * smooth(.5f, 1.05f, l.age)), d = v * dt;
            const float stride = rig >= 0 ? rocketCast.actor[rig].walk.stride : cycleOf(l, v);
            const float rate = TAU / stride;
            if (recordedWalk.on && rig < 0 && o.speed == 0 && v > 0)
              o.phase = TAU * ((o.id % 5) & 1 ? .17f : .67f);
            o.speed = v, o.phase += d * rate, o.p += yawDir(o.yaw) * d;
            o.p.y = ::W.ground(o.p.x, o.p.z, o.p.y + .3f).y;
            if (rig >= 0) { gShown[k].rigTime += dt; continue; }
            if (!measureWalk) continue;
            Skel s = walkSkel(o.p, o.yaw, o.phase, v, 0, 0, false, l, o.id);
            feet[k].fit(s, o, l, t);
            for (int q = 0; q < 2; q++) {
              const vec3 an = s.j[q ? J_ANR : J_ANL], f = norm(s.j[q ? J_TOER : J_TOEL] - an);
              // Undo the roll about heel, ball and toe to measure the same point throughout support.
              const vec2 roll = shoeRoll(f.y, len(flat(f)));
              Contact &w = was[k][q];
              const vec3 point = flat(an) - norm(flat(f)) * (roll.x * l.scale);
              const bool planted = an.y - o.p.y - roll.y * l.scale <= .003f;
              if (planted && w.planted) slid += len(point - w.point), went += d;
              w = {point, planted};
            }
          }
          if (measureWalk && went > 0 && i % 60 == 0) fprintf(stderr, "stroll: planted feet slide %.1f %% of the way\n", 100 * slid / went);
        } else if (c.what == "from" || c.what == "stand" || c.what == "towcam" || c.what == "golfeye") {
          from = &c;
        } else if (c.what == "platter") {
          platter = &c;
        } else if (c.what == "closeup") {
          closeup = &c;
        } else if (c.what == "eye") {
          eye = &c;
        } else if (c.what == "behind") {
          if (!c.done) {
            const int leaf = (int)c.n[0], fx = (int)c.n[1];
            const float far = c.n[2] > 0 ? c.n[2] : 1.6f;
            Kit::FrontDoor d;
            float bd = 1e9f;
            int count = 0;
            {
              std::lock_guard<std::mutex> l(Kit::doorLock());
              count = (int)Kit::frontDoors().size();
              for (auto &e : Kit::frontDoors())
                if (const float g = len(e.second.at() - hero.p); e.second.leaf == leaf && g < bd) bd = g, d = e.second;
            }
            const vec3 p = d.at(), e = xform(d.X, {.35f, 0, far}), v = p - e;
            fprintf(stderr, "behind: leaf %d of %d doors, %.0f m off at %.1f %.1f, lamp %.2f\n", leaf, count, bd, p.x, p.z, d.lamp.y);
            burgle.stir.fx = fx, burgle.stir.t = 0, burgle.stir.p = p, burgle.stir.in = atan2f(v.z, v.x), burgle.stir.door = d, burgle.stir.seen = bd < 1e8f;
            c.n[0] = e.x, c.n[1] = p.y + 1.5f - gTown.lift(e.x, e.z), c.n[2] = e.z, c.n[3] = atan2f(v.z, v.x) * 180 / PI, c.n[4] = 0;
            c.done = true;
          }
          eye = &c;
        } else if (c.what == "lens") {
          lens = c.n[0];
        } else if (c.what == "aboard") {
          const int k = (int)c.n[0];
          if (!c.done) {
            with = -1;
            for (int e = 0; e < Traffic::AG; e++)
              if (const auto &a = traffic.ag[e]; a.on && a.st == Traffic::T_DRIVE && (a.v > 8 || k > 99) && (k > 99 ? learns(a.kind, a.col) : k < 0 ? a.kind <= VK_SUV || modern(a.kind) : a.kind == k) && (with < 0 || len(a.p - hero.p) < len(traffic.ag[with].p - hero.p))) with = e;
            if (k > 99 && with < 0)  // none about: the nearest small car takes a pupil
              for (int e = 0; e < Traffic::AG; e++)
                if (const auto &a = traffic.ag[e]; a.on && a.st == Traffic::T_DRIVE && a.kind == VK_HATCH && (with < 0 || len(a.p - hero.p) < len(traffic.ag[with].p - hero.p))) with = e;
            if (k > 99 && with >= 0) {
              auto &a = traffic.ag[with];
              a.col = LEARNER, a.shy = 3, a.rude = 0, a.head = 2.2f, a.s0 = 3.4f, a.A = 1;
              if (a.car >= 0) cars.v[a.car].col = LEARNER;
            }
            withGen = with < 0 ? 0 : traffic.ag[with].gen;
            fprintf(stderr, "aboard: %s\n", with < 0 ? "nobody" : VEH[traffic.ag[with].kind].name);
          }
          if (with >= 0 && traffic.ag[with].on && traffic.ag[with].gen == withGen) hero.p = traffic.ag[with].p + vec3{0, 9, 0}, hero.v = {0, 0, 0}, traffic.last = hero.p, hide = true, aboard = &c;
        } else if (c.what == "porch") {
          if (!c.done) {
            std::vector<std::pair<float, const TownHouse *>> near_;
            for (int b = gTown.iz(hero.p.z - 90); b <= gTown.iz(hero.p.z + 90); b++)
              for (int a = gTown.ix(hero.p.x - 90); a <= gTown.ix(hero.p.x + 90); a++)
                for (auto &h : gTown.get(a, b).house)
                  if (h.plan.style && h.main < (int)h.p.size()) near_.push_back({len(h.p[h.main] - vec2{hero.p.x, hero.p.z}), &h});
            std::sort(near_.begin(), near_.end());
            const size_t k = (size_t)c.n[2];
            if (k < near_.size()) {
              const TownHouse &h = *near_[k].second;
              const vec2 A = h.p[(h.main + 1) % h.p.size()], B = h.p[h.main], u = norm(B - A), out{-u.y, u.x}, m = (A + B) * .5f;
              const float g = c.n[1] * PI / 180;
              const vec2 e = m + (out * cosf(g) + u * sinf(g)) * c.n[0], d = m - e;
              fprintf(stderr, "porch: %s, %d, at %.0f %.0f\n", gTown.homely[h.plan.style - 1].get("note", "?"), h.plan.year, m.x, m.y);
              c.n[0] = e.x, c.n[1] = c.n[3] > 0 ? c.n[3] : 1.6f, c.n[2] = e.y, c.n[3] = atan2f(d.y, d.x) * 180 / PI;
            }
            c.done = true;
          }
          eye = &c;
        } else if (c.what == "hide") {
          hide = true;
        } else if (c.what == "snap") {
        } else if (c.what == "me") {
          if (i % 12 == 0 && hero.veh >= 0) {
            const Vehicle &o = cars.v[hero.veh];
            const float f = dot(o.v, o.fwd()), z = dot(o.v, cross(o.fwd(), vec3{0, 1, 0}));
            fprintf(stderr, "me y %.2f pitch %.0f t %.1f v %.1f slip %.0f surf %d turn %.2f at %.0f %.0f stars %d %s\n", o.p.y - terrainY(o.p.x, o.p.z, o.p.y), asinf(clampf(o.fwd().y, -1, 1)) * 57.3f, t, len(o.v), len(o.v) > 2 ? atan2f(z, f) * 57.3f : 0.f, W.ground(o.p.x, o.p.z, o.p.y + .5f).surf, o.w.y, o.p.x, o.p.z, hero.stars(), police.why.c_str());
          }
        } else if (c.what == "talllog") {
          int hurt = 0, down = 0;
          for (auto &q : ::W.props) hurt += q.tall() && q.hurt && !q.broken, down += q.tall() && q.broken;
          if (i % 15 == 0 && hero.veh >= 0) fprintf(stderr, "tall t %.1f v %.1f past %.1f, %d torn %d down\n", t, len(cars.v[hero.veh].v), dot(cars.v[hero.veh].p - gTallAt, cars.v[hero.veh].fwd()), hurt, down);
        } else if (c.what == "board") {
          static const char *const st[] = {"roll", "air", "grind", "bail"};
          const Ground g = ::W.ground(sk8.pos.x, sk8.pos.z, sk8.pos.y + .1f);
          if (i % 6 == 0)
            fprintf(stderr, "board t %.1f %s v %.1f at %.1f %.1f up %.2f surf %d solid %d %s\n", t, st[sk8.st], len(sk8.vel), sk8.pos.x, sk8.pos.z, sk8.pos.y - terrainY(sk8.pos.x, sk8.pos.z), g.surf, g.id >= 0 ? (int)::W.sol[g.id].t : -1,
                    sk8.st == SK_GRIND && sk8.rail >= 0 && ::W.rails[sk8.rail].name ? ::W.rails[sk8.rail].name : sk8.banner.c_str());
        } else if (c.what == "ramble") {
          static std::vector<vec3> at;
          static Rng r(7);
          static int f, sunk, flung, spun, stuck, falls, bad, place_, was;
          static float held_, idle;
          static bool k_[K_COUNT];
          static vec3 v0, p0;
          static double way;
          if (i == (int)(c.a * 60)) {
            at.clear(), f = sunk = flung = spun = stuck = falls = bad = was = 0, idle = 0, place_ = (int)c.n[1] - 1, r = Rng(7 + (int)c.n[1]), way = 0;
            std::vector<vec3> kind[5];
            for (auto &q : gTown.thing)
              if (gTown.looks[q.look].is("type", "playground")) kind[0].push_back({q.p.x, 0, q.p.y});
            for (auto &q : gTown.poi) if (q.kind == 6 || q.kind == 12 || q.kind == 4) kind[q.kind == 6 ? 0 : 1].push_back({q.p.x, 0, q.p.y});
            for (auto &q : gCross.strip) kind[2].push_back(q.p);
            for (auto &q : gTown.road) if (q.bridge() || q.tunnel()) kind[q.bridge() ? 3 : 4].push_back(q.p[0]);
            for (size_t e = 0; e < 60; e++)
              for (auto &q : kind) if (!q.empty()) at.push_back(q[(e * 7 + 3) % q.size()]);
          }
          const auto tell = [&](const char *w) {
            const Vehicle &o = cars.v[std::max(0, hero.veh)];
            const Bike &b = gBikes[o.id];
            bad++;
            fprintf(stderr, "ramble: %s t %.2f place %d mode %d at %.1f %.1f, %.2f over the ground, v %.1f %.1f %.1f before %.1f %.1f %.1f, turn %.1f pitch %.0f lean %.0f, walk %d %s\n", w, t, place_, b.mode, o.p.x, o.p.z, o.p.y - ::W.ground(o.p.x, o.p.z, o.p.y + .6f).y, o.v.x, o.v.y, o.v.z, v0.x, v0.y, v0.z, b.yawV, b.th * 57.3f, b.ln * 57.3f, b.walk, sk8.banner.c_str());
          };
          if (f % 1500 == 0 || (f % 1500 < 1380 && hero.mode != PM_BIKE && (idle += 1 / 60.f) > 3)) {
            const bool next = f % 1500 == 0;
            if (next) {
              place_++;
              const vec3 q = at[place_ % at.size()];
              ::W.stream(gTown.up(q), {0, 0, 0}, true);
              traffic.sweep(q, 60);
              p0 = player.freeNear(gTown.up(q) + vec3{r.r(-9, 9), .5f, r.r(-9, 9)}, gTown.lift(q.x, q.z) + 2);
            } else p0 = player.freeNear(hero.p, hero.p.y + 1);
            idle = 0;
            hero.hp = 1, hero.dead = false, police.clear();
            for (auto &o : cars.v) if (o.on && VEH[o.kind].cls == VC_BICYCLE) cars.remove(o.id);
            hero.veh = -1;
            player.toFoot(onLand(p0), r.r(-PI, PI));
            if (const int e = cars.spawn((int)c.n[0], hero.p, hero.yaw); e >= 0) player.enter(e);
            v0 = {0, 0, 0}, held_ = 0;
          }
          f++;
          if (f % 1500 > 1380) k_[K_UP] = false;
          if (f % 45 == 0) {
            k_[K_UP] = r.chance(.9f), k_[K_DOWN] = !k_[K_UP] && r.chance(.7f), k_[K_MANUAL] = r.chance(.4f);
            k_[K_LEFT] = r.chance(.16f), k_[K_RIGHT] = !k_[K_LEFT] && r.chance(.18f), k_[K_OLLIE] = r.chance(.06f), k_[K_X] = r.chance(.04f), k_[K_BOARD] = r.chance(.03f);
          }
          for (int e : {K_UP, K_DOWN, K_LEFT, K_RIGHT, K_MANUAL, K_OLLIE, K_X, K_BOARD}) want[e] = k_[e] && (e != K_BOARD || f % 45 == 0);
          if (hero.mode == PM_BIKE && hero.veh >= 0) {
            const Vehicle &o = cars.v[hero.veh];
            const Bike &b = gBikes[o.id];
            idle = 0, way += len(o.v) / 60;
            const float g = ::W.ground(o.p.x, o.p.z, o.p.y + .6f).y;
            const vec3 d = o.v - v0;
            if (o.p.y < g - .22f && b.mode != BM_TUMBLE && !b.man && fabsf(b.th) < .5f) { if (held_++ == 12) sunk++, tell("sunk"); } else held_ = 0;
            if (b.mode != BM_TUMBLE) if (d.y > 5.5f || len(flat(o.v)) > len(flat(v0)) + 3.f || len(o.v) > 24) flung++, tell("flung");
            if (b.mode == BM_ROLL && fabsf(b.yawV) > 7 && b.landT > .1f && b.rev == 0 && fabsf(fabsf(b.yawV) - 8.5f) > .2f) spun++, tell("spun");
            if (!(fabsf(o.p.x) < 1e6f) || o.p.y < gTown.lift(o.p.x, o.p.z) - 9) tell("lost");
            v0 = o.v;
            if (f % 600 == 0) { if (len(o.p - p0) < .5f && k_[K_UP]) stuck++, tell("stuck"); p0 = o.p; }
            was = 1;
          } else if (was) was = 0, falls++;
          if (t + .02f > c.b || i % 3600 == 0) fprintf(stderr, "ramble t %.0f: %s, %d places, %.1f km, falls %d, under the ground %d, flung %d, spun %d, stuck %d, %s\n", t, VEH[(int)c.n[0]].name, place_ + 1, way / 1000, falls, sunk, flung, spun, stuck, sk8.banner.c_str());
        } else if (c.what == "course") {
          static std::vector<vec3> way;
          static float at, off, spd, taps, began_, sumOff;
          static int n_, fell, key_;
          static bool told;
          if (!c.done) {
            way.clear(), at = off = taps = sumOff = 0, n_ = fell = key_ = 0, began_ = t, told = false;
            const int k = (int)c.n[0];
            float s = 0;
            int l = gMap.nearest(hero.p, &s, yawDir(hero.yaw), false, 60);
            const auto line = [&](int id, float a, float b, vec3 shift, float fade) {
              for (float q = a; q < b; q += 1) way.push_back(gMap.at(id, q) + shift * (1 - smooth(0, fade, q - a)));
            };
            vec3 d, p = l >= 0 ? gMap.at(l, s, &d) : hero.p;
            const vec3 r{-d.z, 0, d.x};
            if (k == 1 || k == -1) {
              vec3 shift{0, 0, 0};
              for (int turns = 0, guard = 0; l >= 0 && guard < 30; guard++) {
                int to = -1, on = l;
                const bool wants = turns < (int)c.n[2];
                fprintf(stderr, "course: lane %d of %s, %.0f m, %zu ways on, turns %d\n", l, gTown.on && gMap.lane[l].road >= 0 ? gTown.text(gTown.road[gMap.lane[l].road].name) : "?", gMap.lane[l].len, gMap.lane[l].next.size(), turns);
                for (int side = 0; side < 2 && wants && to < 0; side++)
                  for (int e = l, m = 0; e >= 0 && m < 5 && to < 0; m++, e = side ? gMap.lane[e].left : gMap.lane[e].right)
                    for (int o : gMap.lane[e].next)
                      if (gMap.lane[o].link && gMap.lane[o].turn == k && gMap.lane[gMap.lane[o].next.empty() ? o : gMap.lane[o].next[0]].len > 40) to = o, on = e;
                if (to >= 0 && gMap.lane[l].len - s < 25 && on != l) to = -1;
                if (to < 0) on = l;
                if (to < 0)
                  for (int o : gMap.lane[l].next)
                    if (gMap.lane[o].turn == 0) to = o;
                if (to < 0 && !gMap.lane[l].next.empty()) to = gMap.lane[l].next[0];
                if (on != l && gMap.lane[on].n1 == gMap.lane[l].n1) shift = shift + gMap.at(l, s) - gMap.at(on, s);
                line(on, s, gMap.lane[on].len, shift, 22);
                shift = {0, 0, 0};
                if (to < 0) break;
                if (gMap.lane[to].link) line(to, 0, gMap.lane[to].len, shift, 1);
                turns += gMap.lane[to].link && gMap.lane[to].turn == k;
                l = !gMap.lane[to].link ? to : gMap.lane[to].next.empty() ? -1 : gMap.lane[to].next[0], s = 0;
                if (!wants) break;
              }
            } else if (k == 2) {
              for (float q = 0; q < 150; q += 1) {
                const float u = q - 24;
                way.push_back(p + d * q + r * (-2.8f * (u < 0 ? smooth(-18, 0, u) : u > 80 ? -smooth(98, 80, u) : cosf(u / 16 * PI))));
              }
              for (int e = 0; e < 6; e++)
                if (const int q = cars.spawn(e % 2 ? VK_COMPACT : VK_SEDAN, onLand(p + d * (24 + 16.f * e) + vec3{0, .5f, 0}), atan2f(d.z, d.x), VM_PARKED); q >= 0) fprintf(stderr, "course: car at %.1f %.1f, the line there %.1f %.1f\n", cars.v[q].p.x, cars.v[q].p.z, way[24 + 16 * e].x, way[24 + 16 * e].z);
            } else if (k == 3) {
              for (float q = 0; q < 14; q += .5f) way.push_back(p + d * q + r * (1.2f * smooth(0, 10, q)));
              const vec3 m = p + d * 14.f + r * (1.2f - 2.5f);
              for (float a = 0; a < PI; a += .2f) way.push_back(m + r * (2.5f * cosf(a)) + d * (2.5f * sinf(a)));
              for (float q = 0; q < 25; q += .5f) way.push_back(m - r * 2.5f - d * q);
            } else {
              vec3 m = hero.p;
              float best = 1e9f, R = c.n[2];
              for (auto &q : gTown.poi)
                if (q.kind == 6)
                  if (const float e = len(flat(vec3{q.p.x, 0, q.p.y} - hero.p)); e < best) best = e, m = {q.p.x, 0, q.p.y};
              ::W.stream(gTown.up(m), {0, 0, 0}, true);
              const auto open = [&](vec3 o, float R) {
                float was = -1e9f;
                for (float a = 0; a < TAU; a += .5f / R) {
                  vec3 q = o + vec3{cosf(a), 0, sinf(a)} * R, w;
                  q.y = gTown.lift(q.x, q.z) + .1f;
                  const Ground g = ::W.ground(q.x, q.z, q.y + 1.5f);
                  vec3 e = {q.x, g.y, q.z};
                  if (::W.collide(e, .45f, .22f, 1.6f, w) || g.surf == SF_GRASS || (was > -1e8f && fabsf(g.y - was) > .12f)) return false;
                  was = g.y;
                }
                return true;
              };
              bool ok = false;
              if (R <= 0)
                for (R = 11; R > 3.4f && !ok; R -= .5f)
                  for (float x = -20; x <= 20 && !ok; x += 1.5f)
                    for (float z = -20; z <= 20 && !ok; z += 1.5f)
                      if (open(m + vec3{x, 0, z}, R)) ok = true, m = m + vec3{x, 0, z}, R += .5f;
              fprintf(stderr, "course: skate park, circle of %.1f m at %.0f %.0f, %s\n", R, m.x, m.z, ok ? "open" : "none found");
              for (float a = 0; a < TAU * 1.15f; a += 1 / R) way.push_back(m + vec3{cosf(a), 0, sinf(a)} * R);
              player.toFoot(onLand(way[0] + vec3{0, .5f, 0}), PI / 2);
              const int e = cars.spawn(VK_BMX, hero.p, hero.yaw);
              if (e >= 0) player.enter(e);
              mcam.yaw = cam.yaw = hero.yaw;
            }
            for (int e = 0; e < 3 && (k == 1 || k == -1); e++) {
              auto o = way;
              for (size_t q = 1; q + 1 < way.size(); q++) way[q] = (o[q - 1] + o[q] * 2.f + o[q + 1]) * .25f;
            }
            float L = 0;
            for (size_t q = 1; q < way.size(); q++) L += len(flat(way[q] - way[q - 1]));
            fprintf(stderr, "course %d: %zu points, %.0f m\n", k, way.size(), L);
          }
          if (way.size() < 5 || hero.veh < 0 || hero.mode != PM_BIKE) {
            if (!fell && way.size() > 4 && t > began_ + 1) fell = 1, fprintf(stderr, "course: FELL at %.1f %.1f, point %d, %s\n", hero.p.x, hero.p.z, n_, sk8.banner.c_str());
            continue;
          }
          const Vehicle &o = cars.v[hero.veh];
          const Bike &b = gBikes[o.id];
          for (int e = 0; e < 6 && n_ + 1 < (int)way.size(); e++)
            if (len(flat(way[n_ + 1] - o.p)) < len(flat(way[n_] - o.p))) n_++;
          const vec3 a_ = way[std::max(0, n_ - 1)], z_ = way[std::min((int)way.size() - 1, n_ + 1)], u = norm(flat(z_ - a_)), e_ = flat(o.p - way[n_]);
          const float side = fabsf(e_.x * -u.z + e_.z * u.x), v = std::max(.5f, b.s);
          off = std::max(off, side), sumOff += side;
          at += 1;
          if (n_ + 3 >= (int)way.size()) {
            if (!told) told = true, fprintf(stderr, "course %.0f RESULT: there after %.1f s, at most %.2f m off the line, %.2f on average, %.0f key presses to steer, %s\n", c.n[0], t - began_, off, sumOff / at, taps, fell ? "FELL" : "no fall");
            want[K_DOWN] = b.s > .8f;
            continue;
          }
          const auto ahead = [&](float m) {
            int q = n_;
            for (; q + 1 < (int)way.size() && m > 0; q++) m -= len(flat(way[q + 1] - way[q]));
            return way[q];
          };
          float bend = 0;  // the sharpest curve within the way he needs to slow down
          for (float m = 0; m < 3 + v * 1.9f; m += 1.5f) {
            const vec3 x = flat(ahead(m + 1.5f) - ahead(m)), y = flat(ahead(m + 3) - ahead(m + 1.5f));
            if (len(x) > .3f && len(y) > .3f) bend = std::max(bend, fabsf(wrapPi(atan2f(y.z, y.x) - atan2f(x.z, x.x))) / 1.5f);
          }
          spd = std::min(c.n[1], sqrtf(.24f * 9.81f / std::max(.002f, bend)));
          want[K_UP] = b.s < spd - .2f, want[K_DOWN] = b.s > spd + .7f;
          const vec3 to = flat(ahead(1.3f + v * .75f) - o.p), f = yawDir(b.yaw);
          const float al = atan2f(f.x * to.z - f.z * to.x, dot(f, to)), lean = atanf(clampf(v * v * 2 * sinf(al) / std::max(1.f, len(to)) / 9.81f, -.5f, .5f)), now = b.ln + b.lnV * .30f;
          if (i % 5 == 0) {  // twelve times a second: a finger, not a machine
            const float dead = clampf(.045f * v * v / 16, .012f, .045f);
            const int k = lean - now > dead ? 1 : lean - now < -dead ? -1 : 0;
            taps += k && k != key_, key_ = k;
          }
          want[K_RIGHT] = key_ > 0, want[K_LEFT] = key_ < 0;
        } else if (c.what == "legs") {
          if (i % 6 == 0 && hero.veh >= 0) {
            const Vehicle &o = cars.v[hero.veh];
            const Bike &b = gBikes[o.id];
            const vec3 f = yawDir(b.yaw);
            const Ground g = ::W.ground(o.p.x, o.p.z, o.p.y + .3f);
            fprintf(stderr, "legs t %.1f kmh %.1f grade %.1f lean %.1f yaw %.1f radius %.1f slip %.1f pitch %.1f up %.2f off %.3f mode %d hero %d surf %d at %.1f %.1f %s | rpm %.0f W %.0f fresh %.2f wash %.2f nose %.2f walk %d v %.2f\n", t, b.s * 3.6f, -dot(g.n, f) / g.n.y * 100, b.ln * 57.3f, b.yaw * 57.3f,
                    fabsf(b.yawV) > .01f ? fabsf(b.s / b.yawV) : 0.f, b.slip * 57.3f, b.th * 57.3f, o.p.y, o.p.y - g.y, b.mode, (int)hero.mode, g.surf, o.p.x, o.p.z, sk8.banner.c_str(), b.legs.rpm, b.legs.watts, hero.stamina, b.wash, b.nose, b.walk, len(o.v));
          }
        } else if (c.what == "springs") {  // how it lies on its springs, ten times a second: height, degrees, side grip in g, springs 0 hanging .. 1 at the stop, wheels down
          static vec3 v0;
          if (i % 6 == 0 && hero.veh >= 0) {
            const Vehicle &o = cars.v[hero.veh];
            const vec3 a = (o.v - v0) * 10.f;
            v0 = o.v;
            fprintf(stderr, "spring t %.1f v %.1f over the ground %.2f pitch %.1f roll %.1f side %.2f along %.2f susp %.2f %.2f %.2f %.2f down %d%d%d%d kerb %.2f\n", t, len(o.v),
                    o.p.y - W.ground(o.p.x, o.p.z, o.p.y + .5f).y, asinf(clampf(o.fwd().y, -1, 1)) * 57.3f, asinf(clampf(o.right().y, -1, 1)) * 57.3f, dot(a, o.right()) / 9.81f,
                    dot(a, o.fwd()) / 9.81f, o.susp[0], o.susp[1], o.susp[2], o.susp[3], o.contact[0], o.contact[1], o.contact[2], o.contact[3], o.kerb[1]);
          }
        } else if (c.what == "cops") {  // how the police drive: slip angle in degrees, speed, pedals
          if (i % 12 == 0)
            for (auto &o : cars.v)
              if (o.on && o.driver == DR_COP && VEH[o.kind].cls == VC_CAR && o.mode == VM_SIM && len(o.v) > 4) {
                const float f = dot(o.v, o.fwd()), z = dot(o.v, cross(o.fwd(), vec3{0, 1, 0}));
                fprintf(stderr, "cop %d t %.1f v %.1f slip %.0f thr %.2f brk %.2f steer %.2f hand %d d %.0f surf %d turn %.2f at %.1f %.1f %.1f\n", o.id, t, len(o.v), atan2f(z, f) * 57.3f, o.in.thr, o.in.brk, o.in.steer, o.in.hand, len(o.p - hero.p), W.ground(o.p.x, o.p.z, o.p.y + .5f).surf, o.w.y, o.p.x, o.p.y, o.p.z);
              }
        } else if (c.what == "rails") {  // which cars and people a train runs into, and how many it passes under or over
          static std::set<std::pair<int, int>> hit, clear;
          if (!i) hit.clear(), clear.clear();
          const auto look = [&](int kind, int id, vec3 p) {
            vec3 out, vel;
            bool front;
            for (float up : {0.f, 7.f, -7.f})
              if (trains.touch(p + vec3{0, .8f + up, 0}, .5f, out, front, vel)) {
                if (up != 0) return (void)clear.insert({kind, id});
                if (hit.insert({kind, id}).second) fprintf(stderr, "rails t %.1f: a train at %.0f m/s runs into %s %d at %.1f %.1f %.1f\n", t, len(vel), kind ? "car" : "somebody", id, p.x, p.y, p.z);
                return;
              }
          };
          for (auto &o : life.folk())
            if (o.on) look(0, o.id, o.p);
          for (auto &o : cars.v)
            if (o.on) look(1, o.id, o.p);
          if (i % 60 == 0) {
            int near = 0;
            for (int k = 0; k < trains.runs; k++) near += trains.close[k];
            fprintf(stderr, "rails t %.0f hour %.2f trains near %d, run into %zu, passed under or over %zu\n", t, gEnv.hour, near, hit.size(), clear.size());
          }
        } else if (c.what == "dips") {  // who walks and drives under the lids and on them, and who is at neither height
          if (i % 60 == 0) {
            int n[2][3] = {};
            const auto count = [&](int k, vec3 p) {
              if (!gTown.lidded(p.x, p.z)) return;
              const float lo = p.y - gTown.lift(p), hi = p.y - gTown.land(p.x, p.z);
              const int w = fabsf(lo) < 1.3f ? 0 : fabsf(hi) < 1.3f ? 1 : 2;
              n[k][w]++;
              if (w == 2) fprintf(stderr, "dips: %s at %.1f %.1f %.1f, %.2f over the floor, %.2f over the lid\n", k ? "car" : "somebody", p.x, p.y, p.z, lo, hi);
            };
            for (auto &o : life.folk())
              if (o.on) count(0, o.p);
            for (auto &o : cars.v)
              if (o.on) count(1, o.p);
            fprintf(stderr, "dips t %.0f people below %d above %d astray %d, cars below %d above %d astray %d\n", t, n[0][0], n[0][1], n[0][2], n[1][0], n[1][1], n[1][2]);
          }
        } else if (c.what == "through") {
          static int pairs, deep, near_, ticks, out_, crowd_;
          if (!c.done) pairs = deep = near_ = ticks = out_ = crowd_ = 0;
          const auto up = [](const auto &o) { return o.on && o.rag < 0 && o.mode != Life::M_DOWN && o.mode != Life::M_SIT; };
          for (int a = 0; a < NPC_N; a++)
            if (const auto &p = life.npc[a]; up(p)) {
              near_++;
              for (int b = a + 1; b < NPC_N; b++)
                if (const auto &q = life.npc[b]; up(q) && fabsf(p.p.y - q.p.y) < 1.2f) {
                  const float d = len(flat(p.p - q.p));
                  pairs += d < .36f, deep += d < .22f;
                }
            }
          std::vector<vec3> far_;
          for (auto &f : life.fig)
            if (f.link >= 0) far_.push_back(life.spot(life.at(f.link), f.s, f.lat));
          for (size_t a = 0; a < far_.size(); a++)
            for (size_t b = a + 1; b < far_.size(); b++) out_ += len(flat(far_[a] - far_[b])) < .36f;
          ticks++, crowd_ += (int)far_.size();
          if (t + dt >= c.b) fprintf(stderr, "through: %.0f people, %.2f pairs closer than .36 m at a time, %.2f closer than .22; further off %.0f, %.2f pairs\n", near_ / (float)ticks, pairs / (float)ticks, deep / (float)ticks, crowd_ / (float)ticks, out_ / (float)ticks);
        } else if (c.what == "wounds") {
          if (woundOf >= 0 && i % 60 == 0) fprintf(stderr, "wounds t %.0f: %s, hp %.2f, lies on for %.0f s\n", t, life.npc[woundOf].on ? life.npc[woundOf].rag >= 0 ? "down" : "up" : "gone", life.npc[woundOf].hp, life.npc[woundOf].lie);
        } else if (c.what == "folk") {
          if (i % 60 == 0) {
            if (c.n[0] > 0)
              for (auto &o : life.folk())
                if (o.on && len(o.p - player.camEye) < c.n[0])
                  fprintf(stderr, "folk t %.0f id %d at %.2f %.2f distance %.1f hair %d hat %d top %d\n", t, o.id, o.p.x, o.p.z, len(o.p - player.camEye), o.look.hairT, o.look.hatT, o.look.topT);
            for (auto &o : police.a)
              if (o.on && !o.out) fprintf(stderr, "t %.0f officer %d job %d p %.1f %.1f sp %.1f sees %d d %.0f\n", t, o.id, o.job, o.p.x, o.p.z, o.sp, o.sees, len(o.p - hero.p));
            for (auto &o : life.folk())
              if (o.on && o.ward) fprintf(stderr, "t %.0f ward %d mode %d p %.1f %.1f from his place %.1f\n", t, o.id, o.mode, o.p.x, o.p.z, len(o.p - o.home));
          }
        } else if (c.what == "deeds") {
          if (i % 30 == 0) fprintf(stderr, "deeds t %.1f karma %.0f (%s) step %d box %d lady %d at %.1f %.1f from him %.1f to go %.1f tip %s task %s\n", t, karma.v, karma.why, karma.step_, karma.box, deeds.ladySt, deeds.lady.p.x, deeds.lady.p.z, len(flat(deeds.lady.p - hero.p)), len(flat(deeds.lady.p - deeds.b)), gDash.tipT > 0 ? gDash.tip.c_str() : "", gDash.task.c_str());
          if (i % 30 == 0 && deeds.at.built) fprintf(stderr, "  church open %d doors %zu, he is at %.1f %.1f of -%.1f..%.1f, %.1f, %.2f up, way %zu\n", deeds.at.c.open, deeds.at.c.door.size(), deeds.at.c.local(hero.p).x, deeds.at.c.local(hero.p).y, -deeds.at.c.x0, deeds.at.c.x1, deeds.at.c.bi, hero.p.y - deeds.at.base, deeds.way.size());
        } else if (c.what == "up") {
          const auto &h = police.heli;
          const vec3 d = h.p - player.camEye;
          if (h.on) mcam.yaw = atan2f(d.z, d.x), mcam.pitch = std::max(-asinf(clampf(d.y / std::max(1.f, len(d)), -1, 1)), c.n[0] > 0 ? -c.n[0] : -2.f), mcam.freeT = 2;
          if (i % 30 == 0) fprintf(stderr, "heli t %.1f on %d down %d hp %.2f at %.0f m, %.0f up; gun %.2f %.2f stars %d\n", t, h.on, h.down, h.hp, len(d), d.y, hero.veh >= 0 ? cars.v[hero.veh].aim : 0, hero.veh >= 0 ? cars.v[hero.veh].tilt : 0, hero.stars());
        } else if (c.what == "junction") {
          if (i % 300 == 0) {
            for (size_t k = 0; k < gMap.node.size(); k++)
              if (const Junction &j = gMap.node[k]; len(flat(j.p - hero.p)) < 130) {
                fprintf(stderr, "node %zu at %.0f %.0f rx %.1f signal %d in", k, j.p.x, j.p.z, j.rx, (int)j.signal);
                for (int l : j.in) fprintf(stderr, " %d/%d:%s", l, gMap.lane[l].phase, j.signal ? gMap.lamp(gMap.lane[l], traffic.clock_) == SG_RED ? "red" : gMap.lamp(gMap.lane[l], traffic.clock_) == SG_GREEN ? "green" : "amber" : "-");
                fprintf(stderr, "\n");
              }
            for (auto &a : traffic.ag)
              if (const int w = a.foe - 2000; a.on && a.wait > 8 && w >= 0 && w < NPC_N && len(flat(a.p - hero.p)) < 250) {
                const auto &o = life.npc[w];
                const vec3 q = flat(o.p - a.p);
                fprintf(stderr, "for #%d on foot %d: %.1f ahead %.1f right of #%d, %.1f m/s, slow %.2f, mode %d act %d, goal %.1f off, heads %.1f %.1f, link %d kind %d lit %d, stands for a car %.1f, at %.1f %.1f, link from %.1f %.1f towards %.2f %.2f for %.1f, room %.1f to %.1f, lat %.1f\n", w, o.on, dot(q, a.dir), dot(q, vec3{-a.dir.z, 0, a.dir.x}), (int)(&a - &traffic.ag[0]), len(o.v), o.slow, (int)o.mode, (int)o.act, len(flat(o.goal - o.p)), dot(o.dir, a.dir), dot(o.dir, vec3{-a.dir.z, 0, a.dir.x}), o.link, o.link >= 0 ? (int)life.at(o.link).kind : -1, o.link >= 0 ? life.at(o.link).nd : -9, o.lets, o.p.x, o.p.z, life.at(std::max(0, o.link)).p.x, life.at(std::max(0, o.link)).p.z, life.at(std::max(0, o.link)).d.x, life.at(std::max(0, o.link)).d.z, life.at(std::max(0, o.link)).len, life.at(std::max(0, o.link)).lo, life.at(std::max(0, o.link)).hi, o.lat);
                if (o.link >= 0) {  // can one walk along there at all?
                  const auto &k = life.at(o.link);
                  std::string no;
                  for (float x = 0; x <= k.len; x += .5f)
                    for (float z : {k.lo, 0.f, k.hi}) {
                      vec3 at_ = k.p + k.d * x + vec3{-k.d.z, 0, k.d.x} * z;
                      at_.y = o.p.y;
                      const Solid *by = nullptr;
                      W.near(at_.x, at_.z, 1, [&](int, const Solid &s) {
                        float u, v;
                        if (std::max(s.ya, s.yb) > at_.y + .3f && s.y0 < at_.y + 1.75f && s.local(at_.x, at_.z, u, v, .3f)) by = &s;
                        return false;
                      });
                      if (by) no += fmt(" %.1f/%.1f (%.1f x %.1f)", x, z, by->hx, by->hz);
                    }
                  fprintf(stderr, "for   blocked:%s\n", no.substr(0, 300).c_str());
                }
              }
            for (auto &q : buses.run)
              if (const auto &a = traffic.ag[std::max(0, q.ag)]; q.on && len(flat(a.p - hero.p)) < 250)
                fprintf(stderr, "bus #%d stage %d halt %d in lane %d at %.1f, for %.1f s, want %.1f, back %.1f cede %.1f, plan %d %d %d %d, item %zu of %zu is %d then %d of half %d, stop %zu of %zu in %.0f, here %d serve %d going %d dwell %.0f need %.0f held %.1f clear %d still %.0f stuck %.0f late %.0f\n", q.ag, (int)a.st, (int)a.halt, a.haltLane, a.haltS, a.haltT, a.want, a.back_, a.cede, a.plan[0], a.plan[1], a.plan[2], a.plan[3], q.it, q.item.size(), q.item[q.it], q.it + 1 < q.item.size() ? q.item[q.it + 1] : -999, Buses::halfOf(a.plan[0]), q.next, q.stop.size(), q.to() ? q.to()->m - q.m : 0.f, q.here, q.serve, q.going, q.dwell, q.need, q.held, q.clear, q.still, q.stuck, q.late);
            for (auto &a : traffic.ag)
              if (a.on && len(flat(a.p - hero.p)) < 250)
                fprintf(stderr, "t %.0f #%d car %d %s lane %d%s s %.0f/%.0f v %.1f wait %.0f halt %d foe %d why %c %d next %d,%d at %.0f %.0f, lat %.1f to %.1f squeeze %.0f knot %.0f back %.1f\n", t, (int)(&a - &traffic.ag[0]), a.car, VEH[a.kind].name, a.plan[0], gMap.lane[a.plan[0]].link ? " link" : "", a.s, gMap.lane[a.plan[0]].len, a.v, a.wait, (int)a.halt, a.foe, a.why ? a.why : '-', a.whom, a.plan[1], a.plan[2], a.p.x, a.p.z, a.lat, a.latT, a.squeeze, a.knot, a.back_);
          }
        } else if (c.what == "squeeze") {
          static std::vector<std::array<int, 2>> l;
          static int him, touched, passes, held, before;
          static uint32_t gen;
          static float at, go;
          static bool hit, waited;
          const int k = (int)((t - c.a) / 9), f = i - (int)(c.a * 60) - k * 540;
          if (!k && !f) {
            l.clear(), touched = passes = held = before = 0;
            for (const char *want : {"WONDERLAND ROAD", "WELLINGTON ROAD", "OXFORD STREET", "FANSHAWE PARK"})
              for (int id = 0; id < (int)gMap.lane.size(); id++) {
                const Lane &q = gMap.lane[id];
                if (q.link || q.len < 70 || !gTown.on || !strstr(gTown.text(gTown.road[q.road].name), want) || !gTown.road[q.road].line) continue;
                const auto &e = *gTown.road[q.road].line;
                const int d = dot(flat(q.p.back() - q.p[0]), flat(gTown.road[q.road].p.back() - gTown.road[q.road].p[0])) < 0, next = e.next[d];
                if (next < 0) continue;
                const int m = next & 1 ? gTown.road[next >> 1].back : gTown.road[next >> 1].fwd, mine = d ? gTown.road[q.road].back : gTown.road[q.road].fwd, first = std::max(0, -e.shift[d]), last = first + std::min(m, mine) - 1;
                const int o = q.idx < first ? q.right : q.idx > last ? q.left : -1;
                if (o >= 0 && len(q.p.back() - gMap.lane[o].p.back()) < 1.5f) l.push_back({id, o});
              }
            fprintf(stderr, "squeeze: %zu lanes that end\n", l.size());
          }
          if (l.empty() || k >= (int)c.n[0]) continue;
          const auto &q = l[(size_t)k * std::max<size_t>(1, l.size() / (size_t)c.n[0]) % l.size()];
          const Lane &own = gMap.lane[q[0]], &his = gMap.lane[q[1]];
          const float from = std::max(12.f, own.len - 34 - 62);
          if (f == 0) {
            const vec3 p = gMap.at(q[1], std::max(0.f, from - 9));
            ::W.stream(p, {0, 0, 0}, true);
            player.toFoot(onLand(p + vec3{0, 1, 0}), 0);
            him = -1, hit = waited = false;
          }
          if (f == 30) {
            traffic.sweep(own.p.back(), 170);
            traffic.sort();
            vec3 d;
            const vec3 p = gMap.at(q[1], from, &d);
            hero.p += norm(d) * -8.f;
            for (int n = 0; n < 40 && him < 0; n++)
              if (traffic.put(q[0], from, true))
                for (int e = 0; e < Traffic::AG; e++)
                  if (traffic.ag[e].on && traffic.ag[e].plan[0] == q[0] && fabsf(traffic.ag[e].s - from) < .1f) him = e, gen = traffic.ag[e].gen;
            const int v = cars.spawn(VK_SEDAN, onLand(p + vec3{0, .5f, 0}), atan2f(d.z, d.x));
            if (v >= 0) player.enter(v);
            at = from, go = him >= 0 ? traffic.ag[him].v : 10;
            if (him >= 0) passes++;
          }
          if (f > 30 && him >= 0 && hero.veh >= 0) {
            const auto &a = traffic.ag[him];
            Vehicle &v = cars.v[hero.veh];
            at += go / 60;
            if (at < his.len) {
              vec3 d;
              const vec3 p = gMap.at(q[1], at - VEH[v.kind].axF, &d);
              v.p.x = p.x, v.p.z = p.z, v.v = d * go, v.w = {0, 0, 0}, v.q = qaxis({0, 1, 0}, -atan2f(d.z, d.x));
              if (a.on && a.gen == gen && !hit) {
                const vec3 e = flat(a.p - v.p), u = norm(flat(d)), w{-u.z, 0, u.x};
                hit = a.st == Traffic::T_HIT || (fabsf(dot(e, u)) < VEH[a.kind].half.x + v.s().half.x && fabsf(dot(e, w)) < VEH[a.kind].half.z + v.s().half.z);
                if (hit) touched++, fprintf(stderr, "squeeze %d: %s touches him at %.0f %.0f, %.0f m before the end\n", k, VEH[a.kind].name, a.p.x, a.p.z, his.len - at);
                waited |= a.v < go * .6f;
              }
            }
            if (f == 539) held += waited;
          }
          if (f == 539 && k + 1 == (int)c.n[0]) fprintf(stderr, "squeeze: %d passes, touched in %d, let him by in %d\n", passes, touched, held);
        } else if (c.what == "flow") {
          static double sum, cars_, still, hurt, km;
          static std::map<int, std::pair<float, int>> queue_;
          static float leaves[10][2], gaps_[10][2];
          static size_t left_;  // cars whose driver has got out
          if (i == (int)(c.a * 60)) left_ = traffic.stray.size();
          if (traffic.stray.size() > left_)
            if (const Vehicle &v = cars.v[traffic.stray.back().car]; len(v.p - hero.p) < 250) {
              float d = 1e9f;
              for (auto &j : gMap.node)
                if (j.rx > 1) d = std::min(d, len(j.p - v.p));
              fprintf(stderr, "flow: t %.1f somebody leaves his %s at %.1f %.1f, %.0f m from the middle of a junction, health %.2f\n", t, v.s().name, v.p.x, v.p.z, d, v.health);
            }
          left_ = traffic.stray.size();
          static int place[Traffic::AG];
          static uint32_t gone_[Traffic::AG];
          static std::map<char, int> slack;
          static int red, sign, over, ends;  // noses that came over the line at a light, at a stop sign: all, and those who had no business there
          static bool was[Traffic::AG];
          static uint32_t late[Traffic::AG], hit_[Traffic::AG];  // whom of them it has counted
          static int stood, hits;
          static std::map<std::pair<uint32_t, uint32_t>, float> in, sight;  // pairs of cars that have been inside each other, and how deep; where he could see it
          if (i == (int)(c.a * 60)) queue_.clear(), memset(leaves, 0, sizeof leaves), memset(gaps_, 0, sizeof gaps_), memset(place, 0, sizeof place), slack.clear(), in.clear(), sight.clear(), sum = cars_ = still = hurt = km = 0, red = ends = sign = over = stood = hits = 0, memset(was, 0, sizeof was), memset(late, 0, sizeof late), memset(hit_, 0, sizeof hit_);
          for (int k = 0; k < Traffic::AG; k++) {
            const auto &a = traffic.ag[k];
            if (!a.on || len(flat(a.p - hero.p)) > 250) continue;
            if (a.wait > 90 && late[k] != a.gen) {
              late[k] = a.gen, stood++;
              {
              fprintf(stderr, "flow: t %.0f %s stands since 90 s at %.0f %.0f, lane %d%s, why %c, foe %d\n", t, VEH[a.kind].name, a.p.x, a.p.z, a.plan[0], gMap.lane[a.plan[0]].link ? " link" : "", a.why ? a.why : '-', a.foe);
              if (a.foe >= 2000 && a.foe - 2000 < NPC_N) {
                const auto &n = life.npc[a.foe - 2000];
                fprintf(stderr, "flow:   for somebody on foot at %.1f %.1f, mode %d, act %d, %.1f m/s, slow %.2f, heads %.1f %.1f, goal %.0f %.0f, link %d kind %d lit %d, mate %d, waits for a car %.1f s\n", n.p.x, n.p.z, n.mode, n.act, len(n.v), n.slow, n.dir.x, n.dir.z, n.goal.x, n.goal.z, n.link, n.link >= 0 ? (int)life.at(n.link).kind : -1, n.link >= 0 ? life.at(n.link).nd : -9, n.mate, n.lets);
              }
              }
              if (const int w = a.foe - 2000; w >= 0 && w < NPC_ALL) {
                if (w >= NPC_N) {
                  const auto &o = police.a[w - NPC_N];
                  fprintf(stderr, "flow: that is one of the police's people at %.1f %.1f, role %d, job %d, unit %d, out %d, sp %.1f\n", o.p.x, o.p.z, o.role, o.job, o.unit, o.out, o.sp);
                } else
                  fprintf(stderr, "flow: that is somebody on foot at %.1f %.1f, mode %d, act %d, sp %.1f, t %.0f\n", life.npc[w].p.x, life.npc[w].p.z, life.npc[w].mode, life.npc[w].act, life.npc[w].sp, life.npc[w].t);
              }
              if (a.foe >= 1000 && a.foe < 2000) {
                const Vehicle &o = cars.v[a.foe - 1000];
                int unit = -1, old = -1;
                for (auto &q : police.u)
                  if (q.on && q.car == o.id) unit = q.task;
                for (auto &q : traffic.stray)
                  if (q.car == o.id && q.gen == o.gen) old = (int)(gTime - q.t);
                fprintf(stderr, "flow: that is a %s at %.0f %.0f, driver %d, mode %d, health %.2f, wrecked %d, mission %d, stolen %d, squad %d, left for %d s, seen %d\n", o.s().name, o.p.x, o.p.z, o.driver, o.mode, o.health, o.wrecked, o.mission, o.stolen, unit, old, traffic.seen(o.p));
              }
            }
            if (a.st == Traffic::T_HIT && hit_[k] != a.gen) {  // and who is nearest to it
              hit_[k] = a.gen, hits++;
              float bd = len(flat(hero.p - a.p));
              std::string who = "him";
              for (auto &o : life.folk())
                if (const float d = len(o.p - a.p); o.on && d < bd) bd = d, who = fmt("somebody on foot, mode %d", o.mode);
              for (auto &o : cars.v)
                if (const float d = len(o.p - a.p) - o.s().half.x - VEH[a.kind].half.x; o.on && o.id != a.car && d < bd) bd = d, who = fmt("%s mode %d driver %d %.1f m/s", o.s().name, (int)o.mode, (int)o.driver, len(o.v));
              fprintf(stderr, "flow: t %.1f %s hit at %.0f %.0f, %.1f m/s, lane %d%s s %.0f lat %.1f to %.1f squeeze %.0f; nearest %s, %.1f m\n", t, VEH[a.kind].name, a.p.x, a.p.z, a.v, a.plan[0], gMap.lane[a.plan[0]].link ? " link" : "", a.s, a.lat, a.latT, a.squeeze, who.c_str(), bd);
            }
          }
          static std::map<uint32_t, float> hard;  // who last stood on the brakes, with nothing within 10 m ahead of him
          static int sudden;
          if (i == (int)(c.a * 60)) hard.clear(), sudden = 0;
          for (const auto &a : traffic.ag)
            if (a.on && a.st == Traffic::T_DRIVE && a.car >= 0 && a.want < -7.5f && a.v > 2 && len(flat(a.p - hero.p)) < 250) {
              bool free = true;
              for (const auto &o : traffic.ob) {
                const vec3 d = o.p - a.p;
                const float x = dot(d, a.dir), z = fabsf(dot(d, vec3{-a.dir.z, 0, a.dir.x}));
                if (o.who != 1000 + a.car && (o.who >= 1000 || &traffic.ag[o.who] != &a) && x > 0 && x < 10 + VEH[a.kind].half.x + o.hx && z < VEH[a.kind].half.z + std::max(o.hx * fabsf(dot(o.f, vec3{-a.dir.z, 0, a.dir.x})), o.hz) + .3f) free = false;
              }
              float &w = hard[a.gen];
              if (free && (w == 0 || t - w > 1)) sudden++, w = t, fprintf(stderr, "flow: t %.1f %s brakes hard for nothing at %.0f %.0f, %.1f m/s, lane %d%s s %.0f/%.0f, why %c, foe %d\n", t, VEH[a.kind].name, a.p.x, a.p.z, a.v, a.plan[0], gMap.lane[a.plan[0]].link ? " link" : "", a.s, gMap.lane[a.plan[0]].len, a.why ? a.why : '-', a.foe);
            }
          for (int k = 0; k < Traffic::AG; k++)
            for (int e = k + 1; e < Traffic::AG; e++) {
              const auto &a = traffic.ag[k], &b = traffic.ag[e];
              const vec3 d = b.p - a.p;
              if (!a.on || !b.on || a.st != Traffic::T_DRIVE || b.st != Traffic::T_DRIVE || len(d) > 14 || fabsf(d.y) > 2 || len(flat(a.p - hero.p)) > 250) continue;
              const vec2 A{VEH[a.kind].half.x, VEH[a.kind].half.z}, B{VEH[b.kind].half.x, VEH[b.kind].half.z};
              float deep = 9;
              for (const vec3 &n : {a.dir, vec3{-a.dir.z, 0, a.dir.x}, b.dir, vec3{-b.dir.z, 0, b.dir.x}}) {
                auto half = [&](const Traffic::Agent &q, vec2 h) { return h.x * fabsf(dot(q.dir, n)) + h.y * fabsf(dot(vec3{-q.dir.z, 0, q.dir.x}, n)); };
                deep = std::min(deep, half(a, A) + half(b, B) - fabsf(dot(d, n)));
              }
              if (deep < .15f) continue;
              float &was_ = in[{a.gen, b.gen}];
              if (was_ == 0) fprintf(stderr, "flow: t %.1f %s and %s in each other at %.0f %.0f, %.1f and %.1f m/s, lanes %d%s %d%s, squeeze %.0f %.0f, lat %.1f %.1f\n", t, VEH[a.kind].name, VEH[b.kind].name, a.p.x, a.p.z, a.v, b.v, a.plan[0], gMap.lane[a.plan[0]].link ? " link" : "", b.plan[0], gMap.lane[b.plan[0]].link ? " link" : "", a.squeeze, b.squeeze, a.lat, b.lat);
              if (was_ < .4f && deep >= .4f)
                for (const auto *q : {&a, &b}) {
                  const Lane &l = gMap.lane[q->plan[0]];
                  fprintf(stderr, "flow: t %.1f over .4 m, %.2f: #%d %s%s%s at %.1f %.1f heads %.2f %.2f, %.1f m/s, lane %d%s s %.1f/%.1f then %d %d, lat %.1f to %.1f, squeeze %.0f, back %.1f, cede %.0f, halt %d, why %c, foe %d, whom %d, wait %.0f, gap %.1f %.1f lead %d, came from %d, on for %.0f s\n", t, deep, (int)(q - &traffic.ag[0]), VEH[q->kind].name, q->bus >= 0 ? " of a line" : "", q->rig ? " with a trailer" : "", q->p.x, q->p.z, q->dir.x, q->dir.z, q->v, q->plan[0], l.link ? " link" : "", q->s, l.len, q->plan[1], q->plan[2], q->lat, q->latT, q->squeeze, q->back_, q->cede, (int)q->halt, q->why ? q->why : '-', q->foe, q->whom, q->wait, q->cd[0], q->cd[2], q->lead, q->back[0], q->age);
                }
              was_ = std::max(was_, deep);
              if (deep > .4f && a.car >= 0 && b.car >= 0 && traffic.seen(a.p, 150)) {
                float &d_ = sight[{a.gen, b.gen}];
                if (d_ == 0) fprintf(stderr, "flow: t %.1f he sees %s and %s %.2f m deep in each other at %.0f %.0f, %.0f m from him, %.1f and %.1f m/s, lanes %d%s %d%s\n", t, VEH[a.kind].name, VEH[b.kind].name, deep, a.p.x, a.p.z, len(a.p - hero.p), a.v, b.v, a.plan[0], gMap.lane[a.plan[0]].link ? " link" : "", b.plan[0], gMap.lane[b.plan[0]].link ? " link" : "");
                d_ = deep;
              }
            }
          for (int k = 0; k < Traffic::AG; k++) {  // who stands in which place when it turns green, in lanes that do not only lead left
            const auto &a = traffic.ag[k];
            if (!a.on || a.st != Traffic::T_DRIVE || a.v > .3f) continue;
            const Lane &l = gMap.lane[a.plan[0]];
            if (l.link || l.n1 < 0 || !gMap.node[l.n1].signal || inBox(l) || traffic.geo[a.plan[0]].left || gMap.lamp(l, traffic.clock_) != SG_GREEN || gMap.lamp(l, traffic.clock_ - DT) == SG_GREEN) continue;
            int n = 1;
            bool all = true;
            for (const auto &o : traffic.ag)
              if (o.on && o.plan[0] == a.plan[0] && o.s > a.s) n++, all &= o.v < .3f;
            if (all && l.len - a.s < 9 * n) place[k] = n, gone_[k] = a.gen;
          }
          for (int k = 0; k < Traffic::AG; k++) {
            const auto &a = traffic.ag[k];
            const bool on = a.on && a.st == Traffic::T_DRIVE && !(a.lights & VL_SIREN) && a.panic <= 0;
            const Lane *l = on ? &gMap.lane[a.plan[0]] : nullptr;
            const bool before = on && !l->link && l->len - a.s - traffic.noseOf(a) > .15f;
            if (was[k] && !before && on && !l->link && a.plan[1] >= 0) {
              const Lane &q = gMap.lane[a.plan[1]];
              const Junction &j = gMap.node[q.n0];
              over++;
              if (place[k] > 0 && place[k] <= 10 && gone_[k] == a.gen) {  // how a queue gets going
                float ago = 0;
                while (ago < 60 && gMap.lamp(*l, traffic.clock_ - ago) == SG_GREEN) ago += .05f;
                leaves[place[k] - 1][0] += ago, leaves[place[k] - 1][1]++;
                auto &z = queue_[a.plan[0]];
                if (place[k] > 1 && z.second == place[k] - 1 && t - z.first < 30) gaps_[place[k] - 1][0] += t - z.first, gaps_[place[k] - 1][1]++;
                z = {t, place[k]}, place[k] = 0;
              }
              if (j.signal && gMap.lamp(*l, traffic.clock_) == SG_RED) {
                float ago = 0;
                while (ago < 60 && gMap.lamp(*l, traffic.clock_ - ago) == SG_RED) ago += .05f;
                if (inBox(*l)) ends++;  // he has passed his light already
                else
                  red++, fprintf(stderr, "flow: t %.1f %s over the line at red for %.2f s, %.1f %.1f, %.1f m/s, lane %d, arrow %d, run %d, squeeze %.0f, clear %.1f, bus %d, rig %d, back %.1f, early %.1f, off %.1f, why %c, wait %.0f, at the line with %.2f\n", t, VEH[a.kind].name, ago, a.p.x, a.p.z, a.v, a.plan[0], l->arrow, a.run, a.squeeze, a.clear, a.bus, a.rig, a.back_, traffic.geo[a.plan[0]].early, a.off, a.why ? a.why : '-', a.wait, a.want);
              }
              if (!j.signal && traffic.geo[a.plan[0]].halt && a.halted != a.plan[0]) {
                sign++;
                fprintf(stderr, "flow: t %.0f %s past the stop sign at %.0f %.0f, lane %d, %.1f m/s, halted %d, clear %.1f, squeeze %.0f\n", t, VEH[a.kind].name, a.p.x, a.p.z, a.plan[0], a.v, a.halted, a.clear, a.squeeze);
              }
            }
            was[k] = before;
          }
          if (i % 30 == 0) {
            static int by, in_, rides, home, there, over_, kept;  // beside a bicycle lane, a wheel in it; on bicycles where there is one, those in it, and all of them; straight over a junction from one to the next, and those who keep their line
            if (i == (int)(c.a * 60)) by = in_ = rides = home = there = over_ = kept = 0;
            for (const auto &a : traffic.ag) {
              if (!a.on || a.st != Traffic::T_DRIVE || len(flat(a.p - hero.p)) > 250) continue;
              if (gTown.on && c.n[0] == 2 && a.plan[0] >= 0 && len(flat(a.p - hero.p)) < 85) {
                const int id = a.plan[0];
                const auto &l = gMap.lane[id];
                const vec3 wheel = vec3{-a.dir.z, 0, a.dir.x} * (a.kind == VK_BMX ? 0 : a.bus >= 0 ? 1.f : .79f);
                const auto under = [](vec3 p) { return (int)gTown.at(p.x, p.z); };
                fprintf(stderr, "motion: %.1f %d %u %c %d %d %d %.2f %.2f %.1f %d %d %d\n", t, (int)(&a - &traffic.ag[0]), a.gen,
                        a.kind == VK_BMX ? 'V' : a.bus >= 0 ? 'B' : 'C', id, l.link ? traffic.geo[id].from : id, l.turn, a.p.x, a.p.z, a.v,
                        under(a.p), under(a.p - wheel), under(a.p + wheel));
              }
              if (gTown.on && c.n[0] == 2 && a.kind != VK_BMX && a.plan[0] >= 0 && gMap.lane[a.plan[0]].link) {
                const auto &link = gMap.lane[a.plan[0]];
                fprintf(stderr, "crossed: %u %d %d %d %d %.1f %.1f %d\n", a.gen, a.bus, a.plan[0], traffic.geo[a.plan[0]].from, link.turn, a.p.x, a.p.z, (int)gTown.at(a.p.x, a.p.z));
              }
              if (gTown.on && c.n[0] == 2 && a.kind != VK_BMX && a.plan[0] >= 0 && !gMap.lane[a.plan[0]].link) {
                const int id = a.plan[0];
                if (a.v < .5f && gMap.lane[id].n1 >= 0 && gMap.node[gMap.lane[id].n1].signal)
                  fprintf(stderr, "waiting: %d %.2f\n", id, gMap.lane[id].len - traffic.geo[id].early - a.s + VEH[a.kind].half.x);
                if (i % 60 == 0 && a.plan[1] >= 0)
                  fprintf(stderr, "approach: %u %d %d %d %.1f %.1f %.1f\n", a.gen, a.kind, id, gMap.lane[a.plan[1]].turn, a.s, a.p.x, a.p.z);
              }
              there += a.kind == VK_BMX;
              const Lane &l = gMap.lane[a.plan[0]];
              if (a.kind == VK_BMX && l.link && l.turn == 0 && a.back[0] >= 0 && bikeSide(gMap.lane[a.back[0]]) >= 0 && bikeSide(gMap.lane[l.next[0]]) >= 0) over_++, kept += fabsf(a.lat - a.home) < .5f;
              const int side = bikeSide(l);
              if (side < 0) continue;
              const vec3 stripe = bikeStripe(a.plan[0], a.s, side);
              const float x = a.lat * (side == (int)l.against ? 1 : -1) - stripe.x;
              if (a.kind == VK_BMX)
                rides++, home += x >= stripe.z && x <= stripe.z + stripe.y;
              else {
                const bool on = x + VEH[a.kind].half.z > .15f && x - VEH[a.kind].half.z < stripe.z + stripe.y - .15f;
                by++, in_ += on;
                if (on && VEH[a.kind].cls == VC_CAR && i % 60 == 0) fprintf(stderr, "flow: t %.1f %s in the bicycle lane at %.0f %.0f, lat %.1f to %.1f, halt %d, s %.0f of %.0f, foe %d\n", t, VEH[a.kind].name, a.p.x, a.p.z, a.lat, a.latT, a.halt, a.s, l.len, a.foe);
              }
            }
            if (i % 600 == 0) fprintf(stderr, "flow: beside a bicycle lane %d times, in it %d; on bicycles there %d, in it %d, everywhere %d; straight over a junction %d, on their line %d\n", by, in_, rides, home, there, over_, kept);
            int n_ = 0, slow = 0, hit = 0;
            float v = 0;
            for (auto &a : traffic.ag)
              if (a.on && len(flat(a.p - hero.p)) < 250) n_++, v += a.st == Traffic::T_DRIVE ? a.v : 0, slow += a.wait > 15, hit += a.st == Traffic::T_HIT;
            sum++, cars_ += n_, still += slow, hurt += hit, km += v;
            if (i % 600 == 0 || t + .5f > c.b) fprintf(stderr, "flow t %.0f: %d cars, %.1f m/s, %d held up over 15 s, %d hit; so far %.1f cars at %.2f m/s, held %.2f, hit %.2f; over the line %d, at red %d, past a stop sign %d, stood over 90 s %d, knocked off their lane %d, in each other %zu, over .4 m %d, that he could see %zu, braked hard for nothing %d\n", t, n_, v / std::max(1, n_), slow, hit, cars_ / sum, km / std::max(1., cars_), still / sum, hurt / sum, over, red, sign, stood, hits, in.size(), (int)std::count_if(in.begin(), in.end(), [](auto &q) { return q.second > .4f; }), sight.size(), sudden);
          }
          if (i % 30 == 0) {  // where they are held up, lane by lane, and what the first of each queue waits for
            struct Held {
              float sum = 0;
              std::map<char, int> why;
            };
            static std::map<int, Held> held;
            if (i == (int)(c.a * 60)) held.clear();
            if (const char *q_ = getenv("QTRACE")) {
              vec3 at_ = hero.p;
              sscanf(q_, "%f,%f", &at_.x, &at_.z);
              for (const auto &a : traffic.ag)
                if (a.on && a.st == Traffic::T_DRIVE && len(flat(a.p - at_)) < 60 && a.v < 9)
                  fprintf(stderr, "Q %.1f #%d k%.0f q%.0f c%.0f b%.0f L%d,%.0f %d%s %.1f/%.1f v %.2f acc %.2f want %.2f gap %.1f lead %d seen %.1f foe %d why %c whom %d light %d lat %.1f part %.0f edge %d\n", t, (int)(&a - &traffic.ag[0]), a.knot, a.squeeze, a.cede, a.back_, a.lets, a.letsT, a.plan[0], gMap.lane[a.plan[0]].link ? "L" : "", a.s, gMap.lane[a.plan[0]].len, a.v, a.acc, a.want, a.cd[0], a.lead, a.cd[2], a.foe, a.why ? a.why : '-', a.whom, gMap.lane[a.plan[0]].link ? 9 : (int)gMap.lamp(gMap.lane[a.plan[0]], traffic.clock_), a.lat, a.part, a.edge);
            }
            for (const auto &a : traffic.ag)  // green, and he is in no hurry: why?
              if (a.on && a.st == Traffic::T_DRIVE && !gMap.lane[a.plan[0]].link && a.v < 5 && gMap.lane[a.plan[0]].len - a.s < 40 && len(flat(a.p - hero.p)) < 250)
                if (const Lane &l = gMap.lane[a.plan[0]]; gMap.node[l.n1].signal && !inBox(l) && !traffic.geo[a.plan[0]].left && gMap.lamp(l, traffic.clock_) == SG_GREEN && gMap.lamp(l, traffic.clock_ - 3) == SG_GREEN) {
                  const float lead = a.lead >= 0 ? traffic.ag[a.lead].v : 99;
                  slack[a.why ? a.why : a.lead >= 0 && a.cd[0] < 14 ? lead < 1 ? 'q' : lead < 4 ? 'r' : 'f' : '-']++;
                }
            for (const auto &a : traffic.ag) {
              if (!a.on || a.st != Traffic::T_DRIVE || a.wait < 15 || a.halt == Traffic::H_GOODS || len(flat(a.p - hero.p)) > 250) continue;
              const int id = a.plan[0];
              Held &h = held[id];
              h.sum += .5f;
              bool first = true;
              for (const auto &o : traffic.ag) first &= !o.on || o.plan[0] != id || o.s <= a.s;
              if (first) h.why[a.why ? a.why : a.foe >= 0 ? a.foe < 1000 ? 'q' : a.foe < 2000 ? 'v' : 'p' : '-']++;
            }
            if (t + .51f > c.b) {
              std::string g;
              for (auto &q : leaves) g += fmt(" %.1f (%.0f)", q[0] / std::max(1.f, q[1]), q[1]);
              fprintf(stderr, "flow: over the line s after the green, by place in the queue:%s\n", g.c_str());
              g.clear();
              for (auto &q : gaps_) g += fmt(" %.1f (%.0f)", q[0] / std::max(1.f, q[1]), q[1]);
              fprintf(stderr, "flow: s after the one before, by place in the queue:%s\nflow: only finished crossing at red %d\nflow: could not steer back and got out %d\n", g.c_str(), ends, traffic.gaveUp);
              g.clear();
              for (auto &q : slack) g += fmt(" %c%d", q.first, q.second / 2);
              fprintf(stderr, "flow: slow at a green, seconds by reason (q behind one who stands, r who crawls, f who goes):%s\n", g.c_str());
              std::vector<std::pair<float, int>> l;
              for (auto &q : held) l.push_back({-q.second.sum, q.first});
              std::sort(l.begin(), l.end());
              for (size_t k = 0; k < std::min<size_t>(l.size(), 12); k++) {
                const Lane &q = gMap.lane[l[k].second];
                std::string w;
                for (auto &e : held[l[k].second].why) w += fmt(" %c%d", e.first, e.second / 2);
                fprintf(stderr, "flow: held %.0f s in lane %d%s of %s, idx %d, %.0f m, ends at %.1f %.1f, signal %d;%s\n", -l[k].first, l[k].second, q.link ? " link" : "", gMap.road[q.road].name, q.idx, q.len, q.p.back().x, q.p.back().z, (int)gMap.node[q.n1].signal, w.c_str());
              }
            }
          }
        } else if (c.what == "speeds") {
          static int people, hard;
          static std::map<uint32_t, float> last;
          if (i == (int)(c.a * 60)) people = hard = 0, last.clear();
          for (const Event &e : gEvents.last)
            if (e.type == EV_PED_HIT && e.by != 0) people++, fprintf(stderr, "speeds: t %.1f somebody is hit at %.0f %.0f, %.1f m/s, by %d\n", t, e.p.x, e.p.z, e.mag, e.by);
          for (auto &a : traffic.ag) {
            if (!a.on || a.st != Traffic::T_DRIVE || a.car == hero.veh || len(flat(a.p - hero.p)) > 250) continue;
            if (a.want < -5 && a.v > 4) {
              float &w = last[a.gen];
              if (w == 0 || t - w > 1) {
                hard++;
                fprintf(stderr, "speeds: t %.1f %s brakes hard, %.1f m/s, wants %.1f, why %c, foe %d at %.1f m/s, room %.0f %.0f %.0f, lane %d%s s %.0f/%.0f lat %.1f at %.0f %.0f\n", t, VEH[a.kind].name, a.v, a.want, a.why ? a.why : '-', a.foe, a.foe >= 0 && a.foe < 1000 ? traffic.ag[a.foe].v : 0.f, std::min(999.f, a.cd[0]), std::min(999.f, a.cd[1]), std::min(999.f, a.cd[2]), a.plan[0], gMap.lane[a.plan[0]].link ? " link" : "", a.s, gMap.lane[a.plan[0]].len, a.lat, a.p.x, a.p.z);
              }
              w = t;
            }
            const Lane &l = gMap.lane[a.plan[0]];
            if (i % 60 || l.link || a.v < 3 || fabsf(a.acc) > .3f || fabsf(a.want) > .4f || a.cd[0] < 60 || a.cd[1] < 1e8f || a.cd[2] < 40 || a.halt != Traffic::H_NONE || a.panic > 0 || a.way > 0 || a.limp) continue;
            fprintf(stderr, "speeds: %u %.0f %.1f %s| %s\n", a.gen, roundf(l.spd / .97f * 3.6f), a.v * 3.6f, ploughs(a.kind, a.col) ? "Snowplow" : VEH[a.kind].name, gTown.on ? gTown.text(gTown.road[l.road].name) : gMap.road[l.road].name);
          }
          if (t + .02f > c.b) fprintf(stderr, "speeds: people hit %d, braked hard %d\n", people, hard);
        } else if (c.what == "turns") {
          static struct Seen {
            uint32_t gen;
            int lane;
            float still, foot;  // seconds without moving; since the light for people on foot gave him green again
            bool hit, late, held, before;
          } was[Traffic::AG];
          static int own, none, other, astray, right, on, late, hit, held, went, slow, ran;
          if (i == (int)(c.a * 60)) memset(was, 0, sizeof was), own = none = other = astray = right = on = late = hit = held = went = slow = ran = 0;
          for (int k = 0; k < Traffic::AG; k++) {
            const auto &a = traffic.ag[k];
            Seen &w = was[k];
            if (!a.on || len(flat(a.p - hero.p)) > 250) {
              w.gen = 0;
              continue;
            }
            if (w.gen != a.gen) w = {a.gen, a.plan[0], 0, -1, a.st == Traffic::T_HIT, false, false, false};
            hit += a.st == Traffic::T_HIT && !w.hit, w.hit = a.st == Traffic::T_HIT;
            w.still = a.v < .1f && a.halt == Traffic::H_NONE ? w.still + 1 / 60.f : 0;
            if (w.still > 90 && !w.late) {
              w.late = true, late++;
              fprintf(stderr, "turns: %s stands since 90 s at %.0f %.0f, lane %d%s, why %c, foe %d\n", VEH[a.kind].name, a.p.x, a.p.z, a.plan[0], gMap.lane[a.plan[0]].bay ? " in the middle" : "", a.why ? a.why : '-', a.foe);
            }
            const Lane &l = gMap.lane[a.plan[0]];
            const int nx = l.link ? -1 : a.plan[1];
            const bool before = !l.link && l.len - a.s - traffic.noseOf(a) > .15f;
            if (w.before && !before && nx >= 0 && a.panic <= 0 && !(a.lights & VL_SIREN))
              if (const Lane &q = gMap.lane[nx]; gMap.lamp(q, traffic.clock_) == SG_RED) {
                float ago = 0;  // how long it has been red
                while (ago < 60 && gMap.lamp(q, traffic.clock_ - ago) == SG_RED) ago += .1f;
                fprintf(stderr, "turns: %s over the line at %.0f %.0f, red for %.1f s, %.1f m/s, wants %.1f, turn %d, node %d, lane %d%s of %.0f m%s\n", VEH[a.kind].name, a.p.x, a.p.z, ago, a.v, a.want, q.turn, q.n0, a.plan[0], l.bay ? " in the middle" : "", l.len, a.clear > 0 || a.way > 0 ? ", making way for a siren" : inBox(l) ? ", inside the crossing" : "");
              }
            w.before = before;
            if (nx >= 0 && gMap.node[gMap.lane[nx].n0].calm) {
              const Signal g = gMap.lamp(gMap.lane[nx], traffic.clock_);
              if (g == SG_RED && w.still > 1 && l.len - a.s < 40 && !w.held) held++, w.held = true, w.foot = -1;
              if (w.held && g == SG_GREEN && w.foot < 0) w.foot = 0;
              if (w.held && w.foot >= 0 && (w.foot += 1 / 60.f) > 15 && w.still > 10) slow++, w.held = false;
              if (w.held && w.foot >= 0 && a.v > 2) went++, w.held = false;
            }
            if (w.lane != a.plan[0] && l.link && w.lane >= 0 && !gMap.lane[w.lane].link && gMap.node[l.n0].signal && gTown.on) {
              const Lane &p = gMap.lane[w.lane];
              const TownRoad &r = gTown.road[p.road];
              const int d = p.against;
              bool left = false;  // can anybody turn left there?
              for (int e : gMap.node[l.n0].in)
                if (gMap.lane[e].road == p.road)
                  for (int q : gMap.lane[e].next) left |= gMap.lane[q].turn == -1;
              const bool mine = p.bay || p.idx < r.left[d], any = r.bay[d] || r.left[d];
              if (l.turn == -1) (mine ? own : any ? other : none)++;
              if (l.turn == 0) (mine && left && !gMap.lane[l.next[0]].bay ? astray : on)++;
              right += l.turn == 1;
              if (gMap.node[l.n0].calm && gMap.light(l.n0, l.phase, traffic.clock_) == SG_RED && a.s + traffic.noseOf(a) < 3) ran++;
            }
            w.lane = a.plan[0];
          }
          if (i % 1800 == 0 || t + .02f > c.b)
            fprintf(stderr, "turns t %.0f: left from the lane for it %d, left beside it %d, left where there is none %d, straight from a turning lane %d, straight %d, right %d; standing over 90 s %d, hit %d; at lights for people on foot: stopped %d, went on %d, too late %d, ran the red %d\n", t, own, other, none, astray, on, right, late, hit, held, went, slow, ran);
        } else if (c.what == "part") {
          if (Vehicle *o = put >= 0 ? &cars.v[put] : hero.veh >= 0 ? &cars.v[hero.veh] : nullptr) {
            if (c.n[0] >= 0) o->broken |= 1u << (int)c.n[0];
            if (c.n[1] >= 0) o->loose |= 1u << (int)c.n[1];
            o->door = c.n[2];
          }
        } else if (c.what == "strokes") {
          if (shields.swept) fprintf(stderr, "strokes: t %.2f %s%s, glass %.2f\n", t, shields.swept & 1 ? "up" : "down", shields.swept > 4 ? ", squeaks" : "", shields.wet);
        } else if (c.what == "stop") {
          static vec3 from;
          static float v0 = 0, t0 = 0, yaw0 = 0;
          static bool on = false;
          if (hero.veh >= 0) {
            const Vehicle &o = cars.v[hero.veh];
            if (!c.done) from = o.p, v0 = len(o.v), t0 = t, yaw0 = hero.yaw, on = true, c.done = true;
            if (on && (dot(o.v, o.fwd()) < .15f || t + .02f > c.b)) fprintf(stderr, "stop: from %.0f km/h %.1f m in %.1f s, turned %.0f, %.1f to the side\n", v0 * 3.6f, len(flat(o.p - from)), t - t0, wrapPi(o.yaw() - yaw0) * 57.3f, fabsf(dot(flat(o.p - from), vec3{-sinf(yaw0), 0, cosf(yaw0)}))), on = false;
          }
        } else if (c.what == "wetlog") {
          if (i % 300 == 0) fprintf(stderr, "wetlog t %.0f: %02d:%02d day %d, rain %.2f white %.0f cloud %.2f fog %.2f, %.1f degrees, lies %.2f, wet %.3f, ice %.2f %.2f %.2f\n", t, (int)gEnv.hour, (int)(gEnv.hour * 60) % 60, gEnv.day, gEnv.rain, gEnv.white, gEnv.cloud, gEnv.fog, gEnv.temp, gEnv.snow, gEnv.wet, gEnv.ice.x, gEnv.ice.y, gEnv.ice.z);
        } else if (c.what == "snow") {
          if (i % 12 == 0) {
            const Ground g = W.ground(hero.p.x, hero.p.z, hero.p.y + .5f);
            const Snow::Feel f = Snow::lies() ? Snow::at(hero.p.x, hero.p.z, g.surf, surfaceGrip(g.surf), g.id >= 0, 1500, hero.p.y) : Snow::Feel();
            const Vehicle *o = hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
            fprintf(stderr, "snow t %.1f at %.1f %.1f up %.2f v %.2f kind %d surf %d grip %.2f drag %.3f bank %.2f", t, hero.p.x, hero.p.z, hero.p.y - g.y, len(hero.v), f.kind, g.surf, f.grip, f.drag, Snow::bank(hero.p.x, hero.p.z));
            if (o) fprintf(stderr, " slick %.2f heap %.2f %.2f %.2f %.2f nose %.1f wheels %.1f %.1f %.1f %.1f", o->slick, o->heap[0], o->heap[1], o->heap[2], o->heap[3], asinf(clampf(o->fwd().y, -1, 1)) * 57.3f, o->wv[0] * o->s().wheelR, o->wv[1] * o->s().wheelR, o->wv[2] * o->s().wheelR, o->wv[3] * o->s().wheelR);
            fprintf(stderr, "\n");
          }
        } else if (c.what == "trash") {
          const int k = c.n[0] > 0;
          if (!c.done) rounds.stops = rounds.taken = 0;
          if (c.n[0] < 0) {  // none today, to compare with
            rounds.off = true;
          } else if (c.n[4] < 2 && i % 60 == 0 && (!Rounds::due(hero.p, gEnv.day) || (c.n[4] > 0 && !Rounds::garbageWeek(hero.p, gEnv.day)))) {  // the start of a take sets the day too
            while (!Rounds::due(hero.p, gEnv.day) || (c.n[4] > 0 && !Rounds::garbageWeek(hero.p, gEnv.day))) gEnv.day++;
            rounds.was = -1;
          }
          const auto &d = rounds.duty[k];
          const Traffic::Agent *a = d.ag >= 0 && traffic.ag[d.ag].on && traffic.ag[d.ag].gen == d.gen ? &traffic.ag[d.ag] : nullptr;
          if (a && a->car >= 0 && c.n[1] > 0) filmed = &cars.v[a->car], filmD = c.n[1], filmH = c.n[2], filmR = c.n[3];
          if (a && c.n[1] > 0 && hero.veh < 0 && len(a->p - hero.p) > 40 && !gMap.lane[a->plan[0]].link) {  // stays with it, in the front yards
            player.toFoot(onLand(a->p + vec3{-a->dir.z, 0, a->dir.x} * 13.f + a->dir * 6.f + vec3{0, 1, 0}), hero.yaw);
            traffic.last = hero.p;
          }
          if (i % 60 == 0) {
            int houses = 0, wait = 0;
            for (auto &o : rounds.set) houses += rounds.open(o, k);
            if (a)
              for (auto &o : traffic.ag) wait += o.on && &o != a && o.wait > 10 && len(o.p - a->p) < 60;
            fprintf(stderr, "trash: t %.0f day %d hour %.2f, %zu houses here, %d wait; stops %d, taken %d; ", t, gEnv.day, gEnv.hour, rounds.set.size(), houses, rounds.stops, rounds.taken);
            if (a) fprintf(stderr, "truck %.0f m off at %.0f %.0f, %.1f m/s, halt %d in %.0f m, %.0f s, crew %d%d.%d %d%d.%d, %d cars stand near it, foe %d why %c\n", len(a->p - hero.p), a->p.x, a->p.z, a->v, (int)a->halt, a->haltS - a->s, d.t, d.man[0].on, d.man[0].npc >= 0, d.man[0].st, d.man[1].on, d.man[1].npc >= 0, d.man[1].st, wait, a->foe, a->why ? a->why : '-');
            else fprintf(stderr, "no truck\n");
            if (a && a->v < .1f && a->halt == Traffic::H_NONE && a->foe >= 1000 && a->foe < 2000) {
              const Vehicle &o = cars.v[a->foe - 1000];
              const vec3 e = o.p - a->p;
              fprintf(stderr, "trash: held by a %s, mode %d driver %d, %.1f m ahead and %.1f right of it; its lat %.1f to %.1f, clear %.1f %.1f %.1f, waits %.0f\n", o.name(), (int)o.mode, o.driver, dot(e, a->dir), dot(e, vec3{-a->dir.z, 0, a->dir.x}), a->lat, a->latT, a->cd[0], a->cd[1], a->cd[2], a->wait);
            }
          }
          static std::map<uint32_t, int> last;  // what is full before a house, bit by bit
          static int vanish;
          if (!c.done) last.clear(), vanish = 0;
          for (auto &o : rounds.set) {
            int full = 0;
            for (int q = 0; q < o.n; q++) full |= (o.it[q].st == Rounds::OUT) << q;
            const auto w = last.find(o.id);
            if (w != last.end() && w->second & ~full && o.shown && !Rounds::hidden(o.p)) {
              bool near_ = false;
              for (auto &q : rounds.duty)
                for (auto &m : q.man) near_ |= m.npc >= 0 && len(life.npc[m.npc].p - o.p) < 30;
              for (int q = 0; q < o.n; q++) near_ |= o.it[q].st == Rounds::FLY;
              if (!near_) vanish++, fprintf(stderr, "trash: t %.1f something changes before his eyes at %.0f %.0f, %.0f m off\n", t, o.p.x, o.p.z, len(o.p - hero.p));
            }
            last[o.id] = full;
          }
          int alone = 0;  // people in vests who belong to no truck
          for (auto &n : life.folk()) alone += n.on && n.look.wear & WR_VEST && len(n.p - hero.p) < 200 && !n.puppet;
          int out = 0;
          uint32_t sum = 0;  // of what stands within 150 m of him: the same whichever way he came
          for (auto &o : rounds.set)
            if (out += o.shown; len(flat(o.p - hero.p)) < 150) sum += (o.id ^ (uint32_t)(int)(o.s * 100) * 2654435761u) + o.n;
          if (i % 60 == 0) fprintf(stderr, "trash: %d in vests by themselves, %d houses have something out, sum %08x, stop for %.0f s, changes seen %d\n", alone, out, sum, rounds.duty[k].stop ? rounds.duty[k].t : 0.f, vanish);
        } else if (c.what == "shove") {  // a thing of the stop stands beside the truck, before anybody has taken it
          static bool went;
          if (i == (int)(c.a * 60)) went = false;
          c.done = true;
          const auto &d = rounds.duty[c.n[0] > 0];
          if (went || !d.stop || !d.off() || d.t > 3) continue;
          const Rounds::Pose at = Rounds::Pose::of(traffic.ag[d.ag]);
          for (auto &o : rounds.set)
            if (o.lane == d.lane && o.s >= d.s0 && o.s <= d.s1)
              for (int q = 0; q < o.n && !went; q++)
                if (auto &m = o.it[q]; Rounds::waits(m, o, c.n[0] > 0) || (m.st == Rounds::OUT && m.his)) {
                  m.p = m.home = at.at({c.n[1], 0, c.n[2]}), m.p.y = m.home.y = Rounds::floorAt(m.p), went = true;
                  fprintf(stderr, "shove: t %.1f kind %d now at %.1f, %.1f of the truck\n", t, m.kind, c.n[1], c.n[2]);
                }
        } else if (c.what == "wedge") {  // buses across the road before and behind the truck
          c.done = true;
          const auto &d = rounds.duty[c.n[0] > 0];
          if (d.ag < 0 || !traffic.ag[d.ag].on || traffic.ag[d.ag].gen != d.gen) continue;
          const auto &a = traffic.ag[d.ag];
          for (float x : {-13.f, 13.f}) {
            const vec3 p = a.p + a.dir * x + vec3{-a.dir.z, 0, a.dir.x} * -2.f;
            const int e = cars.spawn(VK_BUS, p, atan2f(a.dir.z, a.dir.x) + PI / 2, VM_PARKED, {.5f, .5f, .5f});
            if (e >= 0) cars.v[e].mission = true;
          }
          c.b = t;
          fprintf(stderr, "wedge: t %.1f at %.0f %.0f\n", t, a.p.x, a.p.z);
        } else if (c.what == "ram") {  // once, as soon as somebody of the crew bends over a bin
          static bool went;
          if (i == (int)(c.a * 60)) went = false;
          const auto &d = rounds.duty[c.n[0] > 0];
          if (!went && c.n[3] == -2 && d.stop && !d.seen && d.t > 5 && d.t < 13) {
            went = true, hero.yaw = Life::toYaw(traffic.ag[d.ag].p - hero.p), mcam.yaw = cam.yaw = hero.yaw;
            fprintf(stderr, "ram: t %.1f he turns to the truck, %.0f m off, %.0f s after it stopped\n", t, len(traffic.ag[d.ag].p - hero.p), d.t);
          }
          if (c.n[3] == -2) {
            c.done = true;
            continue;
          }
          if (went || d.ag < 0 || !traffic.ag[d.ag].on || traffic.ag[d.ag].gen != d.gen || (d.man[0].st != Rounds::Man::LIFT && d.man[1].st != Rounds::Man::LIFT)) {
            c.done = true;
            continue;
          }
          went = true;
          const auto &a = traffic.ag[d.ag];
          if (c.n[3] < 0) {
            const vec3 p = a.p - a.dir * c.n[1] + vec3{-a.dir.z, 0, a.dir.x} * c.n[2];
            player.toFoot(onLand(p + vec3{0, 1, 0}), atan2f(-a.dir.z, -a.dir.x));
            mcam.yaw = cam.yaw = hero.yaw, traffic.last = hero.p;
            fprintf(stderr, "ram: t %.1f he stands %.0f m behind and looks the other way\n", t, c.n[1]);
            continue;
          }
          if (c.n[3] <= 0) {
            gEvents.push(EV_SHOT, a.p, 1, -1, DR_PLAYER);
            fprintf(stderr, "ram: t %.1f a shot beside the truck\n", t);
            continue;
          }
          if (hero.veh < 0) continue;
          Vehicle &v = cars.v[hero.veh];
          v.p = onLand(a.p - a.dir * c.n[1] + vec3{-a.dir.z, 0, a.dir.x} * c.n[2] + vec3{0, 1, 0}), v.q = qaxis({0, 1, 0}, -atan2f(a.dir.z, a.dir.x)), v.v = a.dir * c.n[3], v.w = {0, 0, 0};
          hero.p = v.p, traffic.last = hero.p;
          fprintf(stderr, "ram: t %.1f he comes from %.0f m behind at %.0f m/s\n", t, c.n[1], c.n[3]);
        } else if (c.what == "nights") {
          if (i % 15 == 0) gEnv.live ? void() : gEnv.pass(c.n[0] * 60);
        } else if (c.what == "banklog") {
          if (i % std::max(1, (int)(c.n[0] * 60)) == 0) {
            fprintf(stderr, "bank t %.1f live %d day %d (own %d) today %d: pocket %ld savings %ld fund %ld, new %ld %ld, ever %ld, paid to %d %d, rest %.0f, days %d last %d; earned %ld page %d | %s\n", t, gEnv.live, gEnv.day, gEnv.day, Bank::today(), hero.cash, bank.has[0], bank.has[1],
                    bank.grown[0], bank.grown[1], bank.ever, bank.own, bank.real, bank.rest, bank.days, bank.week[Bank::WEEK - 1], front.tally.earned, game.mode == Game::PAUSE && front.page == Front::BANK, gDash.big.empty() ? "" : (gDash.big.front().a + ": " + gDash.big.front().b).c_str()); gDash.big.clear();  // the screen would take them away, and "-" has none
          }
        } else if (c.what == "odds") {
          casino.odds();
          std::vector<long> d;
          for (auto &h : Homes::all()) d.push_back(h.down());
          std::sort(d.begin(), d.end());
          if (!d.empty()) fprintf(stderr, "houses: %zu, down payment from $%ld, one in ten below $%ld, half below $%ld, up to $%ld\n", d.size(), d[0], d[d.size() / 10], d[d.size() / 2], d.back());
        } else if (c.what == "crooks") {
          struct Two {
            float t0, way, rest, hitT;
            vec3 v;
            uint32_t gen;
          };
          static Two was[Police::UNITS];
          static float next, run, far_, span;
          static bool ran;
          static int n[2][3], runs;  // the cruiser, the fugitive: into what stands, into what drives, into anything else
          if (i == (int)(c.a * 60)) memset(was, 0, sizeof was), memset(n, 0, sizeof n), next = t, ran = false, runs = 0, run = far_ = span = 0;
          bool on = false;
          for (int k = 0; k < Police::UNITS; k++) {
            const Squad &q = police.u[k];
            const bool flees = q.task == Squad::CROOK, after = q.task == Squad::CHASE && q.foe >= 0;
            Two &w = was[k];
            if (!q.on || (!flees && !after)) {
              w.gen = 0;
              continue;
            }
            on = true;
            const Vehicle &v = cars.v[q.car];
            if (c.n[1] > 0 && (flees || !filmed)) filmed = &v;
            if (w.gen != v.gen) w = {t, 0, 0, -9, v.v, v.gen}, runs += flees;
            if (flees && c.n[1] > 0 && i % 60 == 0) fprintf(stderr, "crooks: t %.0f fugitive %.1f m/s, may %.1f, swerves %.1f, is at %.1f, jams %d, back %.1f, wheel %.2f, at %.0f %.0f\n", t, len(v.v), q.pilot.hold, q.pilot.swerve, q.pilot.off, q.pilot.jams, q.pilot.back, v.in.steer, v.p.x, v.p.z);
            if (after && c.n[1] > 0 && i % 60 == 0) fprintf(stderr, "crooks: t %.0f cruiser %.1f m/s, %.0f m behind, may %.1f, swerves %.1f, is at %.1f, jams %d, back %.1f\n", t, len(v.v), len(cars.v[q.foe].p - v.p), q.pilot.hold, q.pilot.swerve, q.pilot.off, q.pilot.jams, q.pilot.back);
            if (flees) run += len(v.v) / 60, span += 1 / 60.f;
            if (len(flat(v.v - w.v)) > 1.2f && t - w.hitT > 1) {
              float bd = 1.2f;
              const Vehicle *o = nullptr;
              for (auto &x : cars.v)
                if (x.on && x.id != v.id)
                  if (const vec3 e = x.p - v.p; len(e) < 14) {
                    const float ax = fabsf(dot(e, v.fwd())) - v.s().half.x, az = fabsf(dot(e, v.right())) - v.s().half.z, a = fabsf(dot(v.fwd(), x.fwd())), b = 1 - a, g = std::max(ax - x.s().half.x * a - x.s().half.z * b, az - x.s().half.z * a - x.s().half.x * b);
                    if (g < bd) bd = g, o = &x;
                  }
              w.hitT = t;
              const bool own = o && ((after && o->id == q.foe) || (o->driver == DR_COP && o->mission));
              const int what = !o ? 2 : len(o->v) < 1.5f ? 0 : 1;
              if (!own) n[flees][what]++;
              fprintf(stderr, "crooks: t %.1f the %s at %.1f m/s, %.1f before, into %s%s at %.0f %.0f, %.0f m from him\n", t, flees ? "fugitive" : "cruiser", len(v.v), len(w.v), o ? o->s().name : "something", !o ? "" : own ? ", one of the two" : what ? " that drives" : " that stands", v.p.x, v.p.z, len(v.p - hero.p));
            }
            w.v = v.v;
          }
          if (on) next = t + std::max(1.f, c.n[0]);
          if (ran && !on) fprintf(stderr, "crooks: t %.1f it is over\n", t);
          ran = on;
          if (!on && t > next && i % 30 == 0) police.crooks();
          if (i % 3600 == 0 || t + .05f > c.b) fprintf(stderr, "crooks t %.0f: %d chases of %.0f s and %.0f m each; cruiser into %d standing, %d driving, %d other; fugitive into %d standing, %d driving, %d other\n", t, runs, span / std::max(1, runs), run / std::max(1, runs), n[0][0], n[0][1], n[0][2], n[1][0], n[1][1], n[1][2]);
        } else if (c.what == "chase") {
          if (i % 60 == 0) {
            float near = 999;
            int n = 0;
            for (auto &q : police.u)
              if (q.on && q.law && q.task != Squad::LEAVE) n++, near = std::min(near, len(cars.v[q.car].p - hero.p));
            fprintf(stderr, "chase t %.0f stars %d unseen %.1f evade %.2f, %d cars, nearest %.0f m, he does %.0f at %.0f %.0f%s\n", t, hero.stars(), police.unseen, police.evade, n, near, len(hero.v) * 3.6f, hero.p.x, hero.p.z, hero.busted ? " BUSTED" : "");
          }
        } else if (c.what == "strays") {
          static std::map<uint32_t, std::pair<int, int>> was;  // by gen: slot and driver
          if (i == (int)(c.a * 60)) was.clear();
          for (auto &q : traffic.stray) was.emplace(q.gen, std::make_pair(q.car, (int)DR_NONE));
          for (auto k = was.begin(); k != was.end();) {
            const Vehicle &v = cars.v[k->second.first];
            const bool gone = !v.on || v.gen != k->first;
            if (gone || v.driver != k->second.second)
              fprintf(stderr, "strays: t %.0f %s number %u %s, %.0f m from him, up %.1f, wheels off %d, seen %d\n", t, gone ? "the vehicle" : v.s().name, k->first, gone ? "is gone" : v.driver == DR_NONE ? "stands empty" : v.driver == DR_PLAYER ? "has him at the wheel" : "is driven", gone ? 0 : len(v.p - hero.p), gone ? 0 : v.up().y, gone ? 0 : (int)(v.broken >> VP_WHEEL_FL & 15), !gone && traffic.seen(v.p));
            if (gone)
              k = was.erase(k);
            else
              k->second.second = v.driver, ++k;
          }
          if (t + .05f > c.b)
            for (auto &q : was) fprintf(stderr, "strays: at the end %s number %u stands, driver %d, %.0f m from him\n", cars.v[q.second.first].s().name, q.first, q.second.second, len(cars.v[q.second.first].p - hero.p));
        } else if (c.what == "sport" && c.span) {
          sportsTry((int)c.n[0], c.n[1]);
        } else if (c.what == "law") {
          int n = 0, o = 0, m = 0;
          for (auto &v : cars.v) n += v.on && v.kind == VK_POLICE, m += v.on;
          for (auto &q : police.a) o += q.on && q.role == AR_COP;
          if (i % 120 == 0) fprintf(stderr, "law t %.0f: %d police cars of %d, %d officers on foot\n", t, n, m, o);
        } else if (c.what == "exits") {
          static uint32_t saw[Traffic::AG] = {};
          static int had[Traffic::AG];  // the car it had: still there, it only drives for somebody else now or lies in a ditch
          static int lost = 0;
          if (i < c.a * 60 + 2) memset(saw, 0, sizeof saw), lost = 0;
          for (int k = 0; k < Traffic::AG; k++) {
            const auto &a = traffic.ag[k];
            if (saw[k] && (!a.on || a.gen != saw[k])) {
              const bool stays = had[k] >= 0 && cars.v[had[k]].on && cars.v[had[k]].gen == saw[k];
              if (!stays) lost++, fprintf(stderr, "exits: one gone in sight, he is at %.0f %.0f\n", hero.p.x, hero.p.z);
            }
            had[k] = a.car;
            saw[k] = a.on && Traffic::seen(a.p, 290) ? a.gen : 0;
          }
          if (i % 120 == 0) {
            int out = 0, over = 0, real = 0, still = 0;
            for (auto &a : traffic.ag)
              if (a.on && len(flat(a.p - hero.p)) < 300) real++, out += traffic.geo[a.plan[0]].out - a.s < 700, over += a.halt == Traffic::H_LEAVE, still += a.v < .3f && a.halt != Traffic::H_LEAVE;
            fprintf(stderr, "exits t %.0f: %d drivers near, %d on their way out, %d pulling over, %d standing otherwise; %d went in plain sight\n", t, real, out, over, still, lost);
          }
        } else if (c.what == "ruins") {
          if (i % 60) continue;
          int down = 0, wrecks = 0, old = 0;
          for (auto &t : ::W.tile)
            if (t->state == Tile::LIVE)
              for (int k = t->prop0; k < t->prop0 + t->nprop; k++) down += ::W.props[k].broken;
          int flat = 0;  // walls that let people through though their house stands
          for (auto &t : ::W.tile)
            if (t->state == Tile::LIVE)
              for (int k = t->sol0; k < t->sol0 + t->nsol; k++) if (const Solid &s = ::W.sol[k]; s.house >= 0 && !Wrecks::piece(s.house) && !gWrecks.of(s.house).down)
                  flat += s.y0 > 9e5f || (s.t == SOL_POLY && s.ya < Wrecks::house(s.house).base + CURB + RUBBLE + .01f);
          fprintf(stderr, "ruins: %d walls missing, %d houses down\n", flat, [] { int n = 0; for (int id : gWrecks.hurt()) n += gWrecks.of(id).down; return n; }());
          for (auto &v : cars.v) wrecks += v.on && v.wrecked, old += v.on && v.stolen;
          fprintf(stderr, "ruins t %.0f: %zu houses, %d props down, %d wrecks, %d stolen, day %d hour %.1f, at %.0f %.0f mode %d\n", t, gWrecks.hurt().size(), down, wrecks, old, gEnv.day, gEnv.hour, hero.p.x, hero.p.z, hero.mode);
        } else if (c.what == "account") {
          if (i % 30 == 0) fprintf(stderr, "account t %.1f page %d row %d busy %d phase %d key %d: %s | %s\n", t, account.page, account.at, account.busy(), net.phase, !net.token.empty(), account.note.c_str(), net.note.c_str());
        } else if (c.what == "friends") {
          static std::string was;
          std::string o = fmt("there %d page %d asks [%s] who [%s] note [%s] hint [%s]\n", friends.there, friends.live, friends.asks.c_str(), friends.who.c_str(), friends.note.c_str(), gDash.tipT > 0 ? gDash.tip.c_str() : "");
          int k = 0;
          for (auto &r : friends.rows()) o += fmt("  %c %s%s | %s\n", k++ == friends.at ? '>' : ' ', r.head.empty() ? "" : (r.head + ": ").c_str(), r.a.c_str(), r.b.c_str());
          if (o != was) fprintf(stderr, "friends t %.1f ", t), fputs(o.c_str(), stderr), was = o;
        } else if (c.what == "ladycar") {  // once she is 3 m out a car crosses before her at n[0] m/s, 0: it stands in her way; tells whether she is ever inside of one
          static int car = -1, in = 0;
          if (!c.done) car = -1, in = 0, c.done = true;
          const vec3 u = norm(flat(deeds.b - deeds.a)), rt{-u.z, 0, u.x};
          const float v = c.n[0];
          if (car < 0 && deeds.ladySt == 2 && len(flat(deeds.lady.p - deeds.a)) > 3) car = cars.spawn(VK_SEDAN, onLand(deeds.lady.p + u * 2.4f - rt * (v > 0 ? 7.f : .6f) + vec3{0, .5f, 0}), atan2f(rt.z, rt.x), v > 0 ? VM_SIM : VM_PARKED);
          if (car >= 0 && v > 0 && cars.v[car].on) cars.v[car].v = rt * v;
          in += deeds.lady.on && life.carAt(deeds.lady.p, -.05f) >= 0;
          if (i % 30 == 0) fprintf(stderr, "ladycar t %.1f st %d at %.1f %.1f to go %.1f pace %.1f held %.1f, ticks inside a car %d, car %d\n", t, deeds.ladySt, deeds.lady.p.x, deeds.lady.p.z, len(flat(deeds.lady.p - deeds.b)), deeds.lady.sp, deeds.lady.held, in, car);
        } else if (c.what == "escort") {
          if (deeds.ladySt == 2 && len(flat(hero.p - deeds.lady.p)) > 1.5f) hero.p = deeds.lady.p + norm(flat(deeds.a - deeds.b)) * 1.2f;
        } else if (c.what == "net") {
          if (i % 30) continue;
          fprintf(stderr, "net t %.1f phase %d %s hour %.2f day %d rain %.1f, he %.1f %.1f with $%ld, junk %zu, chat %s\n", t, net.phase, net.note.c_str(), gEnv.hour, gEnv.day, gEnv.rain, hero.p.x, hero.p.z, hero.cash, net.junk.size(), net.chat.empty() ? "" : net.chat.back().text.c_str());
          fprintf(stderr, "  looks: mine %08x", print(player.look));
          for (auto &q : net.guest) fprintf(stderr, ", %s %08x", q.second.name.c_str(), print(q.second.look));
          fprintf(stderr, "\n");
          if (net.on()) {
            fprintf(stderr, "  clock %.6f off %.2f ms;", std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count(), (net.railNow() - net.railT) * 60 / Env::FAST * 1000);
            for (int k = 0; k < trains.runs; k++) fprintf(stderr, " train %d %.2f v %.1f", trains.run[k].line, trains.run[k].head, trains.run[k].v);
            fprintf(stderr, "\n");
          }
          for (auto &q : net.guest)
            fprintf(stderr, "  %d %s here %d car %d mode %d at %.2f %.2f %.2f v %.1f late %.3f\n", q.first, q.second.name.c_str(), q.second.here, q.second.car, q.second.now.mode, q.second.now.p.x, q.second.now.p.y, q.second.now.p.z, len(q.second.now.v), q.second.was.empty() ? 0 : net.clock - q.second.off - q.second.was.back().t);
          for (auto &q : net.junk)
            fprintf(stderr, "  wreck %d house %d prop %d mine %d gone %d car %d\n", q.first, q.second.house, q.second.prop, q.second.mine, q.second.gone, q.second.car);
        } else if (c.what == "pace" || c.what == "smooth") {
          paced = true;
          beat = c.what == "smooth";
        } else if (c.what == "log") {
          if (i % 6 == 0) log(t);
        } else if (c.what == "idling") {  // whatever stands within 15 m has its engine running
          for (auto &v : cars.v)
            if (v.on && v.id != hero.veh && len(v.p - hero.p) < 15) v.engine = true, v.idle = 0;
        } else if (c.what == "wheels") {  // the vehicles that wait near the start, and him above them
          if (i % 30 == 0) {
            const vec3 s = startAt();
            if (!i) player.toFoot(onLand(s + vec3{0, 1, 0}), 0);
            fprintf(stderr, "wheels: start %.1f %.1f %.1f\n", s.x, s.y, s.z);
            for (size_t k = 0; k < lots.spot.size(); k++) {
              const auto &q = lots.spot[k];
              const int h = lots.held[k].car;
              fprintf(stderr, "  %s at %.1f %.1f yaw %.0f, %s, ground %d, lane %d\n", VEH[q.kind].name, q.x, q.z, q.yaw * 180 / PI, h >= 0 ? "stands there" : "not there", (int)gTown.at(q.x, q.z), gMap.nearest({q.x, s.y, q.z}, nullptr, {0, 0, 0}, true, 1.2f));
            }
          }
        } else if (c.what == "ghosts") {  // cars within 60 m that are only drawn, and who holds the places
          if (i % 60 == 0) {
            int near_ = 0, ghost = 0, wreck = 0, on = 0;
            for (auto &a : traffic.ag)
              if (a.on && len(flat(a.p - hero.p)) < 60) near_++, ghost += a.car < 0;
            for (auto &k : traffic.spot)
              if (k.in && gTime - k.gone >= 900 && len(flat(k.p - hero.p)) < 60) near_++, ghost += k.car < 0;
            for (auto &v : cars.v) on += v.on, wreck += v.on && v.wrecked;
            fprintf(stderr, "ghosts %.0f s: %d of %d cars near by are only drawn; places %d of %d, wrecks %d\n", i / 60.f, ghost, near_, on, VEH_MAX, wreck);
          }
        } else if (c.what == "tankspot") {  // the place of the memorial and what the game means to do with it
          if (i % 60 == 0)
            for (auto &k : traffic.spot)
              if (k.kind == VK_TANK) {
                int by = -1;
                for (auto &v : cars.v)
                  if (v.on && len(flat(v.p - k.p)) < 8) by = v.id;
                fprintf(stderr, "tankspot t %.0f: %.0f m off, in %d car %d gone %.0f of %.0f, wanted %d occupied %d seen %d, near it %d kind %d gen %u of %u\n", t, len(flat(k.p - hero.p)), k.in, k.car, k.gone, gTime, traffic.wanted(k), traffic.occupied(k), traffic.seen(k.p, 262), by, by >= 0 ? cars.v[by].kind : -1, by >= 0 ? cars.v[by].gen : 0, k.id);
                if (by >= 0) fprintf(stderr, "  it stands at %.1f %.1f %.1f, up %.2f, mode %d, ground %.1f; the place %.1f %.1f %.1f; the eye %.1f %.1f %.1f looks %.2f %.2f\n", cars.v[by].p.x, cars.v[by].p.y, cars.v[by].p.z, cars.v[by].up().y, cars.v[by].mode, terrainY(k.p.x, k.p.z, k.p.y), k.p.x, k.p.y, k.p.z, player.camEye.x, player.camEye.y, player.camEye.z, hero.look.x, hero.look.z);
              }
        } else if (c.what == "sight") {
          if (i % 12 == 0 && hero.veh >= 0) {
            const vec3 q = player.aimAt, m = cars.v[hero.veh].at({0, 2.5f, 0}), w = norm(q - m);
            int who = -1;
            const float far_ = carsRay(m, w, 300, &who, hero.veh);
            fprintf(stderr, "sight t %.1f gun %.4f %.4f, %.1f m off, %.2f up, vehicle %d %.1f m off, health %.3f\n", t, cars.v[hero.veh].aim, cars.v[hero.veh].tilt, len(q - m), q.y - terrainY(q.x, q.z, q.y), who, far_, who >= 0 ? cars.v[who].health : 0);
          }
        } else if (c.what == "mark") {
          marks.push_back(&c);
        } else if (c.what == "keep") {
          if (hero.veh < 0) continue;
          const Vehicle &q = cars.v[hero.veh];
          float s;
          int l = gMap.nearest(q.p, &s, q.fwd());
          if (l < 0) continue;
          vec3 d, to = gMap.at(l, s + 14, &d);
          to = to + d * std::max(0.f, s + 14 - gMap.lane[l].len);  // straight on where it ends
          const vec3 f = norm(flat(q.fwd()));
          to = norm(flat(to + vec3{-d.z, 0, d.x} * c.n[2] - q.p));
          static vec3 was = f;
          const float turn = was.x * f.z - was.z * f.x, off = f.x * to.z - f.z * to.x - clampf(turn, -.02f, .02f) * 18, now =
               .008f + (i % 6) * .02f;  // a little: the key is down part of the time
          was = f;
          want[K_RIGHT] = off > now, want[K_LEFT] = off < -now;
          if (c.n[1] == 0) want[K_UP] = dot(q.v, f) < c.n[0], want[K_DOWN] = dot(q.v, f) > c.n[0] + 1.5f;
        } else if (c.what == "held") {
          gEnv.hour = c.n[0] + (t - c.a) / 3600;
        } else if (c.what == "saycount") {  // the same people, 300 near misses, bumps and the like at each karma: the moods, what is said aloud, a few examples
          if (i != (int)(c.a * 60)) continue;
          const std::pair<const char *, const Lines *> L[] = {{"near", &L_NEAR}, {"bump", &L_BUMP}, {"dodge", &L_DODGE}, {"stare", &L_STARE}, {"pass", &L_THANKS}, {"horn", &L_HORN}};
          std::vector<int> who;
          for (int k = 0; k < NPC_N; k++)
            if (life.npc[k].on && len(life.npc[k].p - life.me) < 20) who.push_back(k);
          const float kept = life.karma;
          for (auto &l : L)
            for (int k : {-100, -60, -25, 0, 25, 60, 100}) {
              life.karma = k * .01f;
              int mood[3] = {}, aloud = 0, none = 0;
              std::string some;
              for (int t = 0; t < 300 && !who.empty(); t++) {
                for (int q : who) life.npc[q].sayT = 0;
                Life::Npc &n = life.npc[who[t % who.size()]];
                n.say = nullptr;
                life.speak(n, *l.second, true, t % 10 != 9 || k == 0);
                if (!n.say) none++;
                else mood[n.feel + 1]++, aloud += n.aloud, t % 75 == 0 ? void(some += std::string(" / ") + n.say) : void();
              }
              fprintf(stderr, "saycount %-5s karma %4d: short %3d, plain %3d, kind %3d, aloud %3d, silent %d%s\n", l.first, k, mood[0], mood[1], mood[2], aloud, none, some.c_str());
            }
          life.karma = kept;
          for (int q : who) life.npc[q].sayT = 0;
        } else if (c.what == "saylog") {  // what people near him say, with their mood: saylog=karma keeps his karma there
          static const char *last[NPC_N];
          if (i == (int)(c.a * 60)) std::fill(last, last + NPC_N, nullptr);
          karma.set(c.n[0]);
          for (int k = 0; k < NPC_N; k++) {
            const auto &q = life.npc[k];
            if (q.on && q.sayT > 0 && q.say != last[k] && len(q.p - hero.p) < 9) fprintf(stderr, "saylog %.0f: %+d %s %s\n", c.n[0], q.feel, q.aloud ? "aloud" : "text ", q.say);
            last[k] = q.on && q.sayT > 0 ? q.say : nullptr;
          }
        } else if (c.what == "runover") {  // the car of "put" drives on at n[0] m/s whatever it meets: how far it takes him along
          static vec3 from;
          static float most = 0, pushed = 0;
          if (i == (int)(c.a * 60)) from = hero.p, most = pushed = 0;
          if (put < 0) continue;
          Vehicle &v = cars.v[put];
          const vec3 f = norm(flat(v.fwd()));
          v.v = f * c.n[0] + vec3{0, v.v.y, 0};
          if (hero.mode == PM_RAGDOLL) pushed = len(flat(player.rag.p[0] - from));
          most = std::max(most, player.rag.drag);
          if (i % 30 == 0) fprintf(stderr, "runover %.1f: he is %.1f m from there, car %.1f m past him, mode %d hp %.2f drag %.1f past %d\n", t, pushed, dot(v.p - player.rag.p[0], f), hero.mode, hero.hp, player.rag.drag, player.rag.past);
        } else if (c.what == "gate") {
          struct Gate {
            int n = 0, bus = 0;
            float far_ = 0;
            std::map<uint32_t, float> x;
          };
          static std::map<std::pair<float, float>, Gate> gates;
          Gate &g = gates[{c.n[0], c.n[1]}];
          if (i == (int)(c.a * 60)) g = Gate();
          float s = 0;
          vec3 d;
          const vec3 at0{c.n[0], gTown.lift(c.n[0], c.n[1]), c.n[1]};
          const int l = gMap.nearest(at0, &s);
          if (l < 0) continue;
          const vec3 m = gMap.at(l, s, &d);
          g.far_ = len(flat(m - at0));
          for (auto &a : traffic.ag) {
            if (!a.on || a.st != Traffic::T_DRIVE || a.kind == VK_BMX) continue;
            const vec3 w = a.F - m;
            const float x = dot(w, d);
            if (fabsf(x) > 12 || fabsf(dot(w, vec3{-d.z, 0, d.x})) > 22 || fabsf(dot(a.dir, d)) < .8f || fabsf(w.y) > 3) continue;
            const auto q = g.x.find(a.gen);
            if (q != g.x.end() && (q->second < 0) != (x < 0)) g.n++, g.bus += a.bus >= 0;
            g.x[a.gen] = x;
          }
          if (i % 30 == 0 && t + .51f > c.b) fprintf(stderr, "gate %.0f %.0f %s hour %.1f: %d in %.0f s, %d of them buses, %.0f an hour, road %.0f m off\n", c.n[0], c.n[1], gMap.road[gMap.lane[l].road].name, gEnv.hour, g.n, c.b - c.a, g.bus, g.n * 3600 / (c.b - c.a), g.far_);
        } else if (c.what == "heeds") {
          if (hero.veh < 0) continue;
          struct Who {
            float v0 = -1, d0 = 0, moved = -1, past = -1, off = 0, left = 0, kerb = 0, lat0 = 0;
            bool met = false, block = false, slow = false, lost = false;
          };
          static std::map<uint32_t, Who> who;
          static int cross_;
          if (i == (int)(c.a * 60)) who.clear(), cross_ = 0;
          const Vehicle &q = cars.v[hero.veh];
          const vec3 f = norm(flat(q.fwd())), rt{-f.z, 0, f.x};
          const float v = std::max(0.f, dot(q.v, f));
          for (auto &a : traffic.ag) {
            if (!a.on || a.st != Traffic::T_DRIVE || a.car == hero.veh || a.kind == VK_BMX) continue;
            const vec3 w = a.p - q.p;
            const float x = dot(w, f), z = dot(w, rt);
            const Lane &l = gMap.lane[a.plan[0]];
            auto k = who.find(a.gen);
            if (k == who.end()) {
              if (x < 5 || x > 220 || fabsf(z) > 9 + x * .1f || dot(a.dir, f) < .7f || fabsf(w.y) > 5) continue;
              k = who.emplace(a.gen, Who()).first, k->second.v0 = a.v, k->second.d0 = x, k->second.lat0 = a.lat;
            }
            Who &o = k->second;
            if (o.moved < 0 && x > 0 && v > 2 && fabsf(a.latT - a.home) > .3f && fabsf(a.lat - o.lat0) > .15f) o.moved = x;
            if (!o.met && x > 0 && x < 14 + VEH[a.kind].half.x && dot(a.dir, f) > .7f) o.met = true, o.block = fabsf(z) < VEH[a.kind].half.z + q.s().half.z + .15f, o.slow = a.v < 3;
            if (o.past < 0 && o.met && x < -8) o.past = t;
            const float hw = gMap.road[l.road].hw, out = l.link ? 0 : fabsf(gMap.aside(a.plan[0], a.s) + a.lat) + VEH[a.kind].half.z - hw;
            if (gTown.on && out > .15f && !l.link && a.halt == Traffic::H_NONE) {
              if (o.kerb == 0) fprintf(stderr, "heeds: t %.1f %s %.1f m over the edge of %s at %.0f %.0f, lat %.1f\n", t, VEH[a.kind].name, out, gMap.road[l.road].name, a.p.x, a.p.z, a.lat);
              o.kerb += DT;
            }
            if (o.past > 0 && t > o.past + 8) o.off = fabsf(a.lat - a.home) > .5f && !l.link && a.halt == Traffic::H_NONE ? o.off + DT : o.off, o.left += DT;
            if (o.past > 0 && t > o.past + 20 && !o.lost && o.off > 10) o.lost = true, fprintf(stderr, "heeds: t %.1f %s has not found back at %.0f %.0f, lat %.1f to %.1f, %.1f m/s, foe %d, why %c\n", t, VEH[a.kind].name, a.p.x, a.p.z, a.lat, a.latT, a.v, a.foe, a.why ? a.why : '-');
          }
          if (i % 30 == 0 && t + .51f > c.b) {
            std::vector<float> d;
            int met = 0, block = 0, slow = 0, none = 0, lost = 0, kerb = 0;
            for (auto &[g, o] : who) {
              kerb += o.kerb > .5f, lost += o.lost;
              if (!o.met) continue;
              met++, block += o.block, slow += o.slow;
              if (o.moved > 0) d.push_back(o.moved);
              else none++;
            }
            std::sort(d.begin(), d.end());
            fprintf(stderr, "heeds: siren %d, came up behind %d, in his way %d, slower than 3 m/s %d, never moved over %d; the others began %.0f m ahead (median), %.0f to %.0f; over the edge %d, not found back %d\n", q.siren, met, block, slow, none, d.empty() ? 0.f : d[d.size() / 2], d.empty() ? 0.f : d[d.size() / 10], d.empty() ? 0.f : d[d.size() * 9 / 10], kerb, lost);
          }
        } else if (c.what == "weave") {
          if (hero.veh < 0) continue;
          const Vehicle &q = cars.v[hero.veh];
          const vec3 f = norm(flat(q.fwd())), rt{-f.z, 0, f.x};
          const float v = std::max(0.f, dot(q.v, f));
          static std::map<uint32_t, float> side;  // who was how far ahead of him
          static int passed = 0, brakes = 0, bangs = 0, stood = 0, met = 0, slow_ = 0, aside_ = 0, wide_ = 0;
          static float way = 0, lat = 0, hitT = -9;
          static bool on = false;
          static vec3 was = f;
          static float from_ = -1;
          if (i == (int)(c.a * 60) + 1 || t < from_) side.clear(), passed = brakes = bangs = stood = met = slow_ = aside_ = wide_ = 0, way = lat = 0, hitT = -9, was = f;
          from_ = t;
          way += v * DT, stood += v < 1;
          for (auto &a : traffic.ag)
            if (a.on && a.st == Traffic::T_DRIVE && a.car != hero.veh && dot(a.dir, f) > .7f && len(a.p - q.p) < 40) {
              const vec3 w = a.p - q.p;
              const float x = dot(w, f);
              if (fabsf(dot(w, rt)) > 9) continue;
              float &b = side[a.gen];
              if (b > 4 && x < -4) passed++, b = -1;
              if (b > 15 && x < 15 && !gMap.lane[a.plan[0]].link) {  // he is close behind this one: does it make room, and how wide is the gap beside it?
                met++, slow_ += a.v < 2.5f, aside_ += fabsf(a.lat) > .5f, b = 15;
                std::vector<vec2> e{{-99, 0}, {99, 0}};
                const Lane &l = gMap.lane[a.plan[0]];
                vec3 d;
                float at;
                gMap.nearest(a.p, &at, a.dir);
                const vec3 m = gMap.at(a.plan[0], a.s, &d), rt_{-d.z, 0, d.x};
                const float mid = gMap.aside(a.plan[0], a.s), hw = gMap.road[l.road].hw;
                e = {{-mid - hw - 1, 1}, {hw - mid + 1, 1}};
                for (auto &o : traffic.ob)
                  if (o.who != 1000 + hero.veh && fabsf(dot(o.p - m, d)) < 5) e.push_back({dot(o.p - m, rt_), o.hx * fabsf(dot(o.f, rt_)) + o.hz * fabsf(dot(o.f, d))});
                std::sort(e.begin(), e.end(), [](vec2 a, vec2 b) { return a.x < b.x; });
                float gap = 0, end = -99;
                for (auto &q : e) gap = end > -99 ? std::max(gap, q.x - q.y - end) : gap, end = std::max(end, q.x + q.y);
                wide_ += gap > 2.5f;
              }
              if (b == 0 || (x > 4 && b >= 0)) b = x > 4 ? x : b;
            }
          for (auto &e : gEvents.now)
            if (e.type == EV_CRASH && (e.who == hero.veh) && e.mag > 1 && t - hitT > 1) bangs++, hitT = t, fprintf(stderr, "through: t %.1f bang %.1f at %.0f %.0f, %.1f m/s\n", t, e.mag, q.p.x, q.p.z, v);
          const bool drawn = c.n[1] > 0;
          static float gv, glat, gs;
          static int gl = -1;
          if (i == (int)(c.a * 60) + 1) gl = -1;
          float s;
          static int way_[2] = {-1, -1};  // the lane he follows, and the one after it: straight on, or as he must
          int l = -1;
          for (int k = 0; k < 2; k++)  // on the same one as long as he is by it
            if (const int o = way_[k]; o >= 0) {
              vec3 e;
              for (float x = 0; x < gMap.lane[o].len; x += 1)
                if (const vec3 w = gMap.at(o, x, &e) - q.p; fabsf(dot(w, e)) < .8f && len(flat(w)) < 9) l = o, s = x;
            }
          if (drawn && gl >= 0) l = gl, s = gs;
          if (l < 0) l = gMap.nearest(q.p, &s, f);
          if (l < 0) continue;
          const auto after = [&](int o) {
            int b = -1;
            for (int k : gMap.lane[o].next)
              if (b < 0 || abs(gMap.lane[k].turn) < abs(gMap.lane[b].turn)) b = k;
            return b;
          };
          if (l != way_[0]) way_[0] = l, way_[1] = after(l);
          const Lane &L = gMap.lane[l];
          vec3 d;
          const vec3 at0 = gMap.at(l, s, &d), r0{-d.z, 0, d.x};
          const float mid = gMap.aside(l, s), hw = gMap.road[L.road].hw, here = dot(q.p - at0, r0), lo_ = gMap.road[L.road].back.empty() ? -mid - hw + 1.3f : -mid - hw + 1.3f;
          float best = -1e9f, free_ = 99, vo = 0;
          int whom = -1;
          for (float k = -5.4f; k < 3.7f; k += .3f) {
            if (L.link ? !drawn && fabsf(k) > .1f : k < lo_ || mid + k > hw - 1.2f) continue;
            const float far__ = drawn ? 130 : 60;
            float g = far__, w_ = 0;
            int at_ = -1;
            for (auto &o : traffic.ob) {
              if (o.who == 1000 + hero.veh) continue;
              const vec3 w = o.p - q.p;
              const float x = dot(w, d), z = dot(o.p - at0, r0), hx = o.hx * fabsf(dot(o.f, d)) + o.hz * fabsf(dot(o.f, r0)), hz = o.hx * fabsf(dot(o.f, r0)) + o.hz * fabsf(dot(o.f, d)), ov = dot(o.v, d);
              if (x < (drawn && fabsf(here - z) < hz + .8f ? 1 : -4) || x > far__) continue;  // whoever comes up behind him has to see to that himself
              const float z0 = std::min(here, k), z1 = std::max(here, k);
              const bool near_ = x - hx < 3.4f && z + hz > z0 - 1.1f && z - hz < z1 + 1.1f;
              if (!near_ && fabsf(z - k) > hz + 1.2f) continue;
              const float x_ = x - hx - 2.6f + std::min(0.f, ov) * 1.5f;
              if (x_ < g) g = std::max(x_, 0.f), w_ = std::max(0.f, ov), at_ = o.who;
            }
            const float w = std::min(g + w_ * 2, far__) - fabsf(k - lat) * 2 - fabsf(k) * .8f;
            if (w > best) best = w, free_ = g, vo = w_, lat = k, whom = at_;
          }
          float top = std::min(c.n[0], vo + sqrtf(2 * 4.5f * std::max(0.f, free_ - (drawn ? 1.2f : 7))));
          if (const Junction &j = gMap.node[L.n1]; j.signal && gMap.lamp(L, gTime) == SG_RED && L.len - s < v * v / 9 + 12) top = std::min(top, 8.f);
          if (drawn) {
            if (gl < 0) gl = l, gs = s, gv = 0, glat = here;
            static float held_ = 0, rev = 0;
            held_ = gv < .3f && free_ < 2.5f ? held_ + DT : 0;
            if (i == (int)(c.a * 60) + 1) held_ = rev = 0;
            hero.heat = 0, cars.v[hero.veh].health = 1;  // nobody comes for him because of the car
            if (held_ > 1.5f)
              for (auto &o : traffic.ob)
                if (const vec3 w = o.p - q.p; o.who != 1000 + hero.veh && len(flat(w)) < 16 && dot(w, f) > -6) {
                  const Traffic::Agent *a = o.who < 1000 ? &traffic.ag[o.who] : nullptr;
                  fprintf(stderr, "  held by %d: %.1f ahead %.1f right, %.1f m/s", o.who, dot(w, f), dot(w, rt), len(o.v));
                  if (a) fprintf(stderr, ", lane %d%s of %.0f m s %.0f, lat %.1f to %.1f, why %c, edge %d, foe %d, %s", a->plan[0], gMap.lane[a->plan[0]].link ? " link" : "", gMap.lane[a->plan[0]].len, a->s, a->lat, a->latT, a->why ? a->why : '-', a->edge, a->foe, VEH[a->kind].name);
                  fprintf(stderr, "\n");
                }
            if (held_ > 1.5f) rev = 2.5f, held_ = 0;  // too close behind somebody to steer out: a little back, when nobody stands there
            bool room_ = gs > 1;
            for (auto &o : traffic.ob)
              if (const vec3 w = o.p - q.p; o.who != 1000 + hero.veh && dot(w, f) < 0 && dot(w, f) > -q.s().half.x - o.hx - 1.2f && fabsf(dot(w, rt)) < 1.1f + o.hz) room_ = false;
            if ((rev -= DT) > 0 && room_) gs -= 2.2f * DT, gv = 0;
            else gv += clampf(std::max(0.f, top) - gv, -8 * DT, 3.5f * DT), gs += gv * DT;
            glat += clampf(lat - glat, -std::min(2.f, .45f * gv), std::min(2.f, .45f * gv)) * (fabsf(lat - glat) < .03f ? 0.f : DT);
            while (gs > gMap.lane[gl].len && after(gl) >= 0) {
              vec3 e0, e1;
              const vec3 a0 = gMap.at(gl, gMap.lane[gl].len, &e0), a1 = gMap.at(after(gl), 0, &e1);
              glat += dot(a0 - a1, vec3{-e1.z, 0, e1.x});  // where the next piece begins beside this one he goes straight on
              gs -= gMap.lane[gl].len, gl = after(gl);
            }
            vec3 e;
            vec3 p = gMap.at(gl, std::min(gs, gMap.lane[gl].len), &e);
            p += vec3{-e.z, 0, e.x} * glat;
            p.y = W.ground(p.x, p.z, p.y + 1).y + .02f;
            Vehicle &m = cars.v[hero.veh];
            m.p = p, m.q = qbasis(norm(e), {0, 1, 0}), m.v = norm(e) * gv, m.w = {0, 0, 0}, hero.p = p;
            if (gv < c.n[0] * .4f && !on) brakes++;
            on = gv < c.n[0] * .4f;
            if (i % 60 == 0) {
              fprintf(stderr, "through: t %.0f at %.0f %.0f, %.1f m/s, free %.0f to %d at %.1f m/s, lane %d s %.0f/%.0f, he %.1f wants %.1f", t, p.x, p.z, gv, free_, whom, vo, gl, gs, gMap.lane[gl].len, glat, lat);
              if (whom >= 0 && whom < 1000) fprintf(stderr, ", that one lat %.1f to %.1f, %.1f m/s, why %c, halt %d, lane %d s %.0f, %.1f ahead %.1f right, hark %.1f heard %.1f from %d", traffic.ag[whom].lat, traffic.ag[whom].latT, traffic.ag[whom].v, traffic.ag[whom].why ? traffic.ag[whom].why : '-', (int)traffic.ag[whom].halt, traffic.ag[whom].plan[0], traffic.ag[whom].s, dot(traffic.ag[whom].p - p, f), dot(traffic.ag[whom].p - p, rt), traffic.ag[whom].hark, traffic.ag[whom].heard, traffic.ag[whom].from);
              fprintf(stderr, "\n");
            }
            if (i % 900 == 0 || (i % 30 == 0 && t + .51f > c.b)) fprintf(stderr, "through: siren %d, %.0f m at %.1f m/s, passed %d, braked %d times, %d bangs, stood %.0f s; came up behind %d: slower than 2.5 m/s %d, aside %d, room to pass %d\n", q.siren, way, way / std::max(1.f, (float)(t - c.a)), passed, brakes, bangs, stood * DT, met, slow_, aside_, wide_);
            continue;
          }
          const float s1 = s + std::max(9.f, v * .8f);
          float rest = s1;
          int o_ = l;
          while (rest > gMap.lane[o_].len && after(o_) >= 0) rest -= gMap.lane[o_].len, o_ = after(o_);
          vec3 to = gMap.at(o_, rest, &d);
          to = to + d * std::max(0.f, rest - gMap.lane[o_].len) + vec3{-d.z, 0, d.x} * lat;
          to = norm(flat(to - q.p));
          const float turn = was.x * f.z - was.z * f.x, off = f.x * to.z - f.z * to.x - clampf(turn, -.02f, .02f) * 18, now = .008f + (i % 6) * .02f;
          was = f;
          want[K_RIGHT] = off > now, want[K_LEFT] = off < -now, want[K_UP] = v < top, want[K_DOWN] = v > top + 1.5f;
          static float stuck = 0, back_ = 0;
          stuck = len(q.v) < .5f && free_ < 3 ? stuck + DT : 0;
          if (stuck > 2) {
            back_ = 1.8f, stuck = 0;
            for (auto &o : traffic.ob)
              if (const vec3 w = o.p - q.p; o.who != 1000 + hero.veh && fabsf(dot(w, d)) < 14 && fabsf(dot(w, r0)) < 9) fprintf(stderr, "  %d x %.1f z %.1f half %.1f %.1f v %.1f\n", o.who, dot(w, d), dot(o.p - at0, r0), o.hx, o.hz, len(o.v));
          }
          if ((back_ -= DT) > 0) want[K_UP] = want[K_LEFT] = want[K_RIGHT] = false, want[K_DOWN] = true;  // too close behind him to steer out: a little back
          if (i % 60 == 0) {
            fprintf(stderr, "through: t %.0f at %.0f %.0f, %.1f m/s, may %.1f, free %.0f to %d at %.1f m/s, lane %d s %.0f/%.0f, he %.1f wants %.1f, turn %.2f", t, q.p.x, q.p.z, v, top, free_, whom, vo, l, s, L.len, here, lat, off);
            if (whom >= 0 && whom < 1000) fprintf(stderr, ", that one lat %.1f to %.1f, %.1f m/s, why %c, hark %.1f heard %.1f from %d", traffic.ag[whom].lat, traffic.ag[whom].latT, traffic.ag[whom].v, traffic.ag[whom].why ? traffic.ag[whom].why : '-', traffic.ag[whom].hark, traffic.ag[whom].heard, traffic.ag[whom].from);
            fprintf(stderr, "\n");
          }
          if (want[K_DOWN] && !on && v > 3) brakes++;
          on = want[K_DOWN];
          if (i % 900 == 0 || (i % 30 == 0 && t + .51f > c.b)) fprintf(stderr, "through: siren %d, %.0f m at %.1f m/s, passed %d, braked %d times, %d bangs, stood %.0f s; came up behind %d: slower than 2.5 m/s %d, aside %d, room to pass %d\n", q.siren, way, way / std::max(1.f, (float)(t - c.a)), passed, brakes, bangs, stood * DT, met, slow_, aside_, wide_);
        } else if (c.what == "rplug" && !c.done) {
          rimmed = c.n[0] > 0;
          const bool can = platRimTest(rimmed ? &rhold : nullptr);
          PlatPad p;
          PlatRim r;
          for (int k = 0; can && rimmed && k < 300; k++, usleep(10000))
            if (platPads(&p, 1), platRims(&r, 1)) break;
          fprintf(stderr, "rplug: %s\n", !can ? "no virtual device here (/dev/uinput)" : !rimmed ? "pulled out" : *r.name ? r.name : platPadNote());
        } else if (c.what == "rim") {  // turned so far, or to and fro in so many seconds
          rhold.axis[0] = c.n[1] > 0 ? c.n[0] * sinf((t - c.a) * TAU / c.n[1]) : c.n[0];
        } else if (c.what == "rfree") {  // nobody holds it: turned by its motor alone. n: how hard that one is, about 14 for a small wheel, 34 for a direct one
          const float T = platRimSeen(nullptr) * (rims.cur ? rims.cur->sign : 1);
          for (int k = 0; k < 8; k++) {
            const float rub = .07f * c.n[0], go = T * c.n[0];
            const float a = go - (fabsf(rfreeV) > .01f ? sgn(rfreeV) * rub : clampf(go, -rub, rub));
            rfreeV += a / 480;
            rhold.axis[0] = clampf(rhold.axis[0] + rfreeV / 480, -1, 1);
            if (fabsf(rhold.axis[0]) >= 1) rfreeV = 0;
          }
        } else if (c.what == "rped") {  // gas, brake, clutch
          rhold.axis[2] = 1 - 2 * c.n[0], rhold.axis[5] = 1 - 2 * c.n[1], rhold.axis[1] = 1 - 2 * c.n[2];
        } else if (c.what == "rbtn") {
          for (float b : {c.n[0], c.n[1]})
            if (b > 0) rhold.down[(int)b / 32] |= 1u << (int)b % 32;
        } else if (c.what == "rset" && rims.cur) {  // number of Rims::numbers, value
          *Rims::numbers(*rims.cur)[(int)c.n[0]].v = (int)c.n[1], rims.cur->guess = false;
        } else if (c.what == "shaken") {
          fprintf(stderr, "shaken t %.2f %.3f\n", t, platRimSeen(nullptr));
        } else if (c.what == "rlog") {
          int sent = 0;
          const float felt = platRimSeen(&sent);
          if (i % std::max(1, (int)c.n[0]) == 0) {
            const Vehicle *q = hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
            fprintf(stderr, "rlog t %.2f %s page %d row %d on %d steer %.3f gas %.2f brake %.2f clutch %.2f lever %d in %d stalled %d kmh %.1f rpm %.0f thr %.2f brk %.2f | pull %.3f kick %.2f rough %.2f out %.3f felt %.3f sent %d | %s %s\n", t, game.mode == Game::PLAY ? "play" : "menu", front.page, front.page == Front::HOME ? front.sel : front.page == Front::WHEEL ? wheelPage.at : front.opt, rims.on,
                    sim.wheel, in.gas, in.brake, sim.clutch, sim.lever, sim.engaged, sim.stalled, q ? len(q->v) * 3.6f : 0, q ? q->rpm : 0, q ? q->in.thr : 0, q ? q->in.brk : 0, sim.pull, sim.kick, sim.rough, rims.out * rims.gain, felt, sent,
                    rims.listen >= 0 ? rims.ask().c_str() : rims.tryNote.c_str(), gDash.tipT > 0 ? gDash.tip.c_str() : "");
          }
        } else if (c.what == "stick") {
          in.pad = true, in.lx = in.steer = c.n[0], in.ly = c.n[1];
        } else if (c.what == "circle") {  // wheel hard over at c.n[0] km/h: how wide the circle is that the outer front wheel draws
          if (hero.veh >= 0) {
            const Vehicle &q = cars.v[hero.veh];
            static float yaw0, way, turned_, tilt;
            static vec3 at0;
            const float kmh = len(flat(q.v)) * 3.6f;
            in.pad = true, in.lx = in.steer = c.n[1] ? c.n[1] : 1, in.gas = clampf((c.n[0] - kmh) * .12f, 0, 1), in.brake = clampf((kmh - c.n[0] - 2) * .1f, 0, 1);
            if (t - c.a < dt * 1.5f || t - c.a < 3) yaw0 = q.yaw(), at0 = q.p, way = turned_ = 0, tilt = 1;
            tilt = std::min(tilt, q.up().y);
            turned_ += fabsf(wrapPi(q.yaw() - yaw0)), way += len(flat(q.p - at0)), yaw0 = q.yaw(), at0 = q.p;
            if (t + dt >= c.b) {
              const VehSpec &s = q.s();
              const float R = way / std::max(turned_, 1e-3f), inner = sqrtf(std::max(0.f, R * R - 0.f));
              fprintf(stderr, "circle %-20s on ground %d asked %2.0f km/h, drove %4.1f, wheels at %4.1f deg, circle of the outer front wheel %.1f m across (its middle %.1f), turned %.0f deg, leaned %.0f deg\n", s.name, (int)W.ground(q.p.x, q.p.z, q.p.y + .5f).surf, c.n[0], way / (c.b - c.a - 3) * 3.6f, q.steer * 180 / PI,
                      2 * sqrtf((inner + s.track) * (inner + s.track) + s.axF * s.axF), 2 * R, turned_ * 180 / PI, acosf(clampf(tilt, -1, 1)) * 180 / PI);
            }
          }
        } else if (c.what == "pedals") {
          in.gas = c.n[0], in.brake = c.n[1], in.clutch = c.n[2], in.hand = c.n[3];
        } else if (c.what == "wheel") {
          in.rim = true, in.steer = c.n[1] > 0 ? c.n[0] * sinf((t - c.a) * TAU / c.n[1]) : c.n[0];
        } else if (c.what == "cartlog") {
          cartLog(i);
        } else if (c.what == "trace") {  // bit for bit, to compare two builds
          const bool car = hero.veh >= 0;
          const vec3 p = car ? cars.v[hero.veh].p : hero.p, q = car ? cars.v[hero.veh].v : hero.v;
          fprintf(stderr, "trace %d mode %d p %a %a %a v %a %a %a yaw %a", i, (int)hero.mode, p.x, p.y, p.z, q.x, q.y, q.z, hero.yaw);
          if (car) fprintf(stderr, " in %a %a %a wheels %a rpm %a gear %d", cars.v[hero.veh].in.thr, cars.v[hero.veh].in.brk, cars.v[hero.veh].in.steer, cars.v[hero.veh].steer, cars.v[hero.veh].rpm, cars.v[hero.veh].gear);
          fprintf(stderr, "\n");
        } else if (c.what == "voice") {
          if (c.span || !c.done) Listen::voice((int)c.n[0], c.n[1]);
        } else if (c.what == "listen") {
          hears = true;
          if (!c.done) heard.done(), heard.name = c.text.substr(0, c.text.find(',')), heard.parts = c.text.find(',') == std::string::npos ? 0 : atoi(c.text.c_str() + c.text.find(',') + 1);
        } else if (c.what == "skipframes") {
          skipFrames = true;  // run a pair of network games at real speed during the trick
        } else if (c.what == "sq" && c.n[0] == 6) {
          review = true;
        } else if (c.what == "mouse") {
          clicks |= (int)c.n[0];
          in.wheel += c.n[1];
        } else if (c.what == "look") {
          in.mx += c.n[0] * dt;
          in.my += c.n[1] * dt;
        } else if (!c.keys.empty())
          for (int k : c.keys) want[k] = true, pads.keys(), rims.keys(k);
        else if (!c.done)
          act(c);
        c.done = true;
      }
      if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
        // Outside the phone the same arrows and mouse go to the menu, as in window.inc.
        for (int k = 0; k < 4; ++k) want[K_UP + k] |= want[K_NAVU + k];
        want[K_PAUSE] |= want[K_BACK];
        front.wheel += in.wheel;
        const bool left = clicks & 1;
        if (left && !menuLeft) front.press = true;
        if (!left && front.press) front.click = true, front.press = false;
        menuLeft = left;
        if (clicks & 2) front.right = true;
        clicks = 0;
      } else menuLeft = false;
      for (int src : {SRC_LEFT, SRC_RIGHT}) {
        const bool down = clicks & (src == SRC_LEFT ? 1 : 2);
        if (down != mouse.on[src]) {
          Input event;
          mouse.set(src, down, event);
        }
        if (down) want[mouse.bound[src]] = true;
      }
      if (plugged) platPadTest(&hold);
      if (rimmed) platRimTest(&rhold);
      if (scriptPad) {
        hold.id = 1;
        hold.hit = hold.down & ~heldButtons;
        heldButtons = hold.down;
        bool lost = false;
        pads.step(in, want, dt, game.doing(), true, &lost, &hold);
      } else if (padtest) {
        bool lost = false;
        hold.id = 1;
        hold.hit = hold.down & ~pads.p.down;
        pads.readPads(in, want, dt, game.doing(), true, &lost, &hold, 1);
      } else if (padded || plugged || rimmed) {
        const Input was = in;
        game.feed(want, 1 / 60.f, true);
        if (!in.felt()) in = was;
      }
      padded |= plugged || rimmed;
      for (int k = 0; k < K_COUNT; k++) {
        in.hit[k] = (test && in.hit[k]) || (want[k] && !in.down[k]);  // a picture without a tick has not read it
        in.down[k] = want[k];
      }
      // After a long load, resume real time instead of racing through network poses.
      if (skipFrames && net.on()) began = std::max(began,now() - (i+1) / 60.);
      if (real || net.phase != Net::OFF || net.again || account.busy())
        while (!test && now() < began + i / 60.) usleep(500);  // the others do not wait
      else
        began = now() - i / 60.;
      const double t0 = now();
      if (report.able()) speed.picture(t0, tellMs, R.gpuMs, game.mode == Game::PLAY, w, h, 60);  // else no script could try the reports
      View v = game.advance(dt, !test);
      tellMs = (now() - t0) * 1000;
      if (review) {
        auto &r = squirrelReplay;
        static bool was = false, waiting = false;
        static double slow = 0, waited = 0;
        static int blocked = 0, shots = 0, particles = 0;
        static long count = 0;
        static vec3 live;
        static float hour = 0;
        if (!was && r.on) {
          count = recd.count, live = hero.p, hour = gEnv.hour;
          waited = 0, slow = 0, blocked = shots = particles = 0;
          fprintf(stderr,"watch: %s, %d frames %zu guests, hour %.2f live %.2f, %.2f ms start\n",r.title.c_str(),r.last+1,r.cut.others.size(),r.cut.env.hour,hour,tellMs);
        }
        if (was && !r.on) fprintf(stderr,"watch: end %.2f ms, advanced %ld ticks, moved %.2f m, hour change %.3f, mode %d\n",
                                tellMs,recd.count-count,len(hero.p-live),gEnv.hour-hour,(int)game.mode);
        if (r.loading) waited += dt;
        if (r.on) slow = std::max(slow,tellMs);
        if (waiting && !r.loading) fprintf(stderr,"watch: loading %.2f s, longest advance %.2f ms, interrupted %d\n",waited,slow,!r.on);
        waiting = r.loading;
        if (was && !r.on) fprintf(stderr,"watch: %d/%d obstructed, longest advance %.2f ms, %zu shadows left, %ld marks, peak %d particles\n",
                                 blocked,shots,slow,fx.shades.size()+r.trail.shades.size(),r.trail.marked,particles);
        if (r.on && !r.loading) {
          shots++;
          particles = std::max(particles,(int)r.trail.ps.size());
          int k = std::min(r.last,(int)lround(r.frame-dt*30*r.speed));
          if (r.room(r.body.v[k],v.eye,k) < .82f) blocked++;
        }
        if (r.on && !r.loading && !(i%15)) {
          auto &s = game.shown;
          const vec3 f = norm(v.at-v.eye), rt = norm(cross(f,v.up)), u = cross(rt,f);
          float x = 0, y = 0;
          auto bound = [&](vec3 p) {
            vec3 d = p-v.eye;
            float z = std::max(.01f,dot(d,f)*tanf(v.fov*.5f));
            x = std::max(x,fabsf(dot(d,rt))*h/w/z);
            y = std::max(y,fabsf(dot(d,u))/z);
          };
          for (vec3 p : s.sk.j) bound(p);
          if (s.flags & SNF_BOARD) bound(s.boardP);
          if (s.veh >= 0) {
            auto &car = s.veh_[s.veh];
            auto &q = VEH[car.kind];
            for (int j = 0; j < 8; j++)
              bound(car.p+qrot(car.q,{j&1 ? q.half.x : -q.half.x,q.cy+(j&2 ? q.half.y : -q.half.y),j&4 ? q.half.z : -q.half.z}));
          }
          fprintf(stderr,"angle: %.2f cam %d at %.2f, x %.2f y %.2f clear %d focus %.2f fov %.2f speed %.2f\n",t,r.angle,r.frame,x,y,::W.clear(v.eye,s.sk.j[J_CHEST]),v.focus,v.fov,r.speed);
        }
        was = r.on;
      }
      const bool camera = film.frame(v, t, put, hide);
      if (hears && mic && camera) {
        // Game::mix reads the last chase view, or the board camera's yaw.
        const vec3 eye = mcam.oldEye, at = mcam.oldAt;
        const float yaw = cam.yaw;
        mcam.oldEye = v.eye, mcam.oldAt = v.at;
        cam.yaw = atan2f(v.at.z - v.eye.z, v.at.x - v.eye.x);
        heard.hear(dt);
        mcam.oldEye = eye, mcam.oldAt = at, cam.yaw = yaw;
      } else if (hears) heard.hear(dt);
      if (strolls && !gShown.empty()) {
        vec3 mid{};
        for (auto &o : gShown) mid += o.n.p * (1.f / gShown.size());
        const vec3 f = yawDir(gShown[0].n.yaw);
        v = View();
        v.at = mid + vec3{0, .95f, 0}, v.eye = mid + f * strolls->n[2] + vec3{-f.z, 0, f.x} * strolls->n[1] + vec3{0, strolls->n[3], 0};
        if (strolls->n[4] > 0) v.at.y = mid.y + strolls->n[4];
        if (strolls->n[5] > 0) v.fov = strolls->n[5] * PI / 180;
      } else if (from) {
        const vec3 f = hero.veh >= 0 ? norm(flat(cars.v[hero.veh].fwd())) : yawDir(hero.yaw);
        v = View();
        v.at = hero.p + vec3{0, from->n[3] && from->what == "from" ? from->n[3] : .5f, 0}, v.eye = hero.p + f * from->n[0] + vec3{-f.z, 0, f.x} * from->n[1] + vec3{0, from->n[2], 0};
        if (from->what == "towcam") towCam(v, from->n);
        if (from->what == "golfeye") golfEye(v, from->n);
        if (from->what == "stand") v.at = hero.p + vec3{0, .9f, 0}, v.eye = {from->n[0], (gTown.on ? gTown.lift(from->n[0], from->n[1]) : 0) + from->n[2], from->n[1]}, v.fov = clampf(3.4f / std::max(3.f, len(v.eye - v.at)), .07f, .9f);
      }
      if (filmed) {
        static vec3 at, eye;
        static const Vehicle *who = nullptr;
        const vec3 f = norm(flat(filmed->fwd())), p = filmed->p, e = p - f * filmD + vec3{-f.z, 0, f.x} * filmR + vec3{0, filmH, 0};
        if (who != filmed || len(p - at) > 60) who = filmed, at = p, eye = e;
        at += (p + (filmD < 13 ? f * -3.f + vec3{0, 1, 0} : f * 5.f) - at) * .12f, eye += (e - eye) * .035f;
        if (const vec3 d = flat(eye - p); len(d) > 17) eye = p + d * (17 / len(d)) + vec3{0, eye.y - p.y, 0};
        v = View();
        v.at = at, v.eye = eye;
      }
      if (eye) {
        const float *n = eye->n, a = n[3] * PI / 180, p = n[4] * PI / 180;
        v = View();
        v.eye = {n[0], n[1] + (gTown.on ? gTown.lift(n[0], n[2]) : 0), n[2]};
        v.at = v.eye + vec3{cosf(a) * cosf(p), sinf(p), sinf(a) * cosf(p)} * 10.f;
        player.camEye = mcam.eye = cam.eye = v.eye, mcam.yaw = cam.yaw = a, hero.look = player.camLook = norm(v.at - v.eye);
      }
      if (aboard) {
        const auto &a = traffic.ag[with];
        const vec3 rt{-a.dir.z, 0, a.dir.x};
        v = View();
        if (aboard->n[0] > 100) v.eye = a.p + a.dir * 6.5f + rt * 3.f + vec3{0, 1.9f, 0}, v.at = a.p + vec3{0, .9f, 0};
        else v.eye = a.p + a.dir * .55f + vec3{0, 1.42f, 0}, v.at = v.eye + a.dir * 10.f - vec3{0, .35f, 0};
        player.camEye = mcam.eye = cam.eye = v.eye, hero.look = norm(v.at - v.eye), mcam.yaw = cam.yaw = atan2f(hero.look.z, hero.look.x);
        if (aboard->n[1] > 0 && i % each == 0) {
          fprintf(stderr, "tag %d own %.1f %s\n", i / each, a.v * 3.6f, VEH[a.kind].name);
          const vec3 f = hero.look, r = norm(cross(f, vec3{0, 1, 0})), u = cross(r, f);
          const float T = tanf(v.fov * .5f);
          for (auto &o : traffic.ag)
            if (const vec3 q = o.p + vec3{0, VEH[o.kind].cy * 2 + .5f, 0} - v.eye; o.on && &o != &a && dot(q, f) > 4 && dot(q, f) < 75)
              fprintf(stderr, "tag %d %.1f %.1f %.1f %.0f %d %d %s\n", i / each, w * (.5f + dot(q, r) / dot(q, f) / T * h / w * .5f), h * (.5f - dot(q, u) / dot(q, f) / T * .5f), o.v * 3.6f, dot(q, f), (int)(dot(o.dir, f) > .5f), W.clear(v.eye, o.p + vec3{0, 1, 0}), VEH[o.kind].name);
        }
      }
      if (platter) MallTray::carry(game.shown, player.look.scale, (int)clampf(platter->n[0], 1, 15));
      if (closeup) {
        const float *n = closeup->n;
        const int k = (int)n[0], j = (int)n[1];
        if (k >= -1 && k < (int)gShown.size() && j >= 0 && j < J_N) {
          const Shown *o = k < 0 ? nullptr : &gShown[k];
          const vec3 f = yawDir(o ? o->n.yaw : game.shown.heading);
          const Skel sk = !o ? game.shown.sk : o->action ? o->sample : personSkel(o->n, o->l, game.shown);
          v = View();
          v.at = sk.j[j] + vec3{0, n[6], 0};
          v.eye = v.at + f * n[2] + vec3{-f.z, 0, f.x} * n[3] + vec3{0, n[4], 0};
          if (n[5] > 0) v.fov = 2 * atan2f(.5f * n[5], len(v.eye - v.at));
          sim.glass = sim.scope = false;
        }
      }
      if (lens > 0) v.fov = lens;
      if (from || eye || camera) sim.glass = sim.scope = false;  // no mirror of the car he sits in
      if (hide) game.shown.flags = (game.shown.flags | SNF_HIDE) & ~SNF_BOARD;
      if (test) {
        bench.picture(v, w, h);
        continue;
      }
      if (snaps) {
        float left = 9;
        for (auto &c : cue)
          if (c.what == "snap" && c.a >= t - 1e-4f) left = std::min(left, c.a - t);
        if (left > 1) continue;  // a second for the eye to get used to the light
        const int skip = quick && left > 1 / 120.f ? 10 : 1;
        if (skip > 1 && i % skip) continue;
        picture(v, (quick ? 10 : 1) / 60.f, w, h, points, false, left < .04f);
        if (left < 1 / 120.f) save(snaps > 1 ? fmt("%s_%d.ppm", name.c_str(), shot++).c_str() : name.c_str(), w, h);
        continue;
      }
      if (paced) {
        const double t1 = now();
        R.prof = true;
        game.draw(v, 1 / 60.f, 0, w, h, std::min(1.f, sqrtf(4.2e6f / ((float)w * h))) * R.scale);  // as Window::place
        const double t2 = now();
        glFinish();
        const double t3 = now();
        took.push_back((float)(t3 - t0) * 1000);
        R.spend(R.stamps);
        if (beat) {
          pc.screen(120), pc.cost((float)(t2 - t0) * 1000, R.gpuMs), pc.tell(true);
          sum[0] += R.scale, sum[1] += pc.each == 1, sum[2] += R.gpuMs;
        }
        if (t3 - t0 > .02) fprintf(stderr, "slow t %.2f: %.1f ms = game %.1f, draw %.1f, card %.1f at %.0f %.0f v %.0f\n", t, took.back(), (t1 - t0) * 1000, (t2 - t1) * 1000, (t3 - t2) * 1000, hero.p.x, hero.p.z, len(hero.v));
        continue;
      }
      if (!draw || skipFrames || (i - firstFrame) % each || i < firstFrame - 60) continue;
      for (const Cue *c : marks) beacons.add(onLand({c->n[0], hero.p.y + 1, c->n[1]}), c->n[2], 0xffc030);
      film.expose(v, each / 60.f, w, h, points, i >= firstFrame);
      game.seen = v, devWatch.picture(w * K, h * K);
      if (i < firstFrame) continue;
      if (!mp4) save(fmt("%s%04d.ppm", name.c_str(), shot++).c_str(), w, h);
      else if (o) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, w * K, h * K, GL_RGB, GL_UNSIGNED_BYTE, px.data());
        fwrite(px.data(), 1, px.size(), o);
      }
    }
    if (test) {
      bench.stop(name, w, h);
      for (auto &c : cue)
        if (c.what == "bench" && c.n[1] > 0 && getenv("GRIDLOCK_SAVES")) save((std::string(getenv("GRIDLOCK_SAVES")) + "/" + name + ".ppm").c_str(), w, h);
    }
    if (timedLights) gSignals = signalStart;
    clean = wasClean;
    recordedWalk.on = hadMotion;
    R.skin.on = hadSkin;
    if (mp4 && o) pclose(o);
    heard.done();
    if (film.rolling) snd.music = music, snd.station = station, Ears::loudShare = share;
    if (!took.empty()) {
      if (beat) fprintf(stderr, "smooth: every beat %.0f%% of the time, sharpness %.2f, now %.2f, card %.1f ms, lite %d\n", sum[1] * 100 / took.size(), sum[0] / took.size(), R.scale, sum[2] / took.size(), R.lite);
      std::sort(took.begin(), took.end());
      auto q = [&](float k) { return took[std::min(took.size() - 1, (size_t)(took.size() * k))]; };
      fprintf(stderr, "pace: half under %.1f ms, 95%% under %.1f, 99%% under %.1f, worst %.1f\n", q(.5f), q(.95f), q(.99f), took.back());
      std::vector<std::pair<double, std::string>> by;
      for (auto &c : R.spent) by.push_back({c.second.first / took.size(), c.first});
      std::sort(by.rbegin(), by.rend());
      for (auto &c : by) fprintf(stderr, "  %6.2f ms  %s\n", c.first, c.second.c_str());
      fprintf(stderr, "  thousand triangles: solid %.0f, ground %.0f, walls %.0f, rich %.0f, leaves %.0f\n", R.tris[FM_BASE] / took.size() / 1e3, R.tris[FM_GROUND] / took.size() / 1e3, R.tris[FM_WALL] / took.size() / 1e3, R.tris[FM_RICH] / took.size() / 1e3, R.tris[FM_CUT] / took.size() / 1e3);
      for (double &q : R.tris) q = 0;
      R.spent.clear(), R.prof = false;
    }
    game.in = Input();
  }
  // Runs the line if it is one of ours.
  static uint32_t print(const Look &l) {  // a number that is the same only for two who look the same
    uint32_t h = 2166136261u;
    for (float v : {l.skin.x, l.skin.y, l.top.x, l.top.y, l.top2.x, l.pants.x, l.pants.y, l.shoe.x, l.hair.x, l.hair.y, l.hat.x, l.scale, l.bulk, l.belly, l.age, l.baggy, (float)l.hatT, (float)l.topT, (float)l.hairT, (float)l.beard,
                    (float)l.shoeT, (float)l.fem, (float)l.skirt, (float)l.longS, (float)l.wear, (float)l.glasses, (float)l.face, (float)l.eyes, (float)l.makeup, (float)l.freckles, (float)l.seed})
      h = (h ^ (uint32_t)(int)lroundf(v * 1000)) * 16777619u;
    const auto *v=reinterpret_cast<const uint8_t *>(&l.sculpt);
    for (size_t i=0;i<sizeof(Sculpt);i++) if (v[i]) h=(h^(256*i+v[i]))*16777619u;
    return h;
  }
  static void personCheck() {
    // Keep a released row here so a new field cannot quietly reset an old character.
    const std::string old="[1,1,1,6,3,2,4,5,7,0,2,1,9,12,4,7,2,1,0,12,6,2,1,1,93]";
    const int limits[]={1,1,1,8,6,4,9,14,13,3,5,8,17,17,4,17,2,17,5,17,7,3,3,1,99};
    int bad=0;
    for (int j=0;j<25;j++) bad+=Person::most(j)!=limits[j];
    std::string line=old.substr(1,old.size()-2);
    std::replace(line.begin(),line.end(),',',' ');
    SaveData saved;
    bad+=!Saves::parse("person "+line+"\ncash 40\nhair 0\nend\n",saved);
    const Person was=Person::read(Js::read(old));
    bad+=!was.made() || was.text()!=saved.person.text() || was.text().compare(0,old.size()-1,old,0,old.size()-1);
    bad+=Person::read(Js::read("[1,1,1]")).made();
    const std::string prefix=old.substr(0,old.size()-1);
    for (const char *tail : {",33]",",0,-1]",",1,9]",",0,0.5]",",0,null]",",true]",",0,false]"})
      bad+=Person::read(Js::read(prefix+tail)).made();
    if (bad) fprintf(stderr,"personcheck: %d errors in released or malformed rows\n",bad);
    const Look legacy=dressed(was,0,0,0);
    bad+=print(legacy)!=0xf78e188bu;
    {
      const int outfit=shopping.outfit, cut=shopping.hair, season=shopping.season;
      const Person me=shopping.me;
      const Look worn=player.look, heroWas=heroLook;
      for (int barber : {0, 41}) {
        shopping.me=Person();
        shopping.dress(barber ? 8 : 0,barber);
        const uint32_t start=print(player.look);
        PersonPage page;
        page.open();
        bad+=shopping.me.v[Person::GREY]!=(barber!=0);
        const Person before=shopping.me;
        page.change(PersonPage::SURPRISE,0);
        bad+=!shopping.me.made() || shopping.hair || shopping.outfit;
        page.change(PersonPage::UNDO,0);
        bad+=shopping.me.text()!=before.text() || shopping.hair!=barber || shopping.outfit!=(barber ? 8 : 0) || print(player.look)!=start;
        page.change(Person::AGE,4);
        bad+=!barber && player.look.hair.x<.4f;
      }
      shopping.me=me, shopping.outfit=outfit, shopping.hair=cut, shopping.season=season;
      player.look=worn, heroLook=heroWas;
    }
    for (int seed=0;seed<32;seed++) {
      Look campus=legacy;
      campus.seed=seed, campus.part=PART_CAMPUS, campus.bag=0;
      for (float t : {-3.f,9.f,22.f}) bad+=outside(campus,t).bag!=0;
    }
    if (bodyKit.on) for (int fem : {0,1}) for (int top : {4,5,6,7,10,14}) {
      Person p=was;
      p.v[Person::FEM]=fem, p.v[Person::TOP2]=9;
      p.top(top), p.legs(4);
      Look l=dressed(p,0,0,0);
      if (top==10 || top==6) bad+=len(legColour(l)-l.skin)>.001f || len(l.trim-rgb(Person::cloths()[9]))>.001f;
      l.wear|=WR_VEST;
      Figure layers;
      Figures::dress(l,layers);
      const char *cut=top==5 ? "coat" : top==6 ? "suit" : top==7 ? "puffer" : top==10 ? "shirt" : "parka";
      const std::string wanted=std::string(fem ? "f_" : "m_")+cut;
      bool found=false;
      for (const auto &w : layers.wear) {
        const std::string &name=bodyKit.part[w.part].name;
        if (name==wanted && w.a==7) found=true;
        bad+=name=="tie" || name=="turn";
      }
      bad+=!found;
    }
    if (bad) fprintf(stderr,"personcheck: %d errors through undo, hair, seating and vests\n",bad);
    for (int i=0;i<Sculpt::N;i++) {
      Person changed=was;
      changed.v[Person::SCULPT+i]=4;
      bad+=Figures::keyOf(dressed(changed,0,0,0))==Figures::keyOf(legacy);
    }
    Rng r(98233);
    for (int i=0;i<128;i++) {
      SaveData src, back;
      Person &p=src.person;
      if (i) p.surprise(r);
      else p=was;
      if (i>0 && i<=Person::count(Person::HAIR)) {
        const int shoes=i%Person::count(Person::SHOE);
        p.shoes(shoes);
        bad+=p.choice(Person::SHOE)!=shoes || p.v[Person::SHOE]>2;
        bad+=p.own().sculpt.footwear!=p.v[Person::FOOTWEAR];
        const int glasses=i%Person::count(Person::GLASSES);
        p.frames(glasses);
        bad+=p.choice(Person::GLASSES)!=glasses || p.v[Person::GLASSES]>5;
        bad+=dressed(p,0,0,0).glasses!=(glasses<6 ? glasses : glasses+1);
        p.beard(i%Person::count(Person::BEARD));
        bad+=p.beard()!=i%Person::count(Person::BEARD) || p.v[Person::BEARD]!=shortBeard(p.beard());
        p.style(Person::cutNumber(i-1)), p.tint(i%Person::count(Person::HAIRC)), p.hat(i%Person::count(Person::HAT));
        bad+=p.choice(Person::HAIR)!=i-1 || p.tint()!=i%Person::count(Person::HAIRC) || p.hat()!=i%Person::count(Person::HAT);
      }
      if (i==127) for (int k=Person::EARRINGS;k<Person::N;k++) p.v[k]=Person::most(k);
      const std::string data=p.text();
      size_t end=1;
      for (int j=0;j<25;j++) end=data.find(',',end)+1;
      const Person released=Person::read(Js::read(data.substr(0,end-1)+"]"));
      bad+=!released.made();
      for (int j=0;j<25;j++) bad+=p.v[j]!=released.v[j];
      for (int j=25;j<Person::N;j++) bad+=released.v[j]!=0;
      bad+=!Saves::parse(Saves::text(src),back) || back.person.text()!=data;
      bad+=Person::read(Js::read(data.substr(0,data.size()-1)+",12]")).text()!=data;
      const int outfit=i%5 ? 0 : 8, hair=i%4 ? 0 : 3;
      Net::Guest g;
      Net::dress(g,Js::read(fmt("{\"outfit\":%d,\"hair\":%d,\"karma\":0,\"person\":",outfit,hair)+(i ? data : old)+"}"));
      Look l=dressed(p,outfit,hair,0);
      l.hero=false;
      bad+=Figures::keyOf(l)!=Figures::keyOf(g.look) || l.glasses!=g.look.glasses || print(l)!=print(g.look);
      const Sculpt &a=l.sculpt;
      bad+=a.leftInk!=p.v[Person::LEFTINK] || a.rightInk!=p.v[Person::RIGHTINK] ||
           a.footwear!=(outfit ? 0 : p.v[Person::FOOTWEAR]);
      bad+=a.earrings!=p.v[Person::EARRINGS] || a.earSide!=p.v[Person::EARSIDE] || a.nose!=p.v[Person::PIERCING] ||
           a.metal!=p.v[Person::METAL] || a.watch!=p.v[Person::WATCH] || a.bracelet!=p.v[Person::BRACELET] || a.wrist!=p.v[Person::WRIST];
    }
    auto source=std::make_unique<ClipTape>(), copy=std::make_unique<ClipTape>();
    source->stamp=ClipTape::self();
    Person next;
    next.surprise(r);
    next.v[Person::EARRINGS]=5, next.v[Person::WATCH]=3;
    next.v[Person::LEFTINK]=2, next.v[Person::RIGHTINK]=3, next.shoes(4);
    source->me=dressed(next,0,0,0);
    source->faces[31]=source->me;
    source->look.push_back({1,legacy});
    TapeOut out;
    source->each(out);
    TapeIn input{out.o.data(),out.o.data()+out.o.size()};
    copy->each(input);
    bad+=!input.ok || input.p!=input.end || Figures::keyOf(copy->me)!=Figures::keyOf(source->me) ||
         copy->look.size()!=1 || Figures::keyOf(copy->look[0].second)!=Figures::keyOf(source->look[0].second);
    bad+=Figures::keyOf(copy->faces[31])!=Figures::keyOf(source->me);
    bad+=print(copy->me)!=print(source->me) || print(copy->faces[31])!=print(source->me);
    const size_t base=out.o.size()-sizeof(size_t)-66*sizeof(Sculpt);
    for (const size_t oldSize : {offsetof(Sculpt,earrings),offsetof(Sculpt,leftInk)}) {
      TapeOut prefixOnly;
      prefixOnly.raw(out.o.data(),base);
      prefixOnly.count(oldSize,1);
      for (size_t i=0;i<66;i++)
        prefixOnly.raw(out.o.data()+base+sizeof(size_t)+i*sizeof(Sculpt),oldSize);
      TapeIn shortTail{prefixOnly.o.data(),prefixOnly.o.data()+prefixOnly.o.size()};
      copy->each(shortTail);
      Look expected=source->me;
      expected.sculpt={};
      memcpy(&expected.sculpt,&source->me.sculpt,oldSize);
      bad+=!shortTail.ok || shortTail.p!=shortTail.end || print(copy->me)!=print(expected) ||
           Figures::keyOf(copy->faces[31])!=Figures::keyOf(expected);
    }
    TapeIn earlier{out.o.data(),out.o.data()+base};
    copy->each(earlier);
    bad+=!earlier.ok || earlier.p!=earlier.end || copy->look.size()!=1 || print(copy->look[0].second)!=print(legacy);
    for (uint8_t x:copy->me.sculpt.v) bad+=x!=0;
    bad+=copy->me.sculpt.brows!=0;
    for (int level=0;level<2;level++) {
      Mesh mesh;
      MB b(&mesh);
      Look look=legacy;
      look.sculpt.earrings=7, look.sculpt.nose=6, look.sculpt.watch=3, look.sculpt.bracelet=2;
      const Skel rest=BodyKit::stand(look.fem);
      Figures::wristwear(b,rest,look,level==0);
      const size_t wrist=mesh.i.size()/3;
      Figures::piercings(b,mat4(),look,Figure::Level{},level==0);
      fprintf(stderr,"jewellery level %d: wrist %zu piercing %zu triangles\n",level,wrist,mesh.i.size()/3-wrist);
      for (auto index:mesh.i) bad+=index>=mesh.v.size();
      for (const auto &v:mesh.v) bad+=!std::isfinite(len(v.p)) || !std::isfinite(len(v.n));
    }
    TapeIn partial{out.o.data(),out.o.data()+out.o.size()-1};
    copy->each(partial);
    bad+=partial.ok;
    fprintf(stderr,"personcheck: %d failures, %d values, Look %zu Snap %zu tape %zu bytes, old %08x\n",
            bad,Person::N,sizeof(Look),sizeof(Snap),out.o.size(),print(source->look[0].second));
  }
  static Look worn(int top, int legs, int build, int tall, int fem) {
    Person p;
    p.v[Person::FORM] = p.v[Person::OWN] = 1;
    p.v[Person::TOP] = top, p.v[Person::LEGS] = legs, p.v[Person::BUILD] = build, p.v[Person::TALL] = tall, p.v[Person::FEM] = fem;
    p.v[Person::TOPC] = 4, p.v[Person::TOP2] = 9, p.v[Person::LEGSC] = 8;
    Look l = p.own();
    p.body(l);
    return l;
  }
  // What it costs to draw people: corners, triangles and time for one of them, by level of detail, over 400 of the wardrobe, half of them walking.
  static void weigh() {
    static const int S[] = {Env::SUMMER, Env::WINTER};
    const int was = gEnv.season;
    for (int e : S) {
      gEnv.season = (decltype(gEnv.season))e;
      std::vector<Look> l;
      std::vector<Skel> k;
      for (int i = 0; i < 400; i++) {
        Rng r(1000 + i);
        l.push_back(outside(randomLook(r)));
        k.push_back(walkSkel(hero.p, 0, i * 1.37f, i & 1 ? 1.4f : 0, 0, 0, false, l[i], i));
      }
      for (int lod = 0; lod < 4; lod++) {
        Mesh m;
        MB b(&m);
        size_t v = 0, t = 0;
        double best = 1e9;
        for (int n = 0; n < 9; n++) {
          v = t = 0;
          const double t0 = now();
          for (int i = 0; i < 400; i++) {
            m.clear();
            if (lod < 3) drawPerson(b, k[i], l[i], lod);
            else drawFar(b, k[i], l[i]);
            v += m.v.size(), t += m.i.size() / 3;
          }
          best = std::min(best, now() - t0);
        }
        fprintf(stderr, "weigh %s level %d: %.0f corners %.0f triangles %.1f us\n", e == Env::WINTER ? "winter" : "summer", lod, v / 400., t / 400., best / 400 * 1e6);
      }
      double best = 1e9;
      for (int n = 0; n < 9; n++) {
        const double t0 = now();
        for (int i = 0; i < 400; i++) k[i] = walkSkel(hero.p, 0, i * 1.37f, i & 1 ? 1.4f : 0, 0, 0, false, l[i], i);
        best = std::min(best, now() - t0);
      }
      fprintf(stderr, "weigh poses %.2f us\n", best / 400 * 1e6);
      for (int fine : {0, 1}) {
        best = 1e9;
        for (int n = 0; n < 9; n++) {
          NpcS o;
          double t = 0;
          for (int i = 0; i < 400; i++) {
            o.p = hero.p + yawDir(i * .7f) * (i * .02f), o.p.y = W.ground(o.p.x, o.p.z, hero.p.y + .5f).y;
            Skel a = walkSkel(o.p, 0, i * 1.37f, 1.4f, 0, 0, false, l[i], i);
            const double t0 = now();
            footing(a, o, l[i], fine);
            t += now() - t0;
          }
          best = std::min(best, t);
        }
        fprintf(stderr, "weigh feet on the ground, %s: %.2f us\n", fine ? "near" : "farther", best / 400 * 1e6);
      }
    }
    gEnv.season = (decltype(gEnv.season))was;
  }
  // Every top over everything for the legs, every build and height, standing, walking and running: where what is under the top shows through it, and where an edge has a spike.
  static void fit() {
    static const char *N[] = {"shirt", "sleeves", "hoodie", "open", "jacket", "coat", "suit", "winter", "track"}, *G[] = {"straight", "baggy", "slim", "shorts", "skirt"};
    struct Sum { int n = 0, of = 0; float deep = 0, kink = 0; char at[80] = "", kat[80] = ""; };
    Sum all[2];
    for (int top = 0; top < 9; top++)
      for (int legs = 0; legs < 5; legs++) {
        Sum by[2];
        for (int c = 0; c < 7 * 3 * 2; c++)
          for (int q = 0; q < 3; q++)  // the player, near, middle
            for (int pose = 0; pose < 16; pose++) {
              Look l = worn(top, legs, c % 7, c / 7 % 3 * 4, c / 21);
              l.hero = q == 0, l.stripes = false, l.wear &= WR_SHORTS;
              l.top = l.top2 = {.6f, 0, 0}, l.pants = {0, 0, .6f}, l.skin = l.trim = {0, .6f, 0};
              const vec3 o = hero.p;
              Skel s = walkSkel(o, 0, pose * TAU / 8, pose < 2 ? 0 : pose < 8 ? 1.4f : 4.5f, 0, 0, false, l, pose);
              for (int h : {(int)J_SHR, (int)J_SHL}) {  // arms out of the way
                const vec3 out = norm(s.j[h] - s.j[h == J_SHR ? J_SHL : J_SHR]);
                s.j[h + 1] = s.j[h] + out * .3f, s.j[h + 2] = s.j[h] + out * .6f;
              }
              Mesh m;
              MB b(&m);
              drawPerson(b, s, l, q == 2);
              const vec3 pv = s.j[J_PELVIS], kn = (s.j[J_KNL] + s.j[J_KNR]) * .5f, up = norm(s.j[J_CHEST] - pv);
              const auto kind = [&](uint32_t v) { const uint8_t *c = m.v[v].c; return c[0] && !c[1] && !c[2] ? 0 : c[2] && !c[0] && !c[1] ? 1 : c[1] && !c[0] && !c[2] ? 2 : 3; };
              const auto lid = [&](size_t i) { return !dot(m.v[m.i[i + 1]].uv, m.v[m.i[i + 1]].uv) && !dot(m.v[m.i[i + 2]].uv, m.v[m.i[i + 2]].uv); };  // the dark end of a tube, inside it
              const auto mid = [&](float y) { return y > pv.y ? pv + up * ((y - pv.y) / up.y) : lerp(pv, kn, std::min(1.f, (pv.y - y) / std::max(.05f, pv.y - kn.y))); };
              uint32_t top_ = 0;  // the top is drawn after all that is under it, some of which a coat gives its colour
              for (uint32_t i = 0; i < m.v.size(); i++)
                if (kind(i) == 1) top_ = i;
              std::vector<uint32_t> bin[64];
              for (size_t i = 0; i < m.i.size(); i += 3) {
                if (kind(m.i[i]) || lid(i) || m.i[i] < top_) continue;
                float a0 = 0, lo = 0, hi = 0;
                for (int e = 0; e < 3; e++) {
                  const vec3 p = m.v[m.i[i + e]].p, d = p - mid(p.y);
                  const float a = atan2f(d.z, d.x);
                  if (!e) a0 = a;
                  else lo = std::min(lo, wrapPi(a - a0)), hi = std::max(hi, wrapPi(a - a0));
                }
                if (m.v[m.i[i]].p.y > pv.y + .2f) continue;
                for (int k = (int)floorf((a0 + lo + 2 * TAU) / TAU * 64) - 1; k <= (int)floorf((a0 + hi + 2 * TAU) / TAU * 64) + 1; k++) bin[k & 63].push_back((uint32_t)i);
              }
              float deep = 0, kink = 0;
              const float low = kn.y;
              for (size_t i = 0; i < m.i.size(); i += 3) {
                if (kind(m.i[i]) != 1 || lid(i)) continue;
                const vec3 a = m.v[m.i[i]].p, e = m.v[m.i[i + 1]].p, f = m.v[m.i[i + 2]].p;
                for (vec3 p : {a, (a + e + f) * (1 / 3.f), (a + e) * .5f, (e + f) * .5f, (a + f) * .5f}) {
                  if (p.y > pv.y + .15f || p.y < low) continue;
                  const vec3 o_ = mid(p.y), d = flat(p - o_);
                  const float t = len(d);
                  if (t < .02f) continue;
                  float far_ = 0;
                  for (uint32_t k : bin[(int)floorf((atan2f(d.z, d.x) + 2 * TAU) / TAU * 64) & 63]) {
                    const vec3 A = m.v[m.i[k]].p, B = m.v[m.i[k + 1]].p - A, C = m.v[m.i[k + 2]].p - A, D = d * (1 / t), P = cross(D, C), T_ = o_ - A, Q_ = cross(T_, B);
                    const float det = dot(B, P);
                    if (fabsf(det) < 1e-10f) continue;
                    const float u = dot(T_, P) / det, v = dot(D, Q_) / det;
                    if (u >= 0 && v >= 0 && u + v <= 1) far_ = std::max(far_, dot(C, Q_) / det);
                  }
                  if (far_ > 0) deep = std::max(deep, t - far_);
                }
              }
              for (size_t k = 1; k + 1 < m.v.size(); k++)
                if (const Vtx &a = m.v[k - 1], &p = m.v[k], &e = m.v[k + 1]; p.p.y < pv.y + .1f && p.p.y > low && kind((uint32_t)k) < 2 && kind((uint32_t)k - 1) == kind((uint32_t)k) && kind((uint32_t)k + 1) == kind((uint32_t)k) && a.uv.y == p.uv.y && e.uv.y == p.uv.y && p.uv.y >= 0 && a.uv.x < p.uv.x && p.uv.x < e.uv.x)
                  kink = std::max(kink, len(p.p - (a.p + e.p) * .5f) / std::max(.02f, len(e.p - a.p)));
              Sum &z = by[pose >= 8];
              z.of++, z.n += deep > .0015f;
              char at[80];
              snprintf(at, sizeof at, "%s build %d tall %d pose %d %s", c / 21 ? "woman" : "man", c % 7, c / 7 % 3 * 4, pose, q ? q == 1 ? "near" : "middle" : "player");
              if (deep > z.deep) z.deep = deep, strcpy(z.at, at);
              if (kink > z.kink) z.kink = kink, strcpy(z.kat, at);
            }
        for (int k = 0; k < 2; k++) {
          const Sum &z = by[k];
          fprintf(stderr, "fit %-7s %-8s %-4s %4d of %4d show through, worst %4.1f mm (%s), spike %.2f (%s)\n", N[top], G[legs], k ? "run" : "walk", z.n, z.of, z.deep * 1000, z.at, z.kink, z.kat);
          all[k].n += z.n, all[k].of += z.of, all[k].deep = std::max(all[k].deep, z.deep), all[k].kink = std::max(all[k].kink, z.kink);
        }
      }
    for (int k = 0; k < 2; k++) fprintf(stderr, "fit all %d: %d of %d, worst %.1f mm, spike %.2f\n", k, all[k].n, all[k].of, all[k].deep * 1000, all[k].kink);
  }
  // Twelve grown-ups of London, always the same: cast from n x z yaw step pose turn winter   (n of them from the from-th on; pose as in folk; winter 1: dressed for it)
  static Look cast(int k, bool cold) {
    struct P { int fem; float age; unsigned skin, hair; int hairT, face, eyes, beard; float scale, bulk, belly; int topT, shirt, longS, pat; unsigned top, pants; int legT, skirt, shorts, shoeT; unsigned shoe; int glasses; int coat; unsigned coatC; int hat; unsigned hatC; };
    static const P C[12] = {
        {0, .12f, 0xd6ad98, 0x35271c, 6, 9, 2, 3, 1.03f, .97f, 0, 0, 0, 0, 0, 0x3f5a70, 0x2a3348, 1, 0, 0, 0, 0xc8c4ba, 0, 5, 0x23262e, 1, 0x7a2f2a},
        {1, .10f, 0xddb9a6, 0x66523c, 1, 12, 2, 0, .95f, .94f, 0, 0, 0, 0, 4, 0xb9b6ae, 0x33415c, 1, 0, 0, 0, 0xe0dcd2, 0, 3, 0x8f7a5c, 1, 0xb8b2a6},
        {0, .45f, 0x8f6343, 0x14100e, 11, 15, 0, 2, 1.0f, 1.06f, .35f, 0, 1, 1, 2, 0x8fa4bc, 0x3a3d44, 2, 0, 0, 1, 0x2a1c14, 1, 3, 0x2b2d33, 0, 0},
        {1, .40f, 0x583a2a, 0x14100e, 13, 34, 0, 0, .96f, 1.04f, .20f, 0, 0, 0, 0, 0xa8762c, 0x23262e, 1, 0, 0, 0, 0xc8c4ba, 0, 5, 0x4c2a2e, 1, 0x23262e},
        {0, .95f, 0xd9b29e, 0xb4b0a8, 8, 20, 2, 0, .98f, 1.03f, .55f, 0, 1, 1, 5, 0x6a3a34, 0x8f8778, 0, 0, 0, 1, 0x4a3020, 1, 3, 0x4a4438, 2, 0x3f4638},
        {1, .90f, 0xd2a68e, 0xa8a49c, 5, 22, 3, 0, .92f, 1.02f, .30f, 0, 1, 1, 0, 0x7a6a80, 0x4a4d55, 0, 0, 0, 1, 0x2a2b30, 2, 5, 0x5a4a66, 0, 0},
        {0, .20f, 0xd2ab88, 0x14100e, 12, 11, 0, 0, .99f, .92f, 0, 1, 0, 1, 0, 0x74777c, 0x1c1d21, 1, 0, 0, 0, 0x2a2b30, 0, 5, 0x3f4638, 0, 0},
        {1, .22f, 0xcda98a, 0x17120f, 4, 13, 0, 0, .93f, .92f, 0, 0, 1, 1, 0, 0xc4c8cc, 0x1c1d21, 2, 1, 0, 1, 0x1a1718, 1, 3, 0x2a3348, 0, 0},
        {0, .30f, 0x432c20, 0x14100e, 3, 36, 0, 1, 1.05f, 1.05f, 0, 0, 0, 1, 8, 0x4c5648, 0x2a3348, 1, 0, 0, 2, 0x4a3020, 0, 5, 0x1c1d21, 1, 0x1c1d21},
        {1, .30f, 0xb98c6e, 0x1e1510, 14, 18, 0, 0, .95f, .98f, 0, 0, 0, 1, 0, 0x5a2430, 0x5c5546, 0, 0, 0, 0, 0x6a6c70, 0, 3, 0x6a5a48, 0, 0},
        {0, .55f, 0xcda08a, 0x4c2e20, 0, 25, 1, 3, 1.01f, 1.20f, .95f, 0, 0, 0, 0, 0x4a5a4c, 0x566274, 1, 0, 1, 0, 0x8c8478, 0, 5, 0x33415c, 2, 0x24344e},
        {1, .65f, 0xc4987c, 0x5e5a55, 9, 27, 1, 0, .94f, 1.12f, .55f, 0, 0, 0, 0, 0x37566a, 0x3a3d44, 1, 0, 0, 0, 0x7a7c80, 0, 5, 0x6a2a34, 1, 0xa89c8c}};
    const P &p = C[k % 12];
    Look l;
    l.fem = p.fem, l.age = p.age, l.skin = rgb(p.skin), l.hair = rgb(p.hair), l.hairT = p.hairT, l.face = p.face, l.eyes = p.eyes, l.beard = p.beard, l.scale = p.scale, l.bulk = p.bulk, l.belly = p.belly;
    l.topT = p.topT, l.shirt = p.shirt, l.longS = p.longS, l.pat = p.pat, l.top = l.top2 = rgb(p.top), l.pants = rgb(p.pants), l.legT = p.legT, l.skirt = p.skirt, l.shoeT = p.shoeT, l.shoe = rgb(p.shoe), l.glasses = p.glasses;
    l.town = 17 + k * 19, l.seed = 11 + k * 7, l.makeup = p.fem ? k % 3 : 0, l.trim = l.skin;
    if (p.shorts && !cold) l.wear |= WR_SHORTS;
    if (p.skirt) l.trim = cold ? rgb(0x1c1d21) : l.skin;
    if (cold) {
      l.topT = p.coat, l.shirt = false, l.pat = 0, l.top = rgb(p.coatC), l.shoeT = 2, l.shoe = rgb(k & 1 ? 0x2a2320 : 0x4a3626), l.hatT = p.hat, l.hat = rgb(p.hatC);
      if (k % 3 == 0) l.wear |= WR_SCARF, l.top2 = rgb(k % 2 ? 0x7a2f3a : 0x8a8f96);
      if (k % 4 == 1) l.wear |= WR_GLOVES, l.glove = rgb(0x1c1d21);
    }
    return l;
  }
  static bool folk(const char *l) {
    if (int legs, build, tall, fem, walk; true) {
      float x, z, yaw, step, turn;
      if (sscanf(l, "wear %d %d %d %d %f %f %f %f %d %f", &legs, &build, &tall, &fem, &x, &z, &yaw, &step, &walk, &turn) == 10) {  // nine side by side, one in each top
        ::W.stream({x, 0, z}, {0, 0, 0}, true);
        gShown.clear();
        yaw *= PI / 180;
        for (int i = 0; i < 9; i++) {
          Shown o;
          o.l = worn(i, legs, build, tall, fem);
          o.n.p = vec3{x, 0, z} + cross(yawDir(yaw), vec3{0, 1, 0}) * ((i - 4) * step);
          o.n.p.y = ::W.ground(o.n.p.x, o.n.p.z, gTown.on ? gTown.lift(o.n.p.x, o.n.p.z) + .5f : 1).y;
          o.n.yaw = yaw + turn * PI / 180, o.n.phase = i * .7f, o.n.speed = walk == 2 ? 4.5f : walk * 1.4f, o.n.id = (int16_t)(i * 5 + 3), o.n.pose = walk == 2 ? PK_RUN : PK_NONE;
          gShown.push_back(o);
        }
        return true;
      }
    }
    if (int who, from, n, pose; true) {
      float x, z, yaw, step, turn;
      if (sscanf(l, "duty %d %d %d %f %f %f %f %d %f", &who, &from, &n, &x, &z, &yaw, &step, &pose, &turn) == 9) {  // at work: who 0 soldiers, 1 police, 2 firefighters, 3 people of the stories, 4 roles, 5 suits and ties, 6 campus, 7 market, 8 office, 9 park
        ::W.stream({x, 0, z}, {0, 0, 0}, true);
        gShown.clear();
        yaw *= PI / 180;
        for (int i = 0; i < n; i++) {
          Shown o;
          Rng r((uint32_t)(from + i) * 7919 + 5);
          const auto &a = tale::all();
          int k = from + i, s = 0;
          while (s < (int)a.size() && k >= (int)a[s]->who.size()) k -= (int)a[s++]->who.size();
          o.l = who == 0 ? Army::soldier(r) : who == 1 ? roleLook(RL_COP, r) : who == 2 ? Fires::gear_(citizenLook(r)) : who == 3 && s < (int)a.size() ? storyLook(C_STORY + s * 16 + k) : who == 4 ? roleLook(1 + (from + i) % (RL_N - 1), r) : citizenLook(r);
          if (who>=6 && who<=9) {
            townsman(o.l);
            townFace(o.l);
            if (who==6) o.l.age=r.r(.08f,.35f);
            if (who==9) o.l.age=r.r(.72f,1), o.l.hair=rgb(r.chance(.5f) ? 0x797670 : 0xaba59c);
            o.l.part=PART_CAMPUS+who-6;
            o.l=outside(o.l);
          }
          if (who == 5) {
            do o.l = citizenLook(r); while (o.l.fem);
            o.l.skirt = o.l.stripes = o.l.open = false, o.l.wear = WR_TIE, o.l.trim = rgb(i & 1 ? 0x7c1a24 : 0x1f2a40), o.l.legT = 2, o.l.hatT = 0, o.l.shoeT = 1, o.l.topT = i % 3 == 2 ? 4 : 0, o.l.shirt = true;
          }
          if (who == 3) fprintf(stderr, "duty %d: %s\n", from + i, storyName(C_STORY + s * 16 + k));
          o.n.p = vec3{x, 0, z} + cross(yawDir(yaw), vec3{0, 1, 0}) * ((i - (n - 1) * .5f) * step);
          o.n.p.y = ::W.ground(o.n.p.x, o.n.p.z, gTown.on ? gTown.lift(o.n.p.x, o.n.p.z) + .5f : 1).y + (pose == 2 ? .46f : 0);
          o.n.yaw = yaw + turn * PI / 180, o.n.phase = i * 1.37f, o.n.speed = pose == 1 ? 1.4f : pose == 3 ? 4.5f : 0, o.n.id = (int16_t)(from + i + 40), o.n.a = pose == 2 ? 1 : .5f;
          o.n.pose = pose == 2 ? PK_SIT : pose == 3 ? PK_RUN : pose == 4 ? PK_COWER : pose == 5 ? PK_HANDSUP : pose == 6 ? PK_FALLEN : PK_NONE;
          gShown.push_back(o);
        }
        return true;
      }
    }
    if (int from, n, pose, cold; true) {
      float x, z, yaw, step, turn;
      if (sscanf(l, "cast %d %d %f %f %f %f %d %f %d", &from, &n, &x, &z, &yaw, &step, &pose, &turn, &cold) == 9) {
        ::W.stream({x, 0, z}, {0, 0, 0}, true);
        gShown.clear();
        yaw *= PI / 180;
        static const float A[] = {0, .55f, -1, .2f, -.6f, 1};
        for (int i = 0; i < n; i++) {
          Shown o;
          o.l = cast(from + i, cold);
          o.n.p = vec3{x, 0, z} + cross(yawDir(yaw), vec3{0, 1, 0}) * ((i - (n - 1) * .5f) * step);
          o.n.p.y = ::W.ground(o.n.p.x, o.n.p.z, gTown.on ? gTown.lift(o.n.p.x, o.n.p.z) + .5f : 1).y;
          o.n.yaw = yaw + A[i % 6] * turn * PI / 180, o.n.phase = i * 1.37f, o.n.speed = pose == 1 ? 1.4f : 0, o.n.id = (int16_t)(from + i + 40), o.n.pose = pose == 4 ? PK_COWER : PK_NONE, o.n.a = .5f;
          gShown.push_back(o);
        }
        return true;
      }
    }
    int seed, n, pose, hat = -1, hold = 0, kit = 0, sex = -1;
    float x, z, yaw, step, turn, react = 0, cheer = 0, far_ = 1;
    if (sscanf(l, "folk %d %d %f %f %f %f %d %f %d %d %d %d %f %f %f", &seed, &n, &x, &z, &yaw, &step, &pose, &turn, &hat, &hold, &kit, &sex, &react, &cheer, &far_) < 8) return false;
    ::W.stream({x, 0, z}, {0, 0, 0}, true);
    gShown.clear();
    yaw *= PI / 180;
    static const float A[] = {0, .55f, -1, .2f, -.6f, 1};
    for (int i = 0; i < n; i++) {
      Shown o;
      do {
        Rng r(seed++);
        o.l = randomLook(r);
      } while (sex >= 0 && o.l.fem != (sex > 0));
      if (hat >= 0) o.l.hatT = hat;
      o.l = outside(o.l);
      const vec3 d = (step < 0 ? yawDir(yaw) : cross(yawDir(yaw), vec3{0, 1, 0})) * ((i - (n - 1) * .5f) * step);
      o.n.p = vec3{x, 0, z} + d;
      o.n.p.y = ::W.ground(o.n.p.x, o.n.p.z, gTown.on ? gTown.lift(o.n.p.x, o.n.p.z) + .5f : 1).y + (pose == 2 ? .46f : 0);
      o.n.yaw = yaw + A[i % 6] * turn * PI / 180;
      o.n.phase = i * 1.37f;
      o.n.speed = pose == 1 ? 1.4f : pose == 3 ? 4.5f : 0;
      o.n.id = (int16_t)seed;
      o.n.a = pose == 2 ? far_ : .5f, o.n.react = react, o.n.cheer = cheer;
      o.n.pose = pose == 2 ? PK_SIT : pose == 3 ? PK_RUN : pose == 4 ? PK_COWER : pose == 5 ? PK_HANDSUP : pose == 6 ? PK_FALLEN : PK_NONE;
      o.n.hold = (int8_t)hold, o.n.kit = (int8_t)kit, o.n.phone = hold > 0;
      gShown.push_back(o);
    }
    return true;
  }
  static bool line(const char *l) {
    if (folk(l) || BusTake::line(l) || OvalTake::line(l) || rivalLine(l)) return true;
    char name[300], rest[4000] = "";
    int w, h, fps;
    float hr, x, y, z, yaw, secs;
    if (sscanf(l, "play %299s %d %d %f %f %f %f %f %f %d %3999[^\n]", name, &w, &h, &hr, &x, &y, &z, &yaw, &secs, &fps, rest) < 10) return false;
    yaw *= PI / 180;
    gEnv.hour = hr;
    full();
    if (gTown.on) y += gTown.lift(x, z);
    if (weather.still) gEnv.rain = gEnv.wet = gEnv.cloud = 0, weather.still = 1;
    ::W.stream({x, y, z}, {0, 0, 0}, true);
    player.toFoot({x, y, z}, yaw);
    hero.hp = hero.stamina = 1;
    mcam.yaw = cam.yaw = yaw;
    Take t;
    t.parse(rest);
    fprintf(stderr, "play %s\n", name);
    t.run(name, w, h, secs, fps);
    return true;
  }
};
static void ovalShot(const View &v, const char *name, int w, int h) {
  for (int i = 0; i < 12; i++) Take::picture(v, 1 / 60.f, w, h, 1, false, i == 11);
  Take::save(name, w, h);
}
#include "rivals.inc"
static bool rivalLine(const char *l) { return RivalTake::line(l); }
