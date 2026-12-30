// What people say in a city pack, in place of the lines above it in street_life.h. The one pack is London, Ontario: they say sorry, also when it is his fault.
// * before a line: only said when it is cold out. +: only on a warm dry day.
#define HERE(name, ...)                                    \
  static const char *const name##_here[] = {__VA_ARGS__}; \
  static const bool name##_set = (name.here = name##_here, name.nHere = (int)(sizeof name##_here / sizeof *name##_here), true);

// the player on wheels
HERE(L_NEAR, "Oh! Sorry!", "Whoa, careful there, bud!", "Sorry, didn't see you!", "Easy, eh?", "Oop, just gonna squeeze past ya.", "*Mind the ice!", "Close one, eh?",
     "Slow down a touch, please!", "Oh jeez!", "You're all right, you're all right.", "Sorry, was I in your way?", "*Watch the slush!", "Does your mom know you're out here?")
HERE(L_BUMP, "Oh, sorry! My fault.", "Sorry! Wait, that was you.", "Ope! Sorry, bud.", "Oh! My double-double!", "No worries, no worries.", "You okay? I'm okay.",
     "Sorry, I was just standing here.", "That was my good hip, eh.", "It's fine. It's only a coat.", "A little sorry would be nice.")
HERE(L_GASP, "Oh jeez, are you okay?", "Ooh, that looked sore.", "You all right there, bud?", "Take your time, eh?", "Need a hand up?", "*Put some snow on it!",
     "Oh no, sorry!", "I felt that from here.", "Do you want my mitts?", "Should I call somebody for you?")
HERE(L_CHEER, "Beauty!", "Holy smokes, did you see that?!", "Give'r!", "Attaboy, bud!", "What a beaut!", "That was unreal!", "Good for you!", "Do it again, please!",
     "He shoots, he scores!", "Way to go, eh?!", "My kids have to see this!", "That's better than the Knights game!")
HERE(L_STUNT, "Did that car just fly, eh?", "Oh my goodness!", "Is somebody filming a movie downtown?", "Well, you don't see that in Lambeth!", "Holy smokes!",
     "*I hope he's got winter tires!", "Sorry, did you see that too?", "Somebody check on him!")
HERE(L_WATCH, "He's pretty good, eh?", "I used to skate. On ice, though.", "You're doing great!", "Could you do a kickflip? If it's no trouble.", "My nephew does that in Byron.",
     "Have you got a helmet, bud?", "Good on ya!", "Don't let me stop you.")
// cars and crashes
HERE(L_DODGE, "WHOA! Sorry!", "Oh jeez!", "That's the sidewalk, bud!", "Careful, please!", "Sorry! Sorry! Sorry!", "Holy smokes!", "The road's over there, eh!",
     "Goodness gracious!", "Is he from Toronto?!", "Somebody's in a hurry!", "You all right in there?!")
HERE(L_HORN, "Sorry! Sorry!", "Oh, is that for me?", "Just a sec, bud!", "No rush, eh?", "Go ahead, go ahead!", "I'll get out of your way!", "Somebody must be late.",
     "That's a bit loud.")
HERE(L_CRASH, "Oh no. Is everybody okay?", "Somebody call 911, please!", "Jeez, that's a shame.", "Must be black ice.", "They'll both say sorry, just watch.",
     "That's the potholes for you.", "I saw it. I'll stay and give my name.", "Do you need a phone?", "That was a nice car, too.", "This is why I take the bus.")
HERE(L_LOOK, "Is he okay? Does he need a blanket?", "Let's give them some room, folks.", "Is anybody a nurse?", "Poor fella.", "I'll get him some water.",
     "This'll be in the Free Press.", "Sorry, what happened?", "I can stay till somebody comes.")
HERE(L_ROAD, "After you. No, no, after you.", "There's a train at Richmond again.", "Long light, eh?", "No rush.", "Sorry, are you in line for the light?",
     "They'll fix this road any year now.", "We'll just wait. It's fine.", "Bit nippy to be standing here.")
// guns, fists and trouble
HERE(L_GUN, "He's got a gun!", "Oh my goodness, RUN!", "Get down, everybody!", "Sorry, excuse me, RUNNING!", "Somebody call 911!", "Not in London!", "This way! Hold the door for them!",
     "Oh no, oh no, oh no!")
HERE(L_BOOM, "What was THAT?!", "Everybody back, please!", "Holy smokes!", "My ears!", "Get away from the car!", "Is that the gas main?!", "Run! Sorry! Run!")
HERE(L_FIGHT, "Hey, hey, let's all calm down!", "Fellas, please!", "Gloves are off, eh?", "Two minutes for roughing!", "Can't you two just talk?", "Somebody get the ref!",
     "Say sorry, both of you!", "That's enough, bud!")
HERE(L_ANGRY, "Okay, bud. Now I'm upset.", "Sorry, but you asked for it!", "That was not very nice!", "I played junior hockey, eh!", "I've had just about enough!",
     "You want to drop the gloves?", "I said sorry, and you hit me?!", "My mitts are coming off!")
HERE(L_HURT, "Ow! Sorry! Ow!", "Hey! What was that for?", "Please stop that!", "What did I do? Sorry!", "Somebody help, please!", "Take the wallet. Can I keep the bus pass?",
     "That's really not okay!", "Not the face!")
HERE(L_RISE, "Ooh, my back.", "I'm fine. Sorry about that.", "Don't mind me.", "Where's my toque?", "I'll just sit for a minute.", "Did I get in your way?", "That'll be sore tomorrow, eh.",
     "Well, that's free health care for you.")
HERE(L_JACKED, "Hey! That's my car!", "Sorry, I think that's my car!", "Excuse me! EXCUSE ME!", "Please bring it back!", "It needs an oil change, just so you know!",
     "My hockey gear is in there!", "The kids' snowsuits are in there!", "You could have asked, eh!", "Watch the brakes, they're soft!")
HERE(L_JACKBIKE, "Hey! That's my bike!", "Sorry, that one's mine!", "Please bring it back!", "I was just on my way to the Forks!", "It pulls to the left, be careful!",
     "Take the helmet, at least!", "I locked it! I always lock it!")
HERE(L_JACKBUS, "Hey! That's the city's bus!", "There are people on there, bud!", "Sorry, folks! He's got the bus!", "Mind the train at Richmond!", "Please stop at the stops!",
     "I've got a schedule to keep!")
HERE(L_JACKTRUCK, "Hey! That's my truck!", "I've got deliveries in there!", "Excuse me! That's a load of eggs!", "The boss won't be happy, eh!", "Please bring it back!")
HERE(L_JACKAMBU, "Hey! That's our ambulance!", "Somebody's waiting for that, bud!", "Please bring it back! People need it!", "Are you hurt? You could have just asked!")
HERE(L_JACKCOP, "Sir, that's a police car!", "Sorry, you can't take that!", "I need a hand here. And a ride.", "Please bring that back, my lunch is in it!", "That's city property, bud!")
HERE(L_YANK, "Sorry, out you get!", "I'd like my car back, please!", "That's my seat, bud!", "Come on, out. Mind your head.")
HERE(L_COPS, "Hello, 911? Sorry to bother you.", "Hi, yes, police, please.", "Officer! Over here, please!", "Yes, I can hold. Thank you.", "He seemed nice, and then he wasn't.",
     "I'm sorry, I didn't get his name.", "Yes, I'll wait here for them.")
HERE(L_AIMED, "Okay, okay, easy, bud!", "Take it, it's fine!", "I've got a twenty and a bus pass!", "Sorry! Sorry! Hands are up!", "Please don't. I've got hockey tonight.", "Let's not do anything silly.")
HERE(L_FLEE, "Aaah! Sorry!", "Help!", "Excuse me! Coming through!", "Go, go, go!", "Sorry, sorry, sorry!", "Somebody stop him, please!", "Oh my goodness!", "Taxi! Please!")
// daily life
HERE(L_PHONE, "I'm at Dundas and Richmond. Yeah, by the market.", "Can you hear me now? Sorry, now?", "I'm five minutes away. Unless there's a train.", "Mom. Mom. I ate.",
     "No, you hang up. Sorry. Okay, bye. Bye.", "No, the OTHER London.", "I'm on Oxford. It's all torn up again.", "Did you plug the car in?", "Sorry, you go. No, you go.",
     "Tell him I said sorry.", "Meet me at the rhino. Yes, THE rhino.", "We're up at the lake this weekend.", "I'll pick up milk. How many bags?")
HERE(L_CHAT, "Did you catch the Knights game?", "Oh, for sure, for sure.", "They've got Wellington down to one lane.", "She's moving out to Byron.", "No, yeah. Yeah, no.",
     "*It's not the cold, it's the wind.", "+It's not the heat, it's the humidity.", "+Too nice. We'll pay for this.", "+We need the rain, though.", "+My lawn is dead. I hope you're all happy.",
     "+First we had winter, now we have construction.", "+Can't sleep in this. And I'm not paying to run the air.", "He's at Western now. Good for him.", "So I said sorry, and then HE said sorry.", "The trees are lovely this year, eh?", "*Lakes got another foot of snow.",
     "It took me two trains to get here.", "The market had good cheese today.", "Come for supper. Bring nothing. Well, a pie.",
     // what is gone, for those who knew it. Brands are never named, whoever was there knows
     "I was born on South Street. It's condos now.", "Remember mini golf in the middle of the mall?", "I still dream about those endless breadsticks.",
     "We met at the Ridout. Don't tell your mother.", "The slides moved to East Park. The summers didn't.", "I saw the Knights at the Ice House. You could see your breath.",
     "The whole east end used to smell like cookies.", "You bought ice cream inside a giant cone. I'm not making that up.", "Forty of us in the dark with laser guns. Best birthday ever.",
     "Attention shoppers! I miss that blue light.", "We played ball at Dreamers every summer.", "Two scoops at Highbury and Kilally. That was summer.", "The mouse sang, the pizza was cold, and it was perfect.", "All of Adelaide Street smelled like bubble gum.", "I put hockey cards in my bike spokes. Don't tell me what they're worth.", "I met my wife at the bus station on York. She was leaving.", "Bush party in the Byron hills. Everybody knew, even the cops.",
     "East of Adelaide and proud of it, thank you.", "There's a periscope on King Street. Of course there is.", "Best bands I ever saw were in that little place at York and Clarence.",
     "This traffic was planned for the London of seven years ago.", "Stuck in traffic again. Me and four other cars.", "Drive ten minutes any way you like and it's all corn.",
     "Is the fair on yet? I only go for the fries.", "I rode the old coaster at the fair till I was sick. Twice.", "Best fish and chips? Kipps Lane. Same family since '72.", "A slice on Richmond at two in the morning fixes most things.", "That parking lot on Clarence? Forty games and a pharaoh.", "My initials were on a machine on Dundas till 2006.", "Pizza, coloured lamps and silent movies at Pall Mall. That was a birthday.",
     "I saw a band at the NAC once. My ears are still ringing.")
HERE(L_TOURIST, "Excuse me, is this the big London?", "Where's Big Ben?", "Everybody keeps saying sorry to us.", "Look! A black squirrel!", "Is that really called the Thames?",
     "Say cheese!", "There are so many trees!", "One more picture. Just one more.", "He held the door from way over there!")
HERE(L_BIZ, "Sorry, I'm a bit late.", "Excuse me, just getting by.", "I'll circle back after lunch.", "Sorry, could we do Tuesday?", "I got a parking spot right out front!",
     "The Highbury meeting ran long.", "Let's take that offline, eh?")
HERE(L_WALK, "Nice out, eh?", "Morning!", "How's it going?", "*Bit nippy.", "Where did I park?", "They're digging up the street again.", "Those geese own this town.",
     "*Smells like snow.", "+Too hot. It was too cold last week.", "+Sun's right in my eyes.", "+Twenty-five degrees and I'm at work.", "+Mosquitoes the size of geese.", "+It won't last.", "Coffee first.", "I should go by the market.", "This used to be something else. What was it?", "That's a good looking tree.", "Sorry, just thinking out loud.")
HERE(L_VEND, "Hot dogs! Street meat, folks!", "Sausage on a bun, my friend?", "Fried onions are free!", "How are ya today?", "Sorry about the wait!", "Cold pop! Ice cold!",
     "Take a napkin. Take two.", "Who's next? No, no, you go.")
HERE(L_BUY, "One with everything, please.", "Thanks so much.", "Sorry, could I get extra onions?", "Keep the change, bud.", "Mmm. That's lovely.", "Oh, they were here first.", "Have a good one!")
HERE(L_HAIL, "Taxi! Please!", "Sorry! Over here!", "Oh, you take it, I'll get the next one.", "Is that one free?", "I'm just going up to Masonville!", "No worries, he didn't see me.")
HERE(L_PAPER, "Says flurries by supper.", "Knights won again.", "Another year on that road.", "Seven letters... 'apology'...", "Oh, that's a nice letter to the editor.", "Rents are up, eh.")
HERE(L_PIC, "Say cheese!", "A little to the left, please!", "Lovely!", "Sorry, could you take one of us?", "Did you blink? Let's do one more.", "Get the river in!")
HERE(L_JOG, "On your left! Sorry!", "Morning!", "Down to Springbank and back!", "Excuse me!", "Watch the goose!", "Why do I do this?")
HERE(L_DOG, "Good boy!", "He's friendly!", "Sorry, he just loves people.", "Leave the goose alone, Gordie.", "*Come on, do your business. It's cold.", "Can he say hi?")
HERE(L_RAIN, "At least it's not snow.", "Would you like to share my umbrella?", "The river's up, eh?", "Good for the gardens.", "There goes my hair.", "Nice weather for ducks.")
HERE(L_NIGHT, "Quiet tonight, eh?", "Is anything still open?", "Who's up for the drive-in?", "We danced by the old post office till they turned the lights on.", "Every weekend, down on Carling Street. I was so young.", "Captain John's or Suzy Wong's? Oh. Right. Neither.", "One more, then home.", "Get home safe!", "When's the last bus?", "You can see the stars from here.")
HERE(L_PARK, "Nice spot, eh?", "Watch out for the geese.", "The leaves are something else this year.", "That squirrel's not scared of anybody.", "We should bring the kids.", "Smell that? Trees.")
HERE(L_BRIDGE, "Lovely view of the river, eh?", "Don't lean, please.", "Water's high.", "Look, a heron!", "It's windy up here!")
HERE(L_DANCE, "Love this one!", "Turn it up, please!", "Sorry, I can't dance!", "Whoo!", "That's a good tune, eh?", "This takes me back!")
HERE(L_STARE, "Hi there!", "Sorry, do I know you?", "Can I help you with something?", "Are you lost, bud?", "How's it going?", "Nice shoes!", "Need directions?")
HERE(L_THANKS, "Thank you!", "Sorry!", "Excuse me, sorry.", "Oh, thanks, bud.", "No, no, after you.", "Cheers!", "Have a good one!")
HERE(L_SPLASH, "He went in the river!", "Oh no, that's cold!", "Somebody get a rope!", "Can he swim?", "Get him a blanket!", "The Thames?! Oh, bud, no.")
#undef HERE

// What they feel of his karma: Life::speak takes GRUFF more often the worse it is, KIND the better, PLAIN and the list above it between them.
// A line that is also in the list above is not said there any more. New ones are recorded after all others, see tools/voice_bake.py.
#define MOOD(name, mood, ...)                                  \
  static const char *const name##_##mood[] = {__VA_ARGS__};    \
  static const bool name##_##mood##_set = (name.mood = name##_##mood, name.n##mood = (int)(sizeof name##_##mood / sizeof *name##_##mood), true);

MOOD(L_NEAR, GRUFF, "Hey, watch it!", "Are you kidding me?", "Get off the sidewalk!", "Oh, it's you. Figures.", "Learn to ride that thing!", "What is wrong with you?", "Some people. Honestly.", "Back off, bud!")
MOOD(L_NEAR, PLAIN, "Excuse me!", "Oh, excuse me.", "Careful, please.", "Just getting by.")
MOOD(L_NEAR, KIND, "Oh! Sorry!", "Oh, I am sorry!", "Sorry, didn't see you!", "Sorry, was I in your way?", "You're all right, you're all right.", "You go ahead, dear.", "My fault, friend!", "Don't you worry about it!", "After you. Please.")
MOOD(L_BUMP, GRUFF, "Hey! Hands off!", "Are you blind?", "You did that on purpose!", "Say sorry. Go on. Say it.", "A little sorry would be nice.", "Do that again and see what happens.", "Unbelievable.", "Keep walking, bud.")
MOOD(L_BUMP, PLAIN, "Excuse me!", "Oop. Excuse me.", "Easy there.")
MOOD(L_BUMP, KIND, "Oh, sorry! My fault.", "Oh, I am so sorry!", "No worries, no worries.", "You okay? I'm okay.", "That was me. Are you all right?", "Sorry, I was just standing here.", "It's only a coat. How are you?", "Bump into me any time!")
MOOD(L_DODGE, GRUFF, "Are you trying to kill me?", "I've got your plate number!", "Who gave you a licence?", "You again!", "Get off the road!", "Maniac!", "That's the sidewalk, bud!", "Is he from Toronto?!")
MOOD(L_DODGE, PLAIN, "Hey! Careful!", "Whoa! Excuse me!", "Mind where you're driving!")
MOOD(L_DODGE, KIND, "WHOA! Sorry!", "Sorry! Sorry! Sorry!", "You all right in there?!", "Must be the brakes, poor thing!", "I'm fine! Are you fine?", "Oh, I shouldn't have stood there!", "No harm done!")
MOOD(L_STARE, GRUFF, "What are you looking at?", "Take a picture, why don't you.", "Do you mind?", "I know who you are. Move along.", "Not today, bud.", "I've got nothing for you.")
MOOD(L_STARE, KIND, "Hi there!", "Oh, it's you! How are you?", "Lovely to see you, friend.", "Need anything at all? Just ask.", "Nice shoes!", "My sister says you're a gem.")
MOOD(L_THANKS, GRUFF, "Move it.", "Out of my way.", "Keep your distance.", "Oh, great. Him.", "Watch your pockets, folks.")
MOOD(L_THANKS, PLAIN, "Excuse me.", "Pardon me.")
MOOD(L_THANKS, KIND, "Thank you!", "Oh, thanks, bud.", "No, no, after you.", "Good to see you!", "You have a wonderful day!", "There he is! Hello!", "Bless your heart.", "Our best neighbour, that one.")
MOOD(L_HORN, GRUFF, "Honk again. I dare you.", "Lean on it, why don't you!", "Yeah, I heard you!", "I'll walk slower, then.")
MOOD(L_HORN, KIND, "Sorry! Sorry!", "I'll get out of your way!", "Go ahead, go ahead!", "Oh, hello there!", "Is that you? Hi!")
#undef MOOD
