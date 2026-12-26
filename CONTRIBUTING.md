# Help build Forest City

You live in London, you know a corner of it better than any map, or you want to add something fun. Good. These are the rules for a pull request, so that it is still London when we are done.

No code? Send photos and corrections at [forestcity519.ca/improve](https://forestcity519.ca/improve/). That helps just as much.

## The one big rule

**What you can see is the real London. What you cannot see is yours to invent.**

**In plain sight: true.** Streets, sidewalks, houses, shops, signs, trees, hills, the river, the skyline. It stands where it stands, looks as it looks and is called what it is called. Say how you know: a photo you took, an address, open data. Places that are gone but that London remembers are welcome too, with a source.

**Out of sight: invent.** Bunkers, tunnels, cellars, hidden rooms, stories, jobs, people. As long as:

- **Nothing shows from outside.** Someone who walks, drives or flies past sees the same London as before. The way in is something that could really be there: a hatch in a shed, a cellar door, a manhole.
- **The top stays whole.** Ground, water, buildings and traffic above work as before.
- **It is not under a real home or a real business,** unless the owner has said yes. City land or an invented place is fine.
- **It feels like it belongs here.** A forgotten cold war shelter fits. An alien base does not.

Is it meant to be a secret? A pull request is public. Write to support@forestcity519.ca first and we find a way.

## People and businesses

- No real private people: no names, faces, plates, or homes with a name to them.
- A local shop has its own name and look, and is never shown as shady, dirty or criminal.
- A chain gets an invented name, never its own name, logo or colours that copy it.
- Jobs, stories and ads for a real business only when that business has agreed.
- Crime never points at a real home. No address, nobody at home.
- No children and no strollers anywhere. Shelters are not marked. No blood. Nobody is a joke because they are poor, sick, or who they are.

## What you bring has to be yours

- **You keep the rights to your work, and you give it to the game and everybody else under the [MIT licence](LICENSE).** By opening a pull request you agree to that, for code, texts and pictures alike.
- That means the game may use it, change it, and also earn money, with ads, a paid version or in a store, without asking again and without paying you. You may go on using your own work anywhere.
- It has to be yours to give. If you made it at work or for school, make sure they agree.
- Nothing taken from other games, no music, pictures, fonts or models without a free licence. Name the source and the licence.
- Nothing measured or copied from Google Maps or Street View. OpenStreetMap, open data of the City and your own photos are fine.
- Used an AI? Fine, we do too. You still have to have built it, played it and be able to explain it.

## Before you start

- **Small things: just do them.** A wrong sign, a missing bench, a bug.
- **Big things: ask first.** Open a draft pull request with a few sentences and a sketch before you spend your weekend on it. A bunker is a big thing.
- **One thing for each pull request.** Three small ones go in faster than one big one.

## Code

- [README.md](README.md) says how to build, [llm-wiki/codebase-map.md](llm-wiki/codebase-map.md) says which file does what.
- Build it and play it. Say on which system. It has to work on Windows, macOS and Linux, so nothing that only one of them has.
- No new libraries, and no files for models, pictures or sounds: the game makes everything itself when it starts.
- It must not get slower. For anything that adds a lot to see, tell us the frame rate before and after at the same spot.
- Old saved games still load.
- Run `make check` when you touch the README or the wiki.

Please leave these alone, or ask first. We change them ourselves:

- `cities/*.city`: nobody can read what changed in them. Change `tools/` or `tools/cities/london-on.json`, we make the map from it.
- `updates/`, `scripts/` and `.github/`: this is how the game reaches people's computers.
- `src/net.h`, `src/saves.h` and `src/update.h`: online play, saved games and updates.
- Anything that sends data from a player's computer.

## Send it

This repository is a fork, so GitHub may offer you the wrong target. Choose **base repository: MarcGodard/forestcity-519**, **base: main**.

Show it: pictures or a short clip, before and after. For something real, add a photo of the real place that you took yourself.

## What happens then

We read it, build it and play it. We may ask for changes, change it ourselves, or say no, even to good work, when it does not fit the game. This is a spare time project, so it can take a while. What goes in comes with the next update.

Be kind to each other. That is a rule too.
