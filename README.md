# Dark Market

![Three screens of the app](docs/screens.png)

A phone app for GTA VI on [FruitBasket](https://github.com/hadobedo/FruitBasket): pitch-black satire, in the green of an old terminal. Knock someone out and put them in a trunk the way the game does it, or have the app tie them up. The app sees who it is. Then it's up to you. (It was called Ransom before 0.2.0, and replaces it.)

- **Call the family**: name your price, let them hear the voice, or threaten them. Some pay, some haggle, some don't care, some lie
- **The police only come when a family refuses.** They trace the call for 60 seconds and look around where you made it. Be 250 m away by then
- **Sell at auction**: a listing with age, weight, height, eyes, blood, shape and job. Every bidder wants something else, and bids by how well it matches. A low rating often means high bids and no money
- **Who is missing them**: everyone you take has a family of their own, with names, work, money or not, and something that was wrong before you came along. They remember what you did to them, and it shows. An hour is a day for them
- **They talk to you** while you're near, in the game's own text box: about the stove, the dog, whoever is waiting. It's different for everyone, and it fits their family. After a while they stop
- **Their wallet**: a licence, a receipt from this morning, a drawing folded in four. Pictures, not a list
- **Make them real**: they look at you, make a sound, sweat. The app tries these on your console one by one, checks with the game what came of it, and asks you if you saw it. Nothing goes on until you say yes
- **What became of them**: everyone you sell, send home, lose or let go is on a list. Word gets back in its own time: where they went, how it goes, who stayed behind, and how it ended, if it did. You can still tip off the police. It may help them, and it brings the police to you
- **Drop points**: a sale or a ransom sends you somewhere. Leave them there and walk 60 m away; the money comes a little later
- **Hold someone up**: put the phone away and aim a gun at someone within 15 m. They put their hands up, and the rest goes by itself: they go down on their knees, your character walks up to them and kneels to tie their hands, and a bag goes over their head
- **Tie up who's next to me** does the same without a gun: they stay on their knees after. **Force them into my car** makes them get in the car you're in, or were in last. They sit in the back, unless the car has no back seat. If they get out, they're put back
- **The bag** is a bin bag or a bucket that's lying around within 40 m; none there, no bag. Shift and turn it on the scene page until it fits; that's remembered
- **Rough them up** happens off screen: you only see how they look after. It's for the photo
- **Set the scene**: midnight, thunder, blood on the floor, and a pose for the photo. A photo makes a family pay more and bidders bid higher
- **They come and get them**: at the drop point a van turns up with someone from the street at the wheel, they get in, and it drives off. They come once this app is open. If nobody comes, walk 60 m away
- **Pick up your money**: it's in a bag at a place on your map: a bin bag or a bucket that's lying there already, or else the spot itself. Drive there and walk up to it; your character kneels, takes the bag, and the money is in your wallet. **Or straight to my wallet** skips the drive. The amount on screen can stay the old one until you buy something or load a save
- **They're in my trunk** and **I left them here**: for when the app doesn't see it itself. **What the game says** shows the last things tried and what went wrong, and every answer the app gets

Everyone in it is an adult (21 and up) and made up, nothing in it is sexual, and it stays that way. The listing is invented too: the app can't see someone's real eyes or weight. Story mode only.

> Seeing who you carry and where they are works on a console. The rest is only tested on a PC so far. Save by hand first.

What it changes in the game: your waypoint, your wanted level after a trace, the hour and the weather, what people do that you hold up, tie up, pose or that come to fetch them, the bags and buckets it uses, and your wallet. For the wallet it reads all your money again after, and puts it back if anything isn't what it should be. What you're owed, and your hideout are in `/data/fruitbasket/apps/ransom/ransom.txt`, who you sold in `sold.txt`, and the families in `families.txt`, not in your save: loading an older save doesn't undo any of it. Restart the app and you still have who you had. Restart the game and they got away, and their family remembers.

## Build

`make test`, `make preview`, `make release` (`FB`: a FruitBasket checkout; `PS5_PAYLOAD_SDK` for the console). The game side is `watch.c` (who and where) and `money.c`; the families are `family.c`, the auctions `market.c`, the stories `aftermath.c`, who the families are `household.c`, what they remember `memory.c`, what they say and carry `words.c`, looking at you and the like `life.c`, the pictures `papers/` (lettering: Caveat and Kalam, OFL), the scene `scene.c`, the rest with people `force.c`, the list of people around `people.c`. `car/` is Mechanic's car code; `tests/car_fake.c` stands in for it.

## Credits

Map data: [GTAVIMap](https://jeanropke.github.io/GTAVIMap/) by jeanropke, taken from [Save Garage](https://github.com/NotHGM/save-garage)'s copy of it. What the game's functions do comes from [VISE](https://github.com/letilav0/VISE) (MIT, Copyright (c) 2026 letilav0), and where they are from [OpenLeonidaLoader](https://github.com/bizkut/OpenLeonidaLoader)'s list. The addresses for money, what an item looks like in memory, and the list of people come from [GTA VI Web Menu](https://github.com/firmanjml/gta6-web-menu), based on [GTA VI Live Mods](https://github.com/0xOthmanGTA/GTA6-Live-Mods) by 0x6162 and [Basic Menu](https://github.com/insertwhatever/basic-menu-src) by XeMo. The car code is Mechanic's, with OpenLeonidaLoader's parts table in it. They ask that projects built on their work stay public and aren't sold. Licence: GPL-3.
