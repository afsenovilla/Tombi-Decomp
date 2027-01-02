"""Text of the unused content index (docs/unused/): every entry, written by hand.  tools/unused_wiki.py turns it into the pages.

E(id, page, group, title, sure, what, evidence, where, ...) adds an entry.
  sure      "dropped": works in a demo and is missing from the final game
            "not unused": listed only because it is often taken for cut content
            "verified"  nothing in the disc's code or data reaches it (static scan; "run" in the evidence when it was also played)
            "inferred"  the facts are checked, the reading of them is ours
            "uncertain" it looks unused, but a use that our tools cannot see is still possible
  where     [(label, value)] places: file, address, room...
  pics      ids of tools/unused_gfx.py; icon = "id/label" of one small picture
  docs      (text, link) of the full study: checked, not shown (the owner's rule: no "Full study" links, no mention of the native port)
Text is plain; `code` between backquotes."""
import json
import os

from demo_places import PLACES, ROOMS

ENTRIES = []
CUT = "../CUT_CONTENT.md"
CIV = "../CIVILIZATION.md"

# the blocks of the menu: (title, [(page, title, lead)])
NAV = [
    ("Start here", [
        ("stories", "Cut stories", "The quests, towns and puzzles that were taken out, with everything that is left of each one: people, items, events, places, text and movies.")]),
    ("Pictures", [
        ("characters", "Characters", "People and dwarves that never appear, and moves that nobody makes."),
        ("creatures", "Creatures and enemies", "Animals and enemies that were drawn and never placed, and attacks and moves that were left out."),
        ("scenery", "Objects and scenery", "Plants, signs, stones and textures that no room draws."),
        ("interface", "Menus and icons", "Words, labels and icons of the menus and of the screen that never show up.")]),
    ("The world", [
        ("rooms", "Places and routes", "Towns, place names, objects and walking routes that no playable room uses."),
        ("items", "Items", "Inventory entries nobody can get, with their icon and what is left of their purpose."),
        ("events", "Events", "Event numbers that the finished game never starts, never finishes, or finishes only in code nobody reaches."),
        ("text", "Dialogue and signs", "Lines, signs and save-point names that no code shows. Quotes are kept short.")]),
    ("Sound and film", [
        ("movies", "Movies", "Movies that are on a disc and never play, and the ones that only the early versions have."),
        ("sound", "Sounds", "Instrument samples that are loaded with a song and that no note plays.")]),
    ("Early versions", [
        ("demos", "Only in the demos", "Drawings, moves, rooms and lines that the demo discs of 1997 have and the finished game dropped."),
        ("beta", "Prototype of February 1998", "The first English version, between the Japanese game and the American one: what it says and does differently."),
        ("timeline", "All known versions", "Every known disc with the game, from the oldest demo to the last European edition, in the order they were built.")]),
    ("Program and data", [
        ("mechanics", "Leftover mechanics", "Pieces of game logic that survive without a caller, explained."),
        ("functions", "Every unused function", "The full list from a static scan of the disc: name, address, size and what it does."),
        ("debug", "Debug tools", "Test menus, flags and the debug font."),
        ("files", "Files and data", "Files the game never loads, and tables with entries nothing reads.")]),
    ("Reference", [
        ("discs", "By disc", "Every entry again, sorted by the disc it was taken from."),
        ("memory", "Video memory map", "Every file that goes to video memory, room by room: place, size and whether the other discs have the same one."),
        ("about", "How to read this site", "What the labels mean, how a palette is read, what was searched and what the method cannot see.")]),
]
PAGES = [p for _, ps in NAV for p in ps]
# things shown on another page that belong to the same subject: {page: ids}
ELSEWHERE = {
    "characters": "pp9-tombi pp8-tombi jpdemo-topdown wings-glide pp9-dwarfs pp8-monkey pp8-yan pp8-man pp8-old-man jpdemo-baron".split(),
    "creatures": ["pp8-bird", "hyper-kokka", "koma-wall"],
    "scenery": ["pp9-rock", "item-pickups", "jp-logs", "jp-blocks", "golden-flower-code"],
    "interface": ["jpdemo-items", "jpdemo-eventicons", "pp8-eventicons", "jpdemo-tomba", "pp8-countdown", "pp8-title", "jpdemo-notice"],
    "rooms": ["pp8-rooms", "early-village", "mov-bunmei"],
    "items": ["jpdemo-items", "jpdemo-appraisal", "berries", "clock-gears"],
    "events": ["event-icons", "pp8-events", "beta-titles", "pp9-switched-off"],
    "text": ["pp8-script", "jpdemo-appraisal", "yoiko2-lines", "beta-script"],
    "sound": ["pp8-samples", "jpdemo-samples", "beta-voices"],
    "mechanics": ["flower-seeker-walk", "seven-friends-fly", "caterpillar-route", "jp-tower"],
    "debug": ["pp8-menus"],
    "files": ["jpdemo-overlays", "mov-bunmei"],
}

# the discs things come from: build of an entry -> (short id, name on the label, serial, what it is)
DISCS = {
    "PAL retail (SCES-01331)": ("pal", "European game", "SCES-01331", "The finished European game in English. The main source of this index: every section was searched on it."),
    "Japan (SLPS-01144)": ("jp", "Japanese game", "SLPS-01144", "The finished Japanese game. Listed only for what the European disc does not have."),
    "Japanese demo (SLPM-80165)": ("jpdemo", "Japanese demo", "SLPM-80165", "A demo on a disc of its own, built in October 1997, before the Japanese release."),
    "PrePre Vol. 9 (PCPX-96093)": ("pp9", "PrePre Vol. 9 demo", "PCPX-96093", "The demo of the game on the PrePre Vol. 9 sampler disc."),
    "PrePre Vol. 8 (PCPX-96084)": ("pp8", "PrePre Vol. 8 demo", "PCPX-96084", "The demo of the game on the PrePre Vol. 8 sampler disc. Built in June 1997: the oldest known version of the game."),
    "Hyper PlayStation Re-mix No. 12 (SLPM-80167)": ("hyper12", "Hyper Re-mix No. 12 demo", "SLPM-80167", "The demo on the Hyper PlayStation Re-mix No. 12 sampler disc, built in September 1997, between PrePre Vol. 8 and the October demos."),
    "Yoi Ko to Yoi Otona no PlayStation Taikenban Vol. 2 (PAPX-90023)": ("yoiko2", "Taikenban Vol. 2 demo", "PAPX-90023", "The Japanese demo again, rebuilt two hours later for a sampler disc."),
    "Dengeki PlayStation D5 (SLPM-80186)": ("d5", "Dengeki D5 demo", "SLPM-80186", "The demo on the cover disc D5 of the magazine Dengeki PlayStation. Nearly the same as the Japanese demo."),
    "Prototype of 1998-02-03": ("beta", "February 1998 prototype", "no serial", "The first English version, built on 3 February 1998 and never sold."),
}


def E(id, page, group, title, sure, what, evidence, where=(), pics=(), icon=None, docs=None, build="PAL retail (SCES-01331)", purpose=None, table=None, video=None):
    """Adds one entry."""
    ENTRIES.append(dict(id=id, page=page, group=group, title=title, sure=sure, what=what, evidence=evidence, where=list(where), pics=list(pics),
                        icon=icon, docs=docs, build=build, purpose=purpose, table=table, video=video))


# ================================================================== sprites
C, T, S = "Characters", "Creatures", "Scenery and textures"
E("funga-chief", "characters", "People of the jungle and the mountain", "The Funga chief", "verified",
  "A tribal chief with a feather crown, red cape and striped robe: 14 frames and six complete animations (stand, walk, talk standing, sit, talk sitting, get up). "
  "He shares a texture page and a sprite table with the parrot of the Noble Tree, which is in the game.",
  "The parrot's table at `0x801322F4` has seven animations. All the code that reads it (`updateParrot` and the six `nobleTree...` functions) only ever takes entry 0, the "
  "parrot flying. Entries 1 to 6 are the chief. No other pointer or address in X010 or MAIN0 reaches his scripts, and no other handler uses frames 0-13.",
  [("Sprite table", "SPR 0x32 of AREA10 load lists 3 and 7, frames 0-13"), ("Animation table", "X010 0x801322F8..0x8013230C"), ("Scripts", "X010 0x801323AC..0x8013243C"),
   ("Rooms that load him", "AREA10 sections 2 and 6 (the Noble Tree)")],
  ["funga-chief"], docs=("Jungle (AREA10)", CUT),
  purpose="His judgement speech also survives without a caller (see Text), as do the items and events of a Masakari / Funga story: the chief's lost spear, the drum, the "
  "language learned by biting. The palette in the table is only right in lists 3 and 7: with the palette of the other jungle rooms he comes out brown and yellow.")
E("green-guide", "characters", "Dwarves", "Second Haunted Mansion guide, with a green sombrero", "verified",
  "In the Haunted Mansion Tomba carries a little guide with a brown hat. The disc holds a second guide with a green and yellow sombrero and the same set of moves: "
  "stand, walk, talk, jump and slow walk.",
  "`updateCarriedGuide`, `spawnCarriedGuide` and `carriedGuideFollowPlayer` all read the five-entry table at `0x80134CE0` (brown hat). Just before it, `0x80134CB8` is a "
  "ten-entry table: the same five scripts, then the five of the green sombrero. Nothing points at that table or at the second set.",
  [("Sprite table", "SPR 0x33 of AREA04 load list 0, frames 141-149, 152, 153"), ("Animation table", "X004 0x80134CB8 (entries 5-9: 0x80134CCC..0x80134CDC)"),
   ("Scripts", "X004 0x80135364..0x80135403")],
  ["green-guide"], purpose="The ten-entry table suggests the guide was once chosen by a number, 0 or 1. This is our reading; no code for the choice is left.")
E("whelk", "creatures", "Creatures of the water", "Whelk", "verified",
  "A white and red spiral shell walking on purple tentacles, for the flooded Trick Village (AREA10): 13 frames with a crawl, two more loops and three held poses, one of them inside the shell.",
  "The room's fish handler (`updateFlyingBug`, a misleading name) picks its animations from `D_8012F3A8[subtype]`, which has two entries: the striped fish and the needle fish. "
  "Those are also the only subtypes the rooms place (7 and 8 times). The whelk's own table at `0x80132A08` sits right before the fish tables and nothing points at it.",
  [("Sprite table", "SPR 0x35 of AREA10 load lists 4 and 8, frames 0-12"), ("Animation table", "X010 0x80132A08 (6 entries)"), ("Scripts", "X010 0x80132A54..0x80132AF7"),
   ("Texture", "AREA10/B300.GAM"), ("Room", "Trick Village, AREA10 section 3 (flooded) and 7 (after the Evil Pig is caught, without water)")],
  ["whelk"], docs=("community claim", CUT), purpose="An enemy of the flooded Trick Village. The community already listed it as cut; this is the proof.")
E("puffer-fish", "creatures", "Creatures of the water", "Puffer fish", "verified",
  "A purple and grey puffer fish with red spikes, from the flooded Trick Village, like the whelk: swim loop, turn and defeated pose.",
  "Same case as the whelk: its animation table at `0x80132A48` follows the two fish that are used, and no pointer or code reaches it. The fish handler's table stops at two kinds.",
  [("Sprite table", "SPR 0x35 of AREA10 load lists 4 and 8, frames 34-43 and 48"), ("Animation table", "X010 0x80132A48 (3 entries)"), ("Scripts", "X010 0x80132BE0..0x80132C3B"),
   ("Texture", "AREA10/B300.GAM"), ("Room", "Trick Village, AREA10 section 3 (flooded) and 7 (after the Evil Pig is caught, without water)")],
  ["puffer-fish"], docs=("community claim", CUT))
E("small-fish", "creatures", "Creatures of the water", "Shoal of small fish in four colours", "verified",
  "Tiny orange, green, blue and pink fish with a three-frame swim loop each, drawn for the flooded Trick Village (AREA10).",
  "The four loops hang from a four-entry table at `0x80131C50`. No pointer in the data and no address in the code of X010 or MAIN0 reaches the table or the loops.",
  [("Sprite table", "SPR 0x33 of AREA10 load list 0, frames 78-89"), ("Animation table", "X010 0x80131C50..0x80131C5C"), ("Scripts", "X010 0x80131FCC..0x8013204B"),
   ("Texture", "resident only in load lists 4 and 8")],
  ["small-fish"], purpose="Background life for the flooded Trick Village, one loop per colour.")
E("electric-eel", "creatures", "Creatures of the water", "Electric eel", "verified",
  "A small black eel, three frames, the last one held.",
  "Its only pointer is the table cell `0x80131CE8`, which nothing reads. The item Electric Eel (108) does not use it either: that item borrows the generic berry sprite.",
  [("Sprite table", "SPR 0x33 of AREA10 load list 0, frames 33-35"), ("Script", "X010 0x80131F1C"), ("Texture", "AREA10/B003.GAM")],
  ["electric-eel"], docs=("Jungle (AREA10)", CUT),
  purpose="The jungle event Catch the Electric Eel! (74) has a title and an icon but no code. The script was first pointed out by SiergiejW (TombaEdit research).")
E("jellyfish", "creatures", "Jellyfish and octopus", "Jellyfish: landing sequence", "verified",
  "The purple jellyfish of the Mushroom Forest has eight extra frames in three scripts: it curls and squashes flat twice, springs up with the tentacles thrown down, then "
  "stands upright on them. Frame 42 is in no script at all.",
  "No reference to the three scripts. Also checked at run time: with an animation log, 447,200 frames over 62 rooms, including forcing every state of the jellyfish, "
  "never showed frames 42-50.",
  [("Sprite table", "SPR 0x3A of AREA09 load list 1, frames 42-50"), ("Scripts", "X009 0x8012F144, 0x8012F164, 0x8012F17C"), ("CLUT", "30930 (0x78D2), set by the object")],
  ["jellyfish"], docs=("Unreferenced animation scripts", CUT), purpose="It reads as a set for landing and standing on the ground.")
E("octopus", "creatures", "Jellyfish and octopus", "Flying octopus: the same landing sequence", "verified",
  "The octopus outside the Factory (AREA11) carries a copy of the jellyfish's sprite table and scripts, with a pink and grey palette.",
  "Its handler only ever selects the first entry of the copied table. The room does not even load the part of the texture page that frames 37-50 need, so the pictures here take the "
  "pixels from AREA09 and the palette the octopus sets.",
  [("Sprite table", "SPR 0x3A of AREA11 load list 2, frames 42-50"), ("Scripts", "X011 0x8011C6E4, 0x8011C704, 0x8011C71C"), ("CLUT", "31058 (0x7952), set by the object")],
  ["octopus"], docs=("Unreferenced animation scripts", CUT))
E("wind-villagers", "characters", "People of the jungle and the mountain", "Phoenix Mountain villagers: unused gestures", "verified",
  "Seven scripts for the three villagers in the wind (brown hat, sombrero, old dwarf with a red scarf): turning, talking and waving.",
  "Not referenced, and never selected in the run-time check, even with every state of the villagers forced.",
  [("Sprite table", "SPR 0x32 of AREA03 load list 1, frames 24-27, 29-35, 38-44, 46, 47"), ("Scripts", "X003 0x8013A074, A0A4, A0E4, A114, A194, A1A4, A1B4")],
  ["wind-villagers"], docs=("Unreferenced animation scripts", CUT), purpose="The frames belong to characters that are in the game; what is unused is these scripts.")
E("mansion-sombrero", "characters", "Dwarves", "Haunted Mansion: sombrero dwarf set", "verified",
  "A copy of the town hall worker's animations with every frame number raised by 12, which turns the brown hat into the yellow sombrero.",
  "The table that would select this second character does not exist. Never seen in the run-time check.",
  [("Sprite table", "SPR 0x32 of AREA04 load list 5, frames 185-192, 195, 196"), ("Scripts", "X004 0x801354E4, 0x801354EC, 0x8013551C, 0x8013554C")],
  ["mansion-sombrero"], docs=("Unreferenced animation scripts", CUT))
E("civ-residents", "characters", "Village of Civilization", "Residents of the three cut towns, seen from above", "inferred",
  "The people of the wood, stone and iron towns, drawn for the overhead view: the lumberjack worker, the green fortune-teller, the stone woman, boy and strong man, and the iron resident. Their towns were cut, but part of their texture pages and all their animation scripts stayed on the disc.",
  "The overhead rooms of AREA11, 16 and 17 have empty load lists: the code that places these people is complete and never runs. The sprite tables that say how to cut the pages "
  "and which palette to use are lost, so each figure was cut by its outline and matched to the frame numbers of the scripts.",
  [("Pages", "SYSTEM/A06100, A07600, A08000 and AREA02/B300"), ("Code", "I0NFO2, sets 0x0D (AREA11), 0x0E (AREA16), 0x0F (AREA17)"),
   ("Actor tables", "I0NFO2 0x800FEEB8 (AREA11), 0x800FEEF4 (AREA16), 0x800FEF64 (AREA17)")],
  ["civ-worker", "civ-teller", "civ-woman", "civ-boy", "civ-man", "civ-iron"], docs=("Civilization towns", CIV),
  purpose="Animations: the timing and the frame numbers are the disc's own scripts; which drawing each number means is rebuilt (some poses were completed by mirroring another one). The fortune-teller is complete: his frames are those of the blue fortune-teller of the underground tunnels, played with that one's scripts in the green palette. The boy has no drawing from behind, and the strong man only three poses. Palettes: known for the stone man (pixel for pixel) and the iron resident (the side view uses the same row). For the others it is a real row of the right palette "
  "file, chosen because it matches the colours of the community's sheets.")
E("old-lumberjack", "characters", "Village of Civilization", "Wood town: extra frames of the old man", "inferred",
  "About twenty more overhead frames on the wood town's page, matching the character the community calls the Old Lumberjack Town Man.",
  "They are on the page of the cut wood town and belong to a sprite table that is lost.",
  [("Page", "SYSTEM/A06100"), ("Palette", "AREA11/CLUT02 strip 36")], docs=("Community notes, checked", CUT))
E("gokart-cacti", "scenery", "Objects", "Go-kart race: three cacti and a wooden sign", "verified",
  "Three big cacti and a wooden signpost, drawn at a scale that suits the race course.",
  "No sprite part and no polygon of any AREA06 model samples these rectangles; the course uses all 60 models of its file and none has them.",
  [("Texture", "AREA06/A001.GAM, texels (0,0), (64,0), (121,0) and (68,92)"), ("Room", "AREA06 section 0, the go-kart race")],
  ["gokart-cacti"], docs=("Possible", CUT),
  purpose="Nothing says which palette they use. Six neighbouring rows of the course's palette file (0x7C10 to 0x7D50) are greens with a sand colour in the right place; the first "
  "one is shown. The sign's brown is only our choice.")
E("tunnel-glyphs", "scenery", "The graffiti puzzle", "Underground maze: numeral and symbol tiles", "verified",
  "A strip of 24x24 stone tiles: the numbers 1 to 10 and 0 written with dots and bars, like Maya numerals, and ten framed symbols (sun, bird, moon, star, bow, crossed arrows, gear, "
  "ring, grid, mound).",
  "No reference in code or data. Also checked at run time: walking through the whole maze, with every backdrop variant forced, never drew that part of the page.",
  [("Texture", "AREA02/B301.000, texels (256,72) size 240x72"), ("Room", "AREA02 section 3, the tunnels")],
  ["tunnel-glyphs"], docs=("Tunnel glyph sheet", CUT),
  purpose="Probably the tiles of a floor puzzle that guarded the underground treasure. The PrePre 8 demo has an event title, The Riddle of the Graffiti Floor, and a Japanese hint "
  "line sends the player to six graffiti rocks for the solution.")
E("graffiti-rocks", "scenery", "The graffiti puzzle", "Graffiti rock plaques 18, 139 and 59", "verified",
  "Stone plaques with dot-and-bar numbers. Five exist: 2 (Forest of 100 Flowers) and 5 (Haunted Mansion) are in the game as plain decoration; 18, 139 and 59 are never drawn.",
  "Every polygon of the rooms and every object model of the areas involved was tested against the plaques: only the 2 and the 5 are sampled. The rocks have no event, line or check.",
  [("2 (drawn)", "AREA01/A003.GAM"), ("5 (drawn)", "AREA04/A003.GAM"), ("18", "AREA03/A002.GAM"), ("139", "AREA10/B004.GAM and seven copies"), ("59", "AREA11/B100.GAM")],
  ["graffiti-rocks"], docs=("Graffiti rocks", CUT),
  purpose="The clues of the maze puzzle above: a Stonetown villager says there are six in all. The sixth has not been found. 18, 139 and 59 have no palette of their own, so they are "
  "shown with the one of the 2 (the stone is the same drawing). In the PrePre 9 demo the 2 can be examined.")
E("question-bubble", "scenery", "The graffiti puzzle", "Big and small \"?\" speech bubbles", "verified",
  "A question mark balloon in two sizes, the partner of the \"!\" that pops up over Tomba when he gets something.",
  "The function that shows the balloon (`spawnItemPickupObject`) is always called with 0, the \"!\". Entry 1 of its table is never asked for.",
  [("Sprite table", "SPR 0x34 (resident item table), frames 48 and 49"), ("Animation table", "MAIN0 0x80079D34, entry 1")],
  ["question-bubble"], docs=("Study of the cut content", CUT),
  purpose="Its first use is still in the PrePre 9 demo: Tomba examines the graffiti rock and the \"?\" appears.")
E("berries", "scenery", "Plants and berries", "Silver and golden berries", "verified",
  "The berry that restores vitality can come in four palettes. The third and fourth, silver and gold, never appear.",
  "`initItemObject` adds the object's variant to the palette row, and `rewardHeart` pays double for variants, but no drop table and no room uses variants 2 or 3.",
  [("Sprite table", "SPR 0x34, frame 0"), ("Palettes", "VRAM (352,503) and (352,504)")],
  ["berries"], docs=("Study of the cut content", CUT))
E("hop-plant-tuft", "scenery", "Plants and berries", "Swaying grass tuft", "verified", "A small tuft of dry grass bending in the wind, next to the plants of Phoenix Mountain that do sway.",
  "No reference; never selected in the run-time check.", [("Sprite table", "SPR 0x33 of AREA03 load list 0, frames 12-15"), ("Script", "X003 0x80139130")], ["hop-plant-tuft"],
  docs=("Unreferenced animation scripts", CUT))
E("stone-slab", "scenery", "Objects", "Stone door of the Civilization Room, drawn as sprites", "verified", "The two-panel stone door on the right of the Civilization Room, sliding open and shut. The game has that door, but builds it from textured 3D panels; these are flat drawings of the same door, with the same stone and the same mark in the middle.",
  "No reference to the two scripts, and never selected in the run-time check. The room was also run with its door opening and closing: it draws the panels from another texture and never these.", [("Sprite table", "SPR 0x33 of AREA04 load list 0, frames 16-19"), ("Scripts", "X004 0x80134E7C (opens) and 0x80134E9C (closes)"), ("The door in use", "AREA04 section 11, layer 4 type 7, subtypes 22 and 23; `stepAreaEventDoor`")], ["stone-slab"],
  docs=("Unreferenced animation scripts", CUT), purpose="Probably the door's first version, replaced by the 3D one.")
E("jungle-decor", "scenery", "Textures and loose scripts", "Jungle bush and waterfall strips", "uncertain", "Two bush frames and three strips of falling water next to the jungle's animated scenery. The two scripts run 5-6-7 and 8-9-10, 4 ticks each, across the bush and the water, so the animations here group the drawings by what they show.",
  "The two scripts that use them have no reference and never ran in the check. The strips themselves could still be drawn by another path.",
  [("Sprite table", "SPR 0x33 of AREA10 load list 0, frames 5-9"), ("Scripts", "X010 0x80131DFC (5-7) and 0x80131E14 (8-10)")], ["jungle-decor"], docs=("Unreferenced animation scripts", CUT))
E("stone-plants", "scenery", "Plants and berries", "Swaying bulbs and mushrooms", "verified",
  "Three plants for one of the Evil Pig rooms: a tuft of tall bulbs, a tuft of squat bulbs and a clump of mushrooms, twelve frames in all, each with a finished swaying animation. "
  "The pig's room in the Deep Jungle loads the drawings and never shows them.",
  "No pointer or address in X014 or MAIN0 reaches the four scripts, no object of the eight Evil Pig rooms selects frames 9-20, and the drawings never appeared in a run through every room that recorded each "
  "picture drawn. Wrong CLUT on the disc: the sprite table asks for the CLUTs `0x7811`, `0x7851`, `0x7891` and `0x78D1`, and the palette file of the room leaves those four places empty. The plants are "
  "painted here with the CLUTs one column to the right, `0x7812` and `0x7852`, which the same room uses for its grapes and its sprout and which fit the shading of the drawings.",
  [("Texture", "AREA14/B501.GAM, x 0-200, y 0-121"), ("Sprite table", "SPR 0x33 of AREA14 load list 0, frames 9-20"),
   ("Scripts", "X014 0x8012A58C, 0x8012A5AC (tall bulbs), 0x8012A5CC (squat bulbs), 0x8012A5EC (mushrooms)"), ("Room that loads them", "AREA14 section 5, the Evil Pig of the Deep Jungle")],
  ["stone-plants"], docs=("Unreferenced animation scripts", CUT))
E("evil-pig-weapons", "creatures", "Evil Pigs", "Extra angles of the Evil Pigs' staffs", "verified",
  "Seventeen drawings of the weapons of six Evil Pigs, turned to angles no frame uses: the blue orb, the striped rod, the skull, the crescent axe, the red flame and the wooden crook. "
  "The pigs do carry these weapons in their battles; these particular drawings are the ones left over.",
  "Each pig is built from a body piece and a weapon piece. No piece in the sprite table of any of these rooms covers these rectangles, and none was drawn in the recorded run. The CLUT of each one is the one "
  "its room's table gives to that pig's weapon.",
  [("Textures", "AREA14/B000, B100, B200, B300, B500 and B600.GAM"), ("Rooms", "AREA14 sections 0, 1, 2, 3, 5 and 6 (pigs 1, 2, 3, 4, 6 and 7)")], ["evil-pig-weapons"], docs=("Finds in the video memory", CUT))
E("old-men-sticks", "characters", "Old men", "Extra angles of three old men's sticks", "verified",
  "Twenty-four spare drawings of the sticks that three old men lean on: the crystal ball staff of the 10,000 Year Old Man, the blue crystal staff of the Million Year Old Man and the T-shaped "
  "walking stick of the old man in red of the Hidden Village.",
  "The body and the stick are separate pieces. In the game the Million Year Old Man holds one drawing of his staff in all his frames, the 10,000 Year Old Man two, and the old man in red five. No sprite "
  "table of the rooms where they appear uses the others, and none was drawn in the recorded run.",
  [("Crystal ball staff", "AREA10/B800.GAM (also in AREA13/B302.000)"), ("Blue crystal staff", "AREA02/B501.GAM (also in AREA02/B401.GAM and AREA13/B302.000)"), ("Walking stick", "AREA19/B201.000")],
  ["old-men-sticks"], docs=("Finds in the video memory", CUT))
E("million-man-pose", "characters", "Old men", "Million Year Old Man, one more pose", "verified",
  "The Million Year Old Man turned to the right, with a hand on his beard. It stands on the same texture page as his other poses.",
  "No frame of any sprite table of the rooms that load the page uses this rectangle, and it was not drawn in the recorded run.",
  [("Texture", "AREA02/B401.GAM (also in AREA02/B501.GAM and AREA13/B302.000)"), ("Position", "x 418, y 1, 51x47 pixels")], ["million-man-pose"], docs=("Finds in the video memory", CUT))
E("jungle-mask", "scenery", "Objects", "Three-quarter view of the jungle people's mask", "verified",
  "The large grinning mask of the blue jungle people, turned a little to one side. The game shows the same mask, but from its other drawings.",
  "No sprite table of the jungle rooms uses this rectangle, and it was not drawn in the recorded run. The mask from the front, on the same page, is a copy of one that is in use, so it is not listed.",
  [("Texture", "AREA10/B000.GAM (the same in B200, B400 and B600)"), ("Position", "x 491, y 56, 19x40 pixels")], ["jungle-mask"], docs=("Finds in the video memory", CUT))
E("spare-pitchfork", "scenery", "Objects", "Upright pitchfork", "verified",
  "A pig's pitchfork standing straight up, next to the pigs of the Village of All Beginnings.",
  "No sprite table of the rooms that load the page uses it. It was not drawn in the recorded run.",
  [("Texture", "AREA00/B000.GAM (the same in B100 and B200)"), ("Position", "x 1008, y 120")], ["spare-pitchfork"], docs=("Finds in the video memory", CUT))
MI = "Menu and interface"
E("menu-body-words", "interface", "Status page", "Status words: Thin, Fat, Chick, Frog, Banana...", "verified",
  "Seven words drawn for the Status page of the pause menu: Thin, Fat, Chick, Frog, Banana, Missing Child and Dwarf Language. The first two describe Tomba's body, the next ones what he carries, "
  "and the last one a language he has learned.",
  "They have their frames in the menu's sprite table and their places in the menu's list of pieces, but the Status page only ever picks the four kinds of mood icon, and no slot, script or code reads the seven places. "
  "The notes that the page does show are written with the font.",
  [("Texture", "SYSTEM/A10301.000"), ("Sprite table", "SPR 0x39, frames 34, 35, 26-30"), ("List of pieces", "D0SPSUB 0x800FE8E4, positions 19, 20 and 11-15")], ["menu-body-words"], docs=("Finds in the video memory", CUT))
E("menu-body-icon", "interface", "Status page", "Body icon of the Status page", "verified",
  "A small picture of Tomba's belly and green shorts, in the same frame as the mood icons. It is the normal body of a set of three: the Japanese disc still has the fat and the thin one.",
  "The code of the Status page picks one of four mood icons (normal, laughing, crying, normal). This one is in the same sprite table, but it has no script and nothing asks for it: the list of bodies that the Japanese menu still has is gone. Frames 5 and 6 are still there too: they point at the places where the Japanese page keeps the fat and the thin body, but on the European page a grey box was drawn over them.",
  [("Texture", "SYSTEM/A10301.000 (32,8) 24x24"), ("Sprite table", "SPR 0x39, frame 4 (frames 5 and 6 for the fat and thin one)"), ("Code that picks the icon", "D0SPSUB 0x80109208 and 0x80109228")], ["menu-body-icon"], docs=("Finds in the video memory", CUT),
  purpose="The palette is the one that the Hyper PlayStation Re-mix No. 12 demo asks for (0x7852). The Japanese disc still has those colours; the European one put the browns of the wooden boards in their place, so the icon is shown with the Japanese ones.")
E("jp-menu-icons", "interface", "Status page", "The full set of body icons", "verified",
  "The Japanese menu page has six icons in a row: normal face, normal body, crying face, laughing face, fat body and thin body. The Western page kept the normal body and has a grey box over the other two. "
  "Next to them are the same words in Japanese (thin, fat, chick, frog, banana, missing child, dwarf language levels 1 to 3) and one more: tornado.",
  "The Japanese Status page draws one icon, and its table of four only holds faces, like the European one. The three bodies are in a list of their own, in this order: normal, thin, fat. "
  "The menu sets that list up and never reads it. Next to the places of the mood words there are also three places for the words normal, fat and thin, one line below the mood; nothing reads those either. "
  "In the older demo of Hyper PlayStation Re-mix No. 12 (SLPM-80167) the code of the Status page does draw the body icon and its word, but always the normal one.",
  [("Texture", "SYSTEM/A00014.000 (8,8) to (152,32)"), ("List of bodies", "DSPSUB 0x80104308"), ("Places of the words", "DSPSUB 0x80109494: normal, fat, thin at (104,208)"), ("Code that picks the face", "DSPSUB 0x800F1080, table 0x801094CC")], ["jp-menu-icons"], build="Japan (SLPS-01144)", docs=("Finds in the video memory", CUT))
E("signboard", "interface", "Labels and small drawings", "Signboard with writing", "verified",
  "A second picture of the wooden sign, with lines of writing on it.",
  "It is frame 51 of the shared effect table and has its own script, entry 1 of a list of two. The two tables that say which sign each place uses always ask for entry 0, the other one.",
  [("Texture", "SYSTEM/A00000.GAM (200,184)"), ("Sprite table", "SPR 0x34, frame 51"), ("Script list", "MAIN0 0x8001219C, entry 1"), ("Tables that choose", "0x800EED84 and 0x800FED58")], ["signboard"], docs=("Finds in the video memory", CUT))
E("turning-feather", "interface", "Labels and small drawings", "Turning feather", "verified",
  "The white feather turning round: nine drawings in two sizes, with finished scripts. The game only shows the still feather (the first picture).",
  "The feather is an item, and its list of scripts has four entries: the still feather and three more. The code that creates the item always takes the first one, so frames 160 to 168 are never drawn. Using the Charity Wings does not show them either (tried in the game).",
  [("Texture", "SYSTEM/A10003.GAM"), ("Sprite table", "SPR 0x34, frames 160-168"), ("Script list", "MAIN0 0x80012214, entries 1 to 3: 0x8001283C, 0x8001285C, 0x80012864")], ["turning-feather"], docs=("Finds in the video memory", CUT),
  purpose="The scripts change the drawing on every refresh of the screen, a whole turn in 4 of them (0.08 seconds). Nobody could follow that here, so the animations are shown 8 times slower.")
E("tomba-moves", "characters", "Tomba", "Tomba: moves he never makes", "verified",
  "Of Tomba's 358 drawings in the finished game, eleven are never shown: getting up after lying on his back, looking up while he climbs seen from behind, reaching up with one arm in the air, sitting back to spring up, and turning round in the water.",
  "Each script was looked up in every program of the disc. Those of these drawings have no pointer and no address in the code, and a recording of the game in every room never showed the drawings.",
  [("Frames", "AREA00/A004.000: 50, 51, 100, 106-108, 196 and 320-323"), ("Scripts", "MAIN0 0x80010A0C, 0x80010A3C, 0x80010CC8, 0x800110BC, 0x800115E0")], ["tomba-moves"], docs=("Finds in the video memory", CUT),
  purpose="Two more of the 358 (52 and 116) are exact copies of used drawings, and the last two are empty fillers.")
E("pal-dwarf-sheet", "characters", "Dwarves", "An older sheet of the forest dwarfs", "verified",
  "A whole page of dwarf drawings, different from the one the game uses. About half of it is the sheet of the PrePre 9 demo, moved to other places.",
  "Two files of the disc hold it, byte for byte the same. They belong to the lists that bring back the characters of the Dwarf Village and of the Dwarf Elder's Hut after the pause menu. The rest of each list is the same as the room's own pages, but this page goes to a place that both rooms leave empty: nothing of theirs is there to bring back, and no sprite table looks there.",
  [("Texture", "SYSTEM/A01800.000, and the first 256 columns of SYSTEM/A01900.000")], ["pal-dwarf-sheet"], docs=("Finds in the video memory", CUT),
  purpose="No table gives a palette for this page. The dwarfs are shown with the palette that the forest dwarfs have in the finished game, and the axes and the small white figures with the ones they have in the Dwarf Elder's Hut.")
E("loose-textures", "scenery", "Textures and loose scripts", "Loose drawings in the scenery textures", "uncertain",
  "Small pieces that sit alone among the textures of two areas: a log post and a block of tall grass (Phoenix Mountain), and a stone ring and a twig (Haunted Mansion).",
  "No room model and no sprite table that we can read touches them, and none was drawn in the recorded run. Nothing on the disc says which CLUT they had, so the colours are the closest match "
  "among those the room loads.",
  [("Phoenix Mountain", "AREA03/A002.GAM, x 499, y 1 (the log is also on pages of AREA04, 10 and 12) and x 416, y 140"), ("Haunted Mansion", "AREA04/A003.GAM, x 262, y 169 and x 603, y 237 (the same in AREA12/A003.GAM)")],
  ["loose-textures"], docs=("Finds in the video memory", CUT))
E("other-scripts", "scenery", "Textures and loose scripts", "Other animation scripts without a reference", "verified",
  "Scripts whose pictures cannot be shown, because no room that owns them loads the texture they ask for: the block of the Pipe item (AREA08), the rest of the decor scripts of the Evil Pig rooms (AREA14) "
  "and two of the Dwarf Village (AREA02).",
  "No pointer or address reaches them, and none was selected in the run-time check.",
  [("Pipe item", "X008 0x80118504, 0x8011853C"), ("AREA14", "X014 0x8012A090 and the scripts from 0x8012A60C to 0x8012A780"), ("AREA02 / 19", "X002 0x8011F2BC, 0x8011F2CC (same in X019)")],
  docs=("Unreferenced animation scripts", CUT))
E("golden-flower", "scenery", "Plants and berries", "Growing golden flower: empty frames", "verified", "Six frames of a flower that grows. The table is there, the picture is not: the rectangles are blank.",
  "The texels the frames point at are zero in every load list of AREA02.", [("Sprite table", "SPR 0x3B of AREA02, frames 27-32")], docs=("Lost", CUT))
E("event-icons", "interface", "Icons", "Event list icons that are never shown", "verified",
  "40 of the 166 icons of the event list. Among them a lightning bolt, a footprint, a pink pig, the three sisters, the green fortune teller, gears and a grey car.",
  "The list only shows the 130 events of `SUBSCREEN_EVENT_ORDER`, and only once completed. These icons belong to events outside that list, or to no event; 202 is in the list but "
  "its event is never awarded. 214, 216 and 230 are assigned to an event but still hold placeholder boxes.",
  [("Sprite table", "SPR 0x39 (AREAnn/A1nn.GAM), frame = `*ICONS[event]`, table at D0SPSUB 0x800FE974"), ("Texture", "SYSTEM/A00300.000")],
  ["event-icons", "event-icons-table"], docs=("Event icons", CUT), purpose="Which event each one belongs to is in the Events page. The wrong palettes have an explanation: the slots of several cut events were "
  "reused for the icons of other events, and the table kept the palette of the old drawing. The Japanese demo still has some of the old drawings, and there the same palettes are right: a puddle, an axe, a slot machine.")
E("item-pipe", "interface", "Icons", "The Pipe that is really a valve", "not unused",
  "The icon of the Pipe (item 64) is a round valve handle, and it is grey. It is often taken for older art, but the drawing is right: in Japanese the item is called Valve, a handy valve that does not leak. Only the English name is wrong. "
  "Lying in the game world, the same item is a copper-brown valve wheel, drawn in full colour.",
  "The grey comes from the game's own table, which gives this icon palette `0x7853`, a row of greys. We tried the ten rows that item icons use (last picture) and none gives the copper brown, so the disc has no right palette for the icon. The first picture is painted by us with the colours of the wheel in the game world.",
  [("Icon", "SYSTEM/A00300.000 cell 64"), ("Icon palette", "0x7853, VRAM (304, 481), from the game's icon table: grey"), ("Object in the world", "SPR 0x33 of AREA08 load list 2, frame 2"),
   ("Right colours", "0x7893, VRAM (304, 482), AREA08/CLUT02.GAM row 2 column 11: they fit the object only. The menu keeps another row at that place, which gives a grey icon with dark red marks"),
   ("Japanese text", "SYSTEM/DSPSUB.BIN, description of item 64")],
  ["item-pipe-painted", "item-pipe-pickup", "item-pipe", "item-pipe-rows"], docs=("Community notes, checked", CUT))

# ================================================================== items
N = "no code gives it, no room places it and no enemy or reward table drops it"
G = "Without a use"
for n, name, g, what, purpose, sure in (
    (52, "Rain Essence", "Cut from Phoenix Mountain", "It can be used in one place, AREA03 section 2 (the Lava Caves). The game then says it was used and nothing else happens.",
     "Community theory: putting out the flames of the Lava Caves. No code links the two.", "verified"),
    (57, "Torn Map 1", G, "Left half of a map.", None, "verified"), (58, "Torn Map 2", G, "Right half of a map.", None, "verified"),
    (59, "Rubber Gloves", "Masakari and Funga story", "No place to use them.", "Japanese hints talk about a dangerous electric eel, so probably the way to grab it.", "inferred"),
    (61, "Iron", "Civilization towns", "Raw iron.", "Material for the cut towns; the iron smith asks for something harder than stone.", "inferred"),
    (90, "Letter", "Three sisters", "A letter addressed to the three sisters.", "Event 140, A Letter to the Three Sisters, has a title and an icon and no code.", "inferred"),
    (91, "Wood", "Dwarf Village", "A log.", "Goes with event 18, The Dwarves' Help (ask the lumberjack dwarf for wood). It has its own sprite description for the world.", "inferred"),
    (97, "Shovel", G, "A shovel.", None, "verified"),
    (108, "Electric Eel", "Masakari and Funga story", "Its menu condition allows using it at one spot of AREA18 section 2, where nothing reacts.", "The prize of event 74, Catch the Electric Eel!, used on the "
     "generator of the cut towns by the look of the place.", "inferred"),
    (109, "Black Water", "Civilization towns", "Same menu condition as the eel: AREA18 section 2, no reaction.", "Fuel for the iron town. Event 76, The Black Water, is started only there.", "inferred"),
    (110, "Red Candy", "Candies", "No effect.", None, "verified"),
    (111, "Blue Candy", "Candies", "The use effect works: vitality +4.", "In PrePre 8 too.", "verified"), (112, "Green Candy", "Candies", "The use effect works: vitality +8.", None, "verified"),
    (113, "Black Candy", "Candies", "The use effect works: full vitality.", None, "verified"), (114, "Silver Candy", "Candies", "No effect. Only the Gold Candy (115) of Mizuno's recipe is in the game.", None, "verified"),
    (119, "Funga Leather", "Masakari and Funga story", "Drum skin; its Japanese text calls it drum material.", "Leather, tree and sap make the Funga drum.", "inferred"),
    (122, "Funga Tree", "Masakari and Funga story", "Drum wood. It has its own sprite description for the world.", None, "inferred"),
    (123, "Funga Sap", "Masakari and Funga story", "Drum glue. It has its own sprite description for the world.", None, "inferred"),
    (137, "Small Drum", "Masakari and Funga story", "The English name is just ITEM. In the world it would share the Funga Drum's sprite.", None, "verified"),
    (140, "Chief's Spear", "Masakari and Funga story", "The English name is just ITEM.", "Japanese hint of event 59: find the spear the chief lost.", "inferred"),
    (147, "Coal", "Civilization towns", "The English name is just ITEM; the Japanese one is coal.", "The coal of the cut towns' generator.", "inferred")):
    E("item-%d" % n, "items", g, name, sure, what, "In PAL " + N + ". Searched: every constant call of `addItemToInventory`, the placement records, the drop lists and the scene scripts.",
      [("Item number", "%d (0x%02X)" % (n, n)), ("Icon", "SYSTEM/A00300.000, cell %d" % n)], icon="items-unused/%d" % n, purpose=purpose, docs=("Unused items", CUT))
E("item-62", "items", "Civilization towns", "Iron Wheel", "verified", "Mends the stone gears of the Clock Tower (AREA16). The code that uses it is complete.",
  "The only code that gives it is the smith of the cut iron town (`npcSet0FSceneStep4`, I0NFO2), so it can never be obtained.", [("Item number", "62 (0x3E)"), ("Icon", "SYSTEM/A00300.000, cell 62"),
  ("Used by", "X016 `brokenStoneGearsRepair` 0x80117710")], icon="item-iron-wheel/62", docs=("Events with no PAL title", CUT))
E("item-pickups", "items", "Civilization towns", "Rubber Gloves, Iron and Iron Wheel as objects in the world", "verified",
  "The small drawings these three items would have shown when lying in the world: a pair of work gloves, a steel beam and a cog seen from above. They are on the sheet of chests and item objects that the Dwarf Village "
  "loads, beside the valve wheel of the Pipe and the coin.",
  "The beam and the cog have the same shape as the menu icons of items 61 and 62, and the gloves match item 59. The sprite tables that go with this sheet have frames for its chests and for other objects, "
  "but none for these three, and none was drawn in the recorded run. With no frame there is no CLUT for them on the disc: they are painted here with a grey one loaded in the same room, `0x784A`, like their menu icons.",
  [("Texture", "AREA02/B503.000 (the same in AREA02/B103.000 and AREA19/B103.000)"), ("Position", "gloves x 156, y 129; beam x 120, y 153; cog x 153, y 116"), ("Items", "59, 61 and 62")],
  ["item-pickups"], docs=("Finds in the video memory", CUT))
E("item-placeholders", "items", "Placeholders", "Empty item slots", "verified", "Ids 77-86 were math beads above 10 and number balls (in Japanese their use text is an error message), 107 is a letter from the 10,000 Year Old Man in Japanese, 131 is an underground maze map in Japanese, "
  "and 133 / 134 are two Chick slots whose Japanese texts say 1UP and maximum gauge +1.", "Named ITEM (133 and 134: Chick) in the PAL table, with no giver and no use.", [("Item numbers", "77-86, 107, 131, 133, 134")], docs=("Jungle (AREA10)", CUT))

# ================================================================== events
EVENTS = [
    # id, title, icon frame, group, state, note
    (6, "A Big Puddle?", 107, "Jungle", "dead", "Hearing the rumour of a big puddle at Ol' Pond. Yan tells it in PrePre 8. The place and the man who teaches Tomba to swim there are in the finished game: only this event is gone. The title is in PrePre 8 and Hyper 12, and the hint in the Japanese demo."),
    (18, "The Dwarves' Help", 115, "Dwarf Village", "dead", "The Japanese hint tells the player to have the lumberjack dwarf cut a tree. His lines survive too (see Text), and so does an item called Wood."),
    (32, "Miniature Making Trumpets", 172, "Other", "dead", "The title and its reward (1,000 or 2,000 AP) are set in the retail tables, but nothing ever starts it."),
    (45, "AP Slot Machine", 139, "Other", "dead", "The Japanese hint describes a slot machine where more AP means a better prize."),
    (52, "No Way Across...", 183, "Other", "dead", "The Japanese hint: there is no bridge, so Tomba is stuck."),
    (59, "The Chief's Favor?", 192, "Jungle", "dead", "The chief asks Tomba to find the spear he lost. The Chief's Spear (item 140) is on the disc."),
    (60, "Masakari Language", None, "Jungle", "dead", "In Japanese the title is Suck Up the Words! II: Tomba would learn the Masakari language by biting."),
    (61, "The Masakari Secret", 194, "Jungle", "town", "The Japanese hint only says to solve the Masakari's secret. A resident of the cut stone town checks whether it is done."),
    (67, "Decipher? The Graffiti Rock", 197, "Other", "dead", "The player had to work out the numbers on the graffiti rocks (see Sprites, plaques and maze tiles)."),
    (74, "Catch the Electric Eel!", 199, "Jungle", "dead", "The Japanese hint warns that the electric eel is dangerous. The item Electric Eel (108) would be the prize."),
    (76, "The Black Water", 201, "Civilization towns", "town", "Started only in the cut iron town, completed nowhere. The English title is on the disc (string 90) but not linked."),
    (77, "The Civilization Machine", 202, "Civilization towns", "partly", "Completed by a direct write in the 10,000 Year Old Man's scene (X017 0x80119250), without an award, so its icon never shows."),
    (83, "The Rusty Steel Car", 253, "Civilization towns", "dead", "The English title is on the disc (string 126) but not linked."),
    (89, "The Green Fortune Teller", 227, "Civilization towns", "dead", "The red and the blue ones are in the game. The green one lived in the cut wood town."),
    (94, "Let's Get Along", 159, "Civilization towns", "dead", "The Japanese hint: do not compete, get along. It fits the rivalry between the peoples of the three towns."),
    (95, "The Wood Village's Big Rock", 230, "Civilization towns", "dead", "In the Japanese title a big rock blocks the way near the wood town. Its icon is still a placeholder."),
    (96, "The Unfinished Bridge...", 213, "Civilization towns", "dead", "Only the title is left."),
    (97, "The Stopped Clock Tower", 214, "Civilization towns", "town", "Started in the cut stone town; completed at the Clock Tower's gears with the Iron Wheel, which nobody can get."),
    (98, "An Unbreakable Gear?", 210, "Civilization towns", "town", "Started by looking at the broken gears of the Clock Tower; completed by the cut iron town's smith."),
    (99, "Where's the Material!?", 216, "Civilization towns", "town", "Started only in the cut iron town, completed nowhere."),
    (100, "The Iron Keyhole", 209, "Civilization towns", "dead", "Only the title is left. It is taken for a locked door of the Iron Castle, but no door was found."),
    (138, "Catch Me If You Can", None, "Three sisters", "dead", "One of the three events of the three sisters. Only the title is left."),
    (139, "Three Sisters' Hide and Seek", None, "Three sisters", "dead", "One of the three events of the three sisters. Only the title is left."),
    (140, "A Letter to the Three Sisters", 226, "Three sisters", "dead", "The Letter (item 90) is addressed to them."),
    (184, "Am I a Bad Kid?", 193, "Jungle", "dead", "Fits the Funga chief's judgement speech."),
    (186, "The Masakari Village?", 203, "Jungle", "dead", "Only the title is left. No Masakari settlement was found on the disc."),
]
STATE = {"dead": ("verified", "Nothing starts, completes or reads this number: not in the code, the room data or the scene scripts, in PAL, USA, Japan or any of the demos."),
         "town": ("verified", "The code that uses it is in the cut Civilization towns, which cannot be entered."),
         "partly": ("verified", "Partly alive: see above.")}
# frame of the event's original icon in the Japanese demo
DEMO_ICON = {6: 79, 18: 87, 32: 144, 45: 111, 60: 112}
# icon frame -> the event that uses the same drawing in the game; the cut event's own drawing was overwritten
TAKEN = {107: "Underground Treasure", 172: "What the Witch Lost...", 183: "Power Up for Tools?!", 192: "Take Out", 193: "Seven Friends", 194: "The 8th Evil Pig Bag?", 197: "The Flower Tower",
         199: "Healing Herbs for Baron", 203: "Delicious Knowledge Fruit", 209: "Take Two of These", 159: "The Mouse Pig Bag"}
SAME = {115: "The Rusty Steel Car", 139: "an icon that no event uses", 210: "an icon that no event uses", 213: "The Civilization Machine"}


def icon_note(n, fr):
    """What is known about the drawing in a cut event's icon slot."""
    old = "The original icon is still in the Japanese demo (shown first). " if n in DEMO_ICON else ""
    if fr in TAKEN:
        return old + "The slot of this event now holds the icon of another event, %s%s." % (TAKEN[fr], "" if n in DEMO_ICON else ", so its own drawing is lost")
    if fr in SAME:
        return old + "The slot of this event now holds the same drawing as %s%s." % (SAME[fr], "" if n in DEMO_ICON else ", so it may not be its own icon")
    return old or None


for n, title, fr, g, st, note in EVENTS:
    E("event-%d" % n, "events", g, title, STATE[st][0], note or "Only the number, the title and the Japanese hint are left.", STATE[st][1],
      [("Event number", "%d (flag byte 0x%08X)" % (n, 0x8009CDA4 + n))] + ([("Icon", "frame %d" % fr)] if fr else []),
      icon=([("event-icons-jpdemo/%d" % DEMO_ICON[n], "Original icon, Japanese demo")] if n in DEMO_ICON else [])
      + ([("event-icons/%d" % fr, "In the slot now" if n in DEMO_ICON or fr in TAKEN or fr in SAME else "Icon")] if fr else []), purpose=icon_note(n, fr), docs=("where each one is started", "../../notes/secrets.md"))
# Numbers without a title in any final version.  (number, title in PrePre 8 at the same place of the list, European hint, Japanese hint if it says more, icon frame, level, theory, related)
UNTITLED = [
    (75, "Incident! Find the Culprit!", "Find the stolen Evil Pig Bag.", None, 200, "disc", "A theft: somebody takes one of the Evil Pig Bags and Tomba has to find the culprit. The icon is a footprint, the clue to follow.", ()),
    (91, "Pig Town", "Those who are too light will float into the air.", None, None, "guess", "PrePre 8 calls it Pig Town, a place that is on no disc. The hint about weight goes better with events 136 and 137, so the number may have changed hands.", ("event-109", "event-136", "event-137", "pig-island")),
    (106, "The Forest Guide", "Who's the fastest of them all?", "I won't lose a footrace!", None, "guess", "A race on foot, perhaps against the forest guide of the old title.", ()),
    (109, "The Pig Glasses of Pig Town", "Glasses that see through everything and anything.", None, None, "disc", "An item: glasses from Pig Town that see through anything. Neither the glasses nor the town are on the disc.", ("event-91", "pig-island")),
    (117, "Where's the Tunnel?", "Where does the new road lead...", None, None, "disc", "Finding a tunnel that opens a new road. Nothing says which tunnel.", ()),
    (122, "Treasure of the Sea Folk", "Find the thief's treasures!!", "Let's find the pirates' treasure!!", 249, "disc", "A treasure hunt at sea: pirates in Japanese, a thief in English. The icon is a heap of gold. "
     "PrePre 8 has more sea titles that came to nothing: How to Cross the Sea (149), Save the Mermaid King (154) and Where the Undersea Passage Leads (155).", ("event-empty",)),
    (130, "Careful! Fall and You Die", None, "Make up your mind and cross!", None, "disc", "A dangerous crossing, where a fall means death. The place is not known.", ("event-52",)),
    (136, "Heavy to the Earth, Light to the Sky", None, "Does weight decide the way?", None, "disc", "A place where weight decides the way: the heavy go down, the light go up to the sky. Event 137, in the clouds, comes right after it, and the hint of event 91 says that the light ones float.", ("event-91", "event-137")),
    (137, "What's Inside the Cloud", None, "Somebody important in the clouds!?", None, "disc", "Somebody important lives in the clouds. Event 136, just before it, looks like the way up.", ("event-136", "event-91")),
    (143, "The Crystal Cave", "Three towns come together when the spell is broken.", "The magic fades and the three towns become one.", 205, "disc", "The happy end of the Civilization towns: the spell breaks and the wood, stone and iron towns become one. In June 1997 the number was a crystal cave, so it was given a new meaning later.", ("event-94", "town-11", "town-16", "town-17", "town-18")),
    (165, "Grand Finale 1", "We are all happy now!", "Before you know it, everyone is happy!", None, "disc", "The ending was going to count as an event. PrePre 8 has three in a row: Grand Finale 1, 2 and 3.", ()),
    (198, None, None, "A terrible worry that I can't tell anybody...", None, "guess", "Somebody with a secret problem. The list of PrePre 8 is shorter, so this event was thought of after June 1997.", ("event-199",)),
    (199, None, None, "The precious thing I was keeping, lost again.", None, "guess", "An errand for somebody who loses, once more, what others left in their care. Added after June 1997, like 198.", ("event-198",)),
]
for n, old, en, jp, fr, level, text, see in UNTITLED:
    E("event-%d" % n, "events", "No title, but a hint", "Event %d%s" % (n, ": %s" % old if old else ""), "verified",
      "No final version has a title for it. %s" % ("The name shown here is the one in the PrePre 8 demo, June 1997. " if old else "")
      + ("Hint in the European game: \"%s\"%s" % (en, " In Japanese: \"%s\"" % jp if jp else "") if en else "The hint is only in the Japanese game: \"%s\" The European game has dots in its place." % jp),
      STATE["dead"][1], [("Event number", "%d (flag byte 0x%08X)" % (n, 0x8009CDA4 + n))] + ([("Icon", "frame %d" % fr)] if fr else []), icon="event-icons/%d" % fr if fr else None,
      docs=("PrePre 8 events", "../PREPRE8_EVENTS.md"), purpose="The slot of this event now holds the icon of another event, Seaweed for Your Health, so its own drawing is lost." if fr == 205 else None)
BLANK = [(48, "Joe of the Points?"), (66, "The Stolen Island Picture Book"), (68, "Secret of the Island, Part 1"), (69, "Secret of the Island, Part 2"), (70, "Secret of the Island, Part 3"),
         (71, "Secret of the Island, Part 4"), (72, "Secret of the Island, Part 5"), (84, "I Want Light"), (92, "The House of White Smoke"), (93, "Let's Learn the Language! III"), (101, "How Do I Get It?"),
         (107, "Tasty Fruit, Nasty Fruit"), (108, "Challenge! The Great Tree of Courage"), (110, "The King's True Nature"), (131, "What's in the Shrine?"), (141, "When the Snow Falls..."),
         (142, "Riddle of the Poison Cave"), (147, "I Have to Stop the Water!"), (148, "The Tower Keeper"), (149, "How to Cross the Sea"), (152, "Find the Glowing Stone"), (154, "Save the Mermaid King"),
         (155, "Where the Undersea Passage Leads"), (158, "The Golden Corridor"), (162, "Riddle of the Graffiti Floor"), (163, "The Hidden Entrance")] + [(n, None) for n in range(192, 198)]
E("event-empty", "events", "Numbers with nothing left", "%d event numbers with neither title nor hint" % len(BLANK), "verified",
  "Empty numbers: no title, no icon, and dots instead of a hint. None of them is a hidden flag. For %d of them the PrePre 8 demo, June 1997, still has the title that was planned." % sum(1 for _, t in BLANK if t),
  "Checked one by one in the European game: every call that starts, completes or reads an event, every direct access to the flags, the nine scene scripts and the tables that hold event numbers. Nothing touches any of them, "
  "and the same search does find every event that the game uses. The code of the American and Japanese games, the beta and the demos does not name them either.",
  [("Flag bytes", "0x8009CDA4 plus the number"), ("Titles", "PrePre 8, TOMBA.EXE; its list is numbered one higher")], docs=("PrePre 8 events", "../PREPRE8_EVENTS.md"),
  table=(("Number", "Title planned in June 1997"), [(str(n), t or "None: the demo's list is shorter") for n, t in BLANK]))

# ================================================================== rooms
V = "Civilization towns"
for i, a, name, n in ((11, "0x0D", "Wood town (Lumberjack Town)", 12), (16, "0x0E", "Stone town (Stonetown)", 14), (17, "0x0F", "Iron town (Iron Town)", 16)):
    E("town-%d" % i, "rooms", V, name, "verified",
      "An overhead village with residents who patrol, talk and react to events. The code, dialogue and residents' positions are complete.",
      "Section 0 of AREA%d has an empty load list, and the map, sprite and palette files it needs are on no disc we have. Entering it from the debug menu crashes the game." % i,
      [("Room", "AREA%d section 0" % i), ("Code", "SYSTEM/I0NFO2.BIN, NPC set %s" % a), ("Text", "MFNT%d0" % i)],
      docs=("Civilization towns", CIV))
E("town-18", "rooms", V, "The reunited town of the Village of Civilization", "verified", "An overhead square where the three peoples would live together. It never got past test data: ten figures without patrols or props, and a routine that only flips through their poses while a button is held.",
  "Section 0 of AREA18 has an empty load list, and the dialogue written for it (complete in Japanese) has no caller.", [("Room", "AREA18 section 0"), ("Code", "I0NFO2, NPC set 0x10; `topdownA18ActorHandler` 0x800F548C")], docs=("AREA18 section 0", CIV),
  purpose="Its ten figures stand exactly where the residents are in the movie MOVIE/BUNMEI.STR.")
E("civ-map", "rooms", V, "Where the three towns stood: the Village of Civilization on the world map", "not unused",
  "The world map that every player sees still shows the three towns as walled enclosures with six sides, side by side: the stone town in the west, the wood town in the east and the iron town in the south, next to the lake. "
  "The iron town touches both of the others, and the Y Crossing is at the joint between stone and wood.",
  "The menu names the point of each enclosure: Clock Tower for the stone one, Lumberjack Factory for the wooden one and Iron Castle for the iron one. The points are the same in the Japanese, American and European games. Only the drawing changed.",
  [("Points", "36 Y Crossing, 37 Clock Tower, 38 Iron Castle, 39 Lumberjack Factory"), ("Stone town", "grey stone wall; a large light grey shape, round or square, in the south-west corner. In the Japanese map the wall is open or very low on that side"),
   ("Wood town", "brown wall, which the Japanese map shows from outside as tall upright planks; yellow houses in the west and a large round red roof in the east"),
   ("Iron town", "a double wall around a castle with two wings, the same on both sides; in the Western map a straight path runs from the castle to the south end")], ["civ-map"], build="Japan (SLPS-01144)",
  purpose="The drawing is small: each town is about 45 pixels wide, so single houses cannot be told apart. The movie BUNMEI.STR shows a straight south front with a round gate in the iron town, while the Western map ends in a corner there")
P = "Place names"
E("name-towns", "rooms", P, "Save-list names of rooms that cannot be played", "verified", "Lumberjack Town, Stonestown, Iron Town and, for area 15, Village of All Beginnings (question marks in the Japanese version).",
  "The save list looks names up by area and section. These sections cannot be entered; checked by forcing a save in every room that loads.", [("Table", "SYSTEM/D0SPSUB2.BIN `MEMCARD_LOCATION_STRINGS`")],
  docs=("Place names of the save list", CUT))
HY = "Hyper PlayStation Re-mix No. 12 (SLPM-80167)"
BANK = [("Hyper Re-mix No. 12 (24 September 1997)", "SYSTEM/DSPSUB.BIN +0x4BA2 on, letters in SYS012.000"), ("PrePre Vol. 9 (20 October 1997)", "DSPSUB.BIN +0x77F2 on, letters in A00012.000"),
        ("Japanese demo, Taikenban Vol. 2 (10 October 1997), Dengeki D5 (13 October 1997)", "SYSTEM/DSPSUB.BIN +0x83EE on, letters in A00012.000")]
NO = "None"
# number of the name: (what matches it in the finished Japanese game, where it could have ended up)
FINAL = {
    45: (NO, "Deep Jungle (ジャングル奥地)"),
    46: ("The event The Ancient Village (いにしえの村) of PrePre 8 is now called Trick Village (からくり村)", "Deep Jungle, perhaps as part of Trick Village"),
    48: (NO, "Unknown. The list has it between the Deep Jungle and the Land of Civilization"),
    50: ("The second place of the Land of Civilization is now 三叉路, Y Crossing", "Y Crossing"),
    51: (NO, "Land of Civilization (文明の国)"),
    52: ("None: the Iron Castle (鉄の城) is another name of the same list", "Land of Civilization (文明の国)"),
    53: (NO, "Unknown"),
    54: (NO, "Unknown"),
    55: ("Pig Island (ブタ島) and the Evil Pig Areas (魔ブタエリア) are the only places of pigs", "Pig Island, perhaps the island of No. 63"),
    61: ("None by name. A dialogue speaks of a machine room (キカイ室) in the Iron Castle", "Iron Town or the Iron Castle: the list has it between the two"),
    63: ("None by name. The Japanese world map has an island with the shape of a pig's head: see The pig's head island of the Japanese map", "That island, on one of its two ears"),
    64: ("The green top of the island of No. 63", "That island, on top of the head"),
    65: ("None: the tree of the Noble Tree Hill (老木の丘) is one of wisdom, and it already had an event of its own", "The island of No. 63"),
    66: ("None: the Million Tower (ミリオンの塔) is another name of the same list", "The island of No. 63, at the snout"),
    67: ("The cave that is the mouth of the island of No. 63", "That island, at the mouth"),
    68: (NO, "The sea between the west coast and the island of No. 63, or the Sea of the Mermaid (人魚の海)"),
    70: ("The Witch's Hut (魔女の小屋) is there, as a single room", "Under the Witch's Hut"),
    74: ("The treasury (宝物庫): see No. 92", "Underground Maze (森の地下迷宮)"),
    82: (NO, "The same as No. 48"),
    84: (NO, "Unknown"),
    85: ("The same as No. 55", "Pig Island"),
    86: ("Its towns, the workshop, the Clock Tower and the Iron Castle are all there with the same names, in the Land of Civilization (文明の国)", "Land of Civilization"),
    87: ("None by name. Its drawing and its map point are still there: see The pig's head island of the Japanese map", "The island in the sea west of the Village of All Beginnings"),
    92: ("The event Find El Dorado is now Find the Treasury (夢？幻？宝物庫を探せ), and a digger says that a legendary treasury lies under the maze", "Underground Maze (森の地下迷宮)"),
    100: (NO, "Unknown"),
}


def lost_rows():
    """The place names that the finished game does not have: number, Japanese, reading, meaning, match, possible final location, offsets in the three menu programs."""
    return [[str(n), r[0] + (" (男気の大樹 in Hyper 12 and PrePre 9)" if n == 65 else ""), r[1], r[2], FINAL[n][0], FINAL[n][1], "+0x%X, +0x%X, +0x%X" % tuple(r[4:])]
            for n, r in enumerate(PLACES, 1) if r[3].startswith("Lost")]


E("lost-places", "rooms", P, "The lost places: names planned in September 1997", "dropped",
  "The menus of five Japanese demos carry the list of place names of the whole game, written before it was finished: 75 places, then the 25 regions they belong to. These are the names that the finished game does not have: a laboratory, a frozen village, "
  "a library, El Dorado, an island with places named after the parts of a head. The Japanese is exactly what the discs say. The translation is ours, because the demos were never translated.",
  "The names are in the menu program of each demo, as codes of the letters of its font, and were read by drawing them. Nothing in those programs points at any of the names of this table, so no demo ever shows them: their lists only reach the first areas, up to "
  "Baby Village and the mansion. The lists of places of the finished Japanese game do not have them, and no dialogue of that game names them. No room of theirs is known on any disc.",
  BANK, ["demo-places"], build=HY,
  table=(["No.", "Original", "Reading", "Meaning", "Match in the finished Japanese game", "Possible final location", "Offset in Hyper 12, in PrePre 9 and in the other three"], lost_rows()),
  purpose="Three names need a remark. No. 65, the Great Tree of Courage, is 男気の大樹 (Otokogi no Taiju, Great Tree of Manly Spirit) in Hyper 12 and PrePre 9, and 勇気の大樹 in the other three. No. 74 is spelled 黄金卿 on the discs, with the character for a lord "
  "instead of the one for a land, and the region, No. 92, has it right: a slip. 黄金郷 is literally Golden Land, and it is the usual Japanese name of El Dorado. No. 45 to 75 are places and No. 82 to 100 are regions. The possible final locations come from comparing the names with the place lists, the event titles and the dialogues of the finished Japanese game, "
  "and from the neighbours of each name in the list. The discs do not say them")
E("remote-island", "rooms", P, "The pig's head island of the Japanese map", "verified",
  "The world map of the Japanese game has an island in the western sea that nobody can visit, with the shape of a pig's head: two ears, a forest on top, a snout and a cave for a mouth. The American and European games have plain sea there. "
  "It is the island that Tomba sees from the Watch Tower in the event Look and See?!, in every version: first alone in the mist, and, for a player who goes back to the viewpoint once Source of Evil Magic has begun, with two pigs rowing a boat full of gold. Nothing in the game asks for that second look, so it is easy to miss. "
  "The lists of the demos have a region called Remote Island (離れ島) whose places are the Shrine of the Ear, the Forest of the Head, the Great Tree of Courage, the Tower of the Nose and the Cave of the Mouth.",
  "The drawing was put next to the two movies of the event: same ears, same trees on top, same snout and mouth. The two map pictures were compared and the Japanese one was opened in the running game, with every area marked as visited. The menu program joins 42 points of the land with 47 roads, and has four more to bend the road along the coast. One last point, number 41, lies in the middle of the island. "
  "It has an empty list of roads and no road of the map ends at it, so the hand can never get there. The prototype of February 1998, the American game and the European game have no island, but they keep the same point, in the empty sea.",
  [("Movies", "MOVIE/NOZOITE1.STR and NOZOITE2.STR, on every finished disc. The code of AREA01 section 3 picks one by the progress of Source of Evil Magic"), ("Drawing", "SYSTEM/A00024.000, x 16 to 55, y 78 to 116, palette A00025.000, on the model SUBMAP.WMD"), ("Point 41", "SYSTEM/DSPSUB.BIN +0x1955C: x -269, height -974, z -40"), ("The same point in the American game", "SYSTEM/DSPSUB.BIN +0x152A4")],
  ["remote-island"], build="Japan (SLPS-01144)")
E("lost-places-events", "rooms", P, "The lost places in the event titles", "dropped",
  "The list of events of PrePre Vol. 8, three months older, already names some of the lost places. The first rows name the place itself. In the rows marked as a guess only the subject is the same.",
  "Compared with the 169 event titles of PrePre Vol. 8 and with the event hints of Dengeki D5. The numbers are those of the finished game, one less than in the list of PrePre 8. None of them can be played on any disc, except Underground Treasure, which kept its place in the list with another treasure.",
  [("Event titles", "PrePre Vol. 8, TOMBA.EXE, list of 169 titles"), ("Hints", "Dengeki D5, SYSTEM/A00014.000")], build="PrePre Vol. 8 (PCPX-96084)",
  table=(["Place", "Event", "Original title", "Meaning", "How sure"], [
      ["Pig Town (ブタの町)", "91", "ブタの町", "Pig Town", "Same name"],
      ["Pig Town (ブタの町)", "109", "ブタの町のブタメガネ", "The Pig Glasses of Pig Town. Hint of D5: glasses that see through anything", "Same name"],
      ["Great Tree of Courage (勇気の大樹)", "108", "挑戦!勇気の大樹", "Challenge! The Great Tree of Courage", "Same name"],
      ["Poison Cave (毒々洞窟)", "142", "毒毒どうくつのナゾ", "Riddle of the Poison Cave", "Same name, other spelling"],
      ["Undersea Passage (海底通路)", "155", "海底通路の行き先", "Where the Undersea Passage Leads", "Same name"],
      ["El Dorado (黄金郷)", "161", "夢?幻?黄金郷を探せ", "Dream? Illusion? Find El Dorado. In the finished game it is Underground Treasure, and the word became 宝物庫, treasury", "Same name"],
      ["Trick Fort (からくり砦), now Trick Village", "139", "からくり砦の3姉妹", "The Three Sisters of the Trick Fort", "Same name"],
      ["Civilization (文明)", "77", "文明のキカイ", "The Civilization Machine", "Same word"],
      ["Town of the Wood People (木人の町)", "95", "木人の村の大岩", "The Big Rock of the Wood People's Village", "Same people; village, not town"],
      ["Remote Island (離れ島)", "68 to 72", "島のヒミツその1 to その5", "Secret of the Island, Parts 1 to 5. Its places: ear, head, tree, nose and mouth", "Guess"],
      ["Remote Island (離れ島)", "66", "盗まれた島の絵本", "The Stolen Picture Book of the Island", "Guess"],
      ["Shrine of the Ear (耳のほこら)", "131", "ほこらの中に何がある?", "What's in the Shrine?", "Guess: the only shrine of the list"],
      ["Tower of the Nose (鼻の塔)", "148", "塔のもりびと", "The Keeper of the Tower. It may be the Million Tower instead", "Guess"],
      ["Land Without Light (光のない国)", "84", "光がほしい", "I Want Light", "Guess"],
      ["Frozen Village (凍り付いた村)", "86, 87, 88", "寒い!裸? / 溶かす、溶ければ… / 雪玉ゴロゴロその先は…", "Cold! Naked? / Melt It, and If It Melts... / Where the Rolling Snowball Goes... Hints of D5: melt it, and a path appears; become a snowball and roll down", "Guess"],
      ["Castle (城)", "83", "お城の食事会", "The Castle Banquet. Hint of D5: there is plenty to eat at the banquet", "Guess"]]),
  purpose="No event title names the Laboratory, the Library, the Forgotten Village, the Witch's Basement, the Forest of the Head, the Cave of the Mouth, the Land of the Craftsmen or the Land of Everlasting Spring")
E("demo-place-list", "rooms", P, "The whole list of places of the demos", "dropped",
  "The 100 names in the order of the discs, with what the finished Japanese game calls each place. Numbers 1 to 75 are places, 76 to 100 are regions. Numbers 94 to 99 repeat the first six regions, most likely as they are once their Evil Pig is caught.",
  "Compared with the save list and the menu lists of the finished Japanese game. A place counts as renamed when it has the same position among its neighbours.",
  BANK, build=HY,
  table=(["No.", "Original", "Reading", "Meaning", "In the finished Japanese game"], [[str(n), r[0], r[1], r[2], "Same name" if r[3] == "=" else r[3]] for n, r in enumerate(PLACES, 1)]))
E("pig-island", "rooms", P, "Pig Island", "verified", "Outer Walls of Pig Island is the save-list name of the top of the Flower Tower, and the same file has a plain Pig Island too.",
  "The tower's top has no save sign, so the name cannot show in normal play. No dialogue mentions an island. The Japanese save screen says Pig Island too.",
  [("Room", "AREA13 section 0"), ("Table", "SYSTEM/D0SPSUB2.BIN")], docs=("The Flower Tower area", CUT))
E("name-mismatch", "rooms", P, "Names that do not match their room", "verified", "The ending's hut would show Evil Pig Area One, and the beach with the cave (AREA09 section 1) shows Mansion.",
  "Checked on screen by forcing a save there. The first happens because area 13 has a single name and the index runs into area 14's list.", [("Rooms", "13:1 and 9:1")], docs=("Place names of the save list", CUT))
E("funga-stage", "rooms", "Closed areas", "The Funga stage behind the palisade", "verified",
  "On the hill of the Noble Tree the path ends at a palisade with a round emblem. Behind it there is a finished place: ground to walk on, torches, drums to bounce on and a straw stand.",
  "The gate never opens (nothing moves its object) and the camera stops before it, at 1,038; the ground goes on to 1,920. The torches and drums are placed objects of the room.",
  [("Room", "AREA10 section 2, x 1,300 to 1,920"), ("Gate", "layer 4 type 7 subtype 2 at (1288, -187, 180)")], docs=("Funga stage", "../STATUS.md"),
  purpose="The chief's drawings and animations are loaded in this same room (see Sprites), so this is most likely where he was to be met.")
O = "Objects and routes"
E("caterpillar-route", "rooms", O, "The green caterpillar's first route", "verified", "On Wobbly Wharf the caterpillars loop for ever on two lanes. An older routine makes a single trip instead: down from the tree, right, turn, left, and then stop for good.",
  "`segmentedCrawlerWander` has no reference in PAL, USA or Japan. Its limits are the same as those of the live routine, so it was written for the same room.",
  [("Code", "X001 0x801334DC, 1,352 bytes"), ("Room", "AREA01 section 2")], docs=("Unused patrol routes", CUT))
E("flower-seeker-walk", "rooms", O, "The flower-tears seeker leaves", "verified", "The visitor who looks for Flower Tears paces up and down in the game. An unused routine makes them walk off to the left and vanish.",
  "`flowerTearsSeekerWalkOff` has no reference in PAL, USA or Japan.", [("Code", "X009 0x80128B4C, 248 bytes")], docs=("Unused patrol routes", CUT))
E("seven-friends-fly", "rooms", O, "One of the Seven Friends flies away", "verified", "Waits, rises out of the screen and is removed.", "`sevenFriendsMemberFlyUp` has no reference in PAL, USA or Japan.",
  [("Code", "X002 0x80119088, 240 bytes")], docs=("Unused patrol routes", CUT))
for _e in ENTRIES:       # what the towns looked like: the only pictures of them are in a movie
    _e["pics"] += {"town-11": ["still-wood"], "town-16": ["still-stone"], "town-17": ["still-iron"], "town-18": ["still-united"]}.get(_e["id"], [])
E("town-patrols", "rooms", O, "Patrol boxes of the cut towns", "verified", "Vertical, horizontal and diagonal walks for the towns' residents. Of all these overhead patrols only one runs in the game, in the purified Hidden Village.",
  "They hang from the NPC sets of rooms that cannot be entered.", [("Code", "I0NFO2, sets 0x0D, 0x0E, 0x0F")], docs=("Unused patrol routes", CUT))
E("unplaced-slots", "rooms", O, "Object types no room places", "verified", "Layer 4 type 8 and layer 8 type 7 are empty handlers. Layer 2 type 0x30 draws scenery of the overhead towns.",
  "All 6,533 placement records were compared with the handler tables, and no code creates these types.", [("Tables", "MAIN0 handler tables")], docs=("Object handler slots", CUT))
E("water-level", "rooms", O, "An older water surface for the jungle", "inferred", "An object that would set the water level, push the current and bring a swimming Tomba back to the surface.",
  "`updateWaterCurrent` and its two helpers have no reference in PAL or Japan. The player's own code now does the same job with other heights, so it reads as an earlier version.",
  [("Code", "X010 0x8012E9E0, 388 bytes")], docs=("Zombie sweep", CUT))
E("woodcutter", "rooms", O, "The chopping dwarf nobody can reach", "verified", "At the top left of the Dwarf Village a dwarf chops wood while one event is done and another is not. He is drawn, but he stands inside solid cells 40 to 56 units from the nearest walkable spot.",
  "The scene script prepares a line for him (he offers to cut trees), but the talk code has no case for that villager.", [("Script", "AREA15/0200.WSS object 16"), ("Room", "AREA02 section 0, position (8, 154)")],
  docs=("The village woodcutter", CUT), purpose="Event 18, The Dwarves' Help.")

# ================================================================== text
def L(id, group, title, ref, what, evidence, sure="verified", **k):
    """Adds a text entry."""
    E(id, "text", group, title, sure, what, evidence, [("Text bank", ref)], docs=k.pop("docs", ("Dialogue", CUT)), **k)


NC = "No call in the area's code, tables or scene scripts reaches these lines."
L("chief-speech", "Cut scenes", "The Funga chief's judgement", "MFNT100 group 2, lines 11-18 (AREA10)",
  "He judges whether Tomba hurt his people. Good: he would dance if he had a Funga drum. Bad: he reads his fate and, if he was good, forgives him. Two copies are in the Masakari tongue, as gibberish, for a Tomba who does not speak it yet.",
  "No static call reaches them. The computed calls of X010 resolve to other lines and the nine scene scripts do not use them.", docs=("Jungle (AREA10)", CUT))
L("graffiti-lines", "Cut scenes", "Hints about the graffiti rocks", "MFNT160 group 2, lines 3-4 (AREA16); MFNT020 group 6, line 16",
  "A villager has seen a rock with odd dots and lines, and says there are six and that a dot is 1 and a bar is 5, in base twenty. The digger's hint about a contraption guarding the treasure is only in Japanese; PAL has \"···???\".",
  "No reference in X016. The digger's code shows lines 15 and 17 and skips 16 in every version.", docs=("Tunnel glyph sheet", CUT))
L("woodcutter-lines", "Cut scenes", "The lumberjack dwarf's offer", "MFNT020 group 2, lines 54-56", "Japanese only: dwarves are good at cutting trees; do you want one cut?; stand back. PAL has rows of exclamation marks.",
  "Line 54 is prepared for a villager whose talk code is missing; nothing reaches 55 and 56.", docs=("The village woodcutter", CUT))
L("thief-wire", "Cut scenes", "The thief's wire", "MFNT020 group 8, lines 0-2", "\"The thief's wire broke!\" and \"It sounds like something moved...\", written as boxes of dialogue.",
  NC + " The finished game does say that the wire broke, but with a notice of its own, not with these lines.")
L("digger-lines", "Cut scenes", "The digger dwarf finishes the tunnel", "MFNT020 group 6, lines 11, 18, 19", "He asks about an invincible wire, announces that the path is clear and says he deserves a pat on the back.",
  "`tunnelActorOpenDialogue` opens lines 0-10, 12, 15 and 17 only.")
L("friends-lines", "Cut scenes", "Being pushed back", "MFNT020 groups 3, 4 and 6 (AREA02)", "Short shouts such as \"We're being pushed back!\" and \"Big brother... hurry!\"", "X002 calls only groups 2, 3 (lines 0-4), 7 and 9.")
L("lunch-lines", "Cut scenes", "Yan's lunch in the Hidden Village", "MFNT190 group 3, lines 7-8", "Yan recognises his father's basket, or notices that Tomba ate the lunch, in the Hidden Village.",
  "The finished game has this same talk in two other places where Yan hides, the forest of the dwarfs and the Haunted Mansion. The two functions that talk for AREA19 use lines 4, 6 and 10-13.")
L("iron-found", "Cut scenes", "\"Found me again, eh?\"", "MFNT170 group 4, line 0", "Somebody in the cut iron town who hides from Tomba.", NC)
L("boatman", "Cut scenes", "The boatman's three extra lines", "MFNT000 lines 162-164", "He goes on talking about the Mushroom Forest beach.",
  "`a00Variant0EventScene` moves on without opening the box; the Japanese version does the same.", docs=("Study of the cut content", CUT))
W = "Signs and boards"
L("motocross", W, "Dirt motocross race sign", "MFNT000 line 165", "\"DIRT MOTOCROSS RACE  Let's challenge it!!\"", "No sign of the table maps to it. Motocross Course is also an event title in PrePre 8.", docs=("Possible", CUT))
L("baccus-letter", W, "Letter in Baccus Village", "MFNT030 line 208", "A letter meant to be read like a sign.", "The sign table has it as kind 27, and no room places that kind.", docs=("Study of the cut content", CUT))
L("baccus-board", W, "The mouse is found (notice board of Baccus Village)", "MFNT050 group 1, line 6", "\"CONGRATULATIONS! Thanks to everyone's help, the baby mouse has been found. Thank you all. Baccus Village, Town Hall\"",
  "The notice board of Central Park shows two notices, the missing mouse and the adventurer wanted. This third one is in no entry of the sign table.", docs=("Study of the cut content", CUT))
L("save-names", W, "Save signs that no room has", "MFNT010 line (1,4), MFNT020 (1,2), MFNT060 (1,0), MFNT190 (1,0..2)", "Mushroom Forest, Dwarf Elder's Hut, The Mermaid's Singing Rock, Hidden Village and Dwarf Village.",
  "No sign object with those texts is placed.")
L("leaf-slider", W, "Leaf Slider sign", "MFNT010 line (1,5)", "The name of a place.", "Only in entries of the sign table that no room places.")
L("button-hints", W, "Tutorial signs for other button layouts", "MFNT000 group 1, lines 8, 10, 14, 15, 21, 22, 24-29", "Variants of the hints on the first island.", "The table by button layout never selects them.", docs=("Possible", CUT))
L("jp-only", "Japanese only", "Not enough potential", "MFNT030 JP 174; MFNT100 JP 171", "A message for when Tomba lacks the potential, his level of fire, water or another power, to do something. It is in the texts of Phoenix Mountain and the jungle.",
  "No call of the Japanese program shows it. The European game has filler in its place.", docs=("JP-only text survey", CUT), build="Japan (SLPS-01144)")
L("civ-lines", "Cut scenes", "Dialogue of the Civilization towns", "MFNT110, 160, 170, 180", "Residents of the wood, stone and iron towns: gears, a generator, a lift that does not move, rivalry between the peoples.",
  "Called by the towns' code, which never runs. Many lines are placeholders in PAL and complete in Japanese.", docs=("Civilization towns", CIV))
L("place-holders", "Filler", "Placeholder lines", "MFNT020, 030, 110, 130, 140, 170", "Rows of dots and question marks that hold a line's place.", "They have no content; listed so that nobody searches for them again.")

# ================================================================== sound
SONGS = [
    ("SND0000.WVD", "Village of All Beginnings (AREA00)"), ("SND001_.WVD", "Forest of 100 Flowers (AREA01)"), ("SND0003.WVD", "The wise men's huts"),
    ("SND0023.WVD", "Dwarf Village, underground maze (AREA02)"), ("SND0030.WVD", "Phoenix Mountain (AREA03)"), ("SND0030X.WVD", "Phoenix Mountain, purified (AREA03)"),
    ("SND0032.WVD", "Lava Caves (AREA03)"), ("SND004_X.WVD", "Haunted Mansion, purified (AREA12)"), ("SND0050.WVD", "Baccus Village (AREA05)"),
    ("SND0060.WVD", "Go-kart race on the beach (AREA06)"), ("SND0062.WVD", "Mermaid Singing Rock (AREA06)"), ("SND0090.WVD", "Mushroom Forest (AREA09)"),
    ("SND0103.WVD", "Trick Village (AREA10)"), ("SND0103X.WVD", "Trick Village, purified (AREA10)"), ("SND010_X.WVD", "Masakari Jungle, purified (AREA10)"),
    ("SND0110.WVD", "Lumberjack Factory (AREA11)"), ("SND0130.WVD", "Flower Tower (AREA13)"), ("SND0140.WVD", "Evil Pigs (AREA14)"),
    ("SND0170.WVD", "Iron Castle (AREA17)"), ("SND0181.WVD", "Village of Civilization (AREA18)"), ("SND_SYS.WVD", "Resident sound bank")]
NO_TONE = ("SND0003.WVD", "SND004_X.WVD")
VAGS = {x["file"]: x["vags"] for x in json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs", "unused", "tables", "sounds.json")))}
for f, place in SONGS:
    v, many = VAGS[f], len(VAGS[f]) > 1
    E("snd-" + f.split(".")[0].lower().replace("_", "-"), "sound", "Instrument samples", place, "verified" if f != "SND_SYS.WVD" else "uncertain",
      ("Samples %s of this bank are" if many else "Sample %s of this bank is") % " and ".join(filter(None, [", ".join(map(str, v[:-1])), str(v[-1])]))
      + (" loaded with the song and never heard." if f != "SND_SYS.WVD" else " not used by the bank's own song. It could still be played as a sound effect."),
      "No instrument definition of the bank points at it." if f in NO_TONE else "Every note of the song was followed to the sample it plays; none lands on %s." % ("these" if many else "this one"),
      [("Bank", "SOUND/" + f), ("Sample (VAG)", ", ".join(map(str, v)))] + ([("Also in", "SND0141.WVD to SND0146.WVD, same number")] if f == "SND0140.WVD" else []))
    ENTRIES[-1]["sounds"] = ["%s:%d" % (f, k) for k in v]
E("snd-effects", "sound", "Sound effects", "Effects with no direct play call", "uncertain", "The game numbers 260 sound effects. For about ninety of the common ones no instruction plays them with a fixed number.",
  "This is weak evidence: many effects are played with a number computed at run time or read from an animation. None is claimed as unused.", [("Effect table", "MAIN0 0x800780C4"), ("Bank table", "MAIN0 0x800782CC")])

# ================================================================== mechanics
M1, M2 = "Game logic", "Script engine"
E("koma-wall", "mechanics", M1, "Koma pigs that test walls in the first forest", "verified", "`komaPigCheckWall` lets a koma pig notice a wall. In AREA03 and AREA04 it is used; in AREA01 nobody calls it, so its pigs never test walls.",
  "No reference in X001; the copies in X003 and X004 are alive.", [("Code", "X001 0x8012BC84")], docs=("Unused patrol routes", CUT))
E("golden-flower-code", "mechanics", M1, "One-shot creators and triggers", "verified", "About 25 functions named `check...Trigger` and `spawn...` that start an event or create an object once: the wind's end, the big key pieces, the lost dwarf child, the puppy rumour, broken pig bags.",
  "They have no caller because the compiler copied them into the function that used them. The events themselves are in the game.", [("Overlays", "X000 to X018; see the function list")], docs=("Zombie sweep", CUT))
E("step-copies", "mechanics", M1, "Stand-alone copies of object steps", "verified", "About 60 `step...` functions, mostly conversations. Each has a living twin inside the object's main function.", "Same reason: inlined by the compiler, and the original was left in the file. Twelve were read side by side and match.",
  [("Overlays", "X001 to X018; see the function list")], docs=("Zombie sweep", CUT))
E("player-helpers", "mechanics", M1, "Player helpers", "verified", "Tilting towards a slope, timed air control, aiming with the pad, starting bites and spins. The player's code is linked into every area, so each unused helper is on the disc 17 times.",
  "Unused in every copy.", [("Overlays", "every X0nn; see the function list")], docs=("Zombie sweep", CUT))
E("area-dispatch", "mechanics", M1, "Per-area dispatchers", "verified", "A family of functions that would call the loaded area's version of an actor, NPC or collision routine (`dispatchArea...`), and object attach and overlap helpers.",
  "No caller: the main loop calls the tables directly.", [("Code", "MAIN0; see the function list")], docs=("Zombie sweep", CUT))
E("script-old-runner", "mechanics", M2, "An older runner of the scene scripts", "verified", "`runScript`, `runScriptContext`, `scriptRunOpcode` and `scriptLoadHeader`, with 49 opcodes written as separate functions.",
  "The live runner has the same opcodes built in and never calls these.", [("Code", "MAIN0 0x80038184..0x8003B000")], docs=("Zombie sweep", CUT))
E("wss-orphans", "mechanics", M2, "Scene script routines nobody calls", "verified", "Small routines inside the scene files: turn and walk helpers for a character, and a fade-in.",
  "A scene starts at its entry 0 and reaches others only with a call instruction; no call in the reachable code names these.", [("0130.WSS", "entry 4 (empty)"), ("0140.WSS", "entries 23, 24, 25"), ("0200.WSS", "entries 15, 50, 51"), ("0210.WSS", "entries 2, 3"), ("0220.WSS", "entry 6")],
  docs=("WSS event scripts", CUT))
E("clock-gears", "mechanics", M1, "Mending the Clock Tower's gears", "verified", "Examining the broken stone gears works. Using the Iron Wheel on them would mend them and complete event 97.",
  "The wheel is only given in the cut iron town.", [("Code", "X016 `brokenStoneGearsTalk` 0x801175E0, `brokenStoneGearsRepair` 0x80117710")], docs=("Events with no PAL title", CUT))

# ================================================================== files
E("file-x019", "files", "Files", "A separate program for the purified Dwarf Village", "verified", "AREA19 ships its own overlay, X019.BIN (and one per language), 190,180 bytes.",
  "No file table lists it. AREA19 loads the ordinary village's X002.BIN instead; the Japanese disc does the same.", [("Files", "AREA19/X019.BIN..X819.BIN and the copies in SYSTEM/")], docs=("Possible", CUT), purpose="Compared function by function: all of its 307 functions are also in X002, the ordinary village's program, and 306 of them have the same code. It lacks 34 functions of X002, those of the pig gate, the Seven Friends and the flower garden, "
  "and its version of the one that scrolls the area (`updateAreaScroll`) is shorter, 348 bytes instead of 644. So it was a program for the purified village alone, before one program served both.")
E("file-infocopies", "files", "Files", "Copies of the towns' program in the area folders", "verified", "I0NFO2.BIN to I8NFO2.BIN, repeated in the folders of areas 11, 16, 17 and 18.", "No file table lists them, and they are identical to the ones in SYSTEM.",
  [("Files", "AREA11, AREA16, AREA17, AREA18 / I?NFO2.BIN")], docs=("Files and load lists", CUT))
E("file-cluts", "files", "Files", "Filler palettes", "verified", "22 palette files with no real content: 13 are the same file, and the other 9 too.", "No file table lists them.",
  [("Files", "AREA11/CLUT01, 04, 05; AREA16/CLUT01-03; AREA17/CLUT01, 07-11; AREA18/CLUT01; AREA15/CLUT01-09")], docs=("Files and load lists", CUT))
E("file-dummy", "files", "Files", "ZZZ/DUMMY.DAT", "verified", "Padding at the end of the disc.", "Not in any file table.", [("File", "ZZZ/DUMMY.DAT")], docs=("Files and load lists", CUT))
E("jp-folders", "files", "Areas", "Folders for areas 20 to 24", "verified", "Empty folders on the Japanese disc.", "Nothing in them, and nothing loads from them.", [("Folders", "AREA20..AREA24")], build="Japan (SLPS-01144)", docs=("JP-only text survey", CUT))
E("sign-rows", "files", "Tables", "Rows of the sign table without a sign", "verified", "Several kinds of sign exist only as a row that names a text.", "No room places those kinds.", [("Table", "MAIN0 0x80079EBC")], docs=("Dialogue", CUT))

# ================================================================== debug
D1 = ("The debug font", CUT)
E("area-select", "debug", "Menus", "Area select", "verified", "Lists the areas and sections and jumps to one. Thirteen of the rooms crash in the real game too.", "Reached only with the debug flag, which nothing sets.",
  [("Code", "MAIN0 `displayDebugScreen`"), ("Flag", "0x1F8001B4")], docs=("AGENT_GUIDE", "../AGENT_GUIDE.md"))
E("build-stamp", "debug", "Menus", "Build date", "verified", "Text with the date and time of the build: 98/8/26 14:10 in PAL, 98/3/22 in USA.", "Belongs to start-up states 2 and 3; state 1 jumps straight to 4.", [("Text", "MAIN0 0x80019448"), ("Code", "`bootStartupTask`")], docs=D1)
E("debug-font", "debug", "Text", "Debug font", "verified", "An 8x8 font with capitals, lower case and digits in four colours.", "PAL and USA only use it in the two screens above. The Japanese version uses it in the open: NOW LOADING, GAME OVER, the ending's statistics.",
  [("Texture", "SYSTEM/A00000.GAM, left half (128x128)"), ("Palettes", "VRAM (368,496) to (368,499)"), ("Code", "MAIN0 `drawDebugText` 0x80020F14")], docs=D1)
E("debug-flags", "debug", "Flags", "Debug flags in the scratchpad", "verified", "Bytes that the code tests and nothing sets. 1B4: area select. 1AB: a new game starts with a test loadout. 1B3: skips the starting loadout. 1BD: moves the picture with R2 and the D-pad. 1BE / 1BF: pause and frame step with L1 / L2. 1BB: stops a countdown. 1B8: ignores the buttons in a menu. 1BA: at a save sign, the button no longer opens the save screen.",
  "No instruction writes them in a static search.", [("Addresses", "0x1F800000 plus the numbers above")], docs=("secrets.md", "../../notes/secrets.md"))
E("jp-collision", "debug", "Text", "Collision readout", "verified", "Prints whether Tomba touches the ground, the contact position and the direction.", "Only in the Japanese program; the texts were removed from PAL and USA.", [("Code", "Japan MAIN 0x8002FB98..0x8002FCF4")], build="Japan (SLPS-01144)", docs=D1)

# ================================================================== demos
PP9, PP8, JD = "PrePre Vol. 9 (PCPX-96093)", "PrePre Vol. 8 (PCPX-96084)", "Japanese demo (SLPM-80165)"
E("pp9-tombi", "demos", PP9, "Tomba: 18 moves nobody can perform", "verified", "He lifts and carries something heavy, keeps his balance on an edge, hangs from a ledge and from the ceiling, edges along a wall, and vomits. 77 drawings that the final game does not have.",
  "The scripts sit between the used ones of the demo's program and nothing points at them. The Japanese demo has the same frames and scripts, and most of the moves were already drawn, and already unused, in PrePre Vol. 8.",
  [("Frames", "TOMBA/AREA01/A007.000 (379 frames)"), ("Scripts", "TOMBA.EXE 0x80011A50..0x800125E8")], ["pp9-tombi"], build=PP9, docs=("Tombi animations", CUT),
  purpose="Frame 285 (hand over hand) is wrong on the disc: the sprite table points the lower half at the palette of the upper body, 0x7808, which gives Tomba pink shorts. It is shown here with the right one, 0x7848. Two more scripts without a use are not moves of their own and are left out: 0x800125C8 (frames 317-320) is a badly cut copy of part of the ordinary crawl, which the demo and the final game both use (frames 331-338), and 0x80012530 (frames 298-300) repeats the drawings of hanging by one hand.")
E("pp9-dwarfs", "demos", PP9, "Dwarf sprite sheet", "verified", "About forty poses of the forest dwarfs, six robed elders, five axes and two small figures.", "No sprite part and no polygon of the demo samples the page. The final game keeps the dwarfs as another set of drawings.",
  [("Texture", "TOMBA/AREA02/B000.GAM (0,0) to (512,160); copies in A00061, A00064, A00067, A00069")], ["pp9-dwarf-sheet", "pp9-dwarf-walk"], build=PP9, docs=("VRAM sweep", CUT),
  purpose="Each character is shown with the palette that fits its drawings: the big and the small dwarf with their own in the finished game, 0x7C53 and 0x7CD3, and the robed elders with 0x7813 of the demo's own hut (AREA02/CLUT02.GAM). No table of the demo says it, because nothing draws the page. Both dwarfs have a full four-step walk in three directions; the demo has no script for them, so the order and timing of the animations are ours.")
E("pp9-rock", "demos", PP9, "Examining the graffiti rock", "dropped", "Pressing Up at the plaque with two dots brings it close to the camera and Tomba wonders \"?\".", "Works in the demo (run in an emulator). In the final game the same rock is plain decoration.",
  [("Code", "X01.BIN 0x800F1980"), ("Object", "layer 4 type 0x13 at (4110, -399, 48)")], build=PP9, docs=("The \"2\" rock", CUT))
E("wings-glide", "demos", JD, "Gliding with the Charity Wings, seen from above", "inferred", "Overhead Tomba hanging from one raised arm, and the feather of the Charity Wings.",
  "The demo's table of overhead player animations ends with this one (entry 30, script 0x800119FC: frames 78, 79, 78, 77). No code that asks for it was found, and the final game has neither the drawings nor the script.", [("Script", "SLPM_801.65 0x800119FC, pointer at 0x80010878"), ("Frames", "AREA08/D002.000 +0x3FA28, frames 77-79"), ("Feather", "SYSTEM/A00000.GAM")], ["wings-glide"], build=JD, docs=("Charity Wings glide", CUT),
  purpose="Tomba's drawings, order and timing are the disc's. The feather is our reconstruction: nothing on the disc says that it goes in the hand, but the wings are the item used to leave these places; its spin and the gentle float are ours.")
E("jpdemo-topdown", "demos", JD, "Overhead Tomba: 22 frames that were redrawn or dropped", "verified", "Earlier drawings of pushing, shrugging, reaching down, nodding and looking around, seen from above.", "None of the 22 is in any table of the final game. All of them are in the demo's own animation scripts, but the demo never plays them: none of its programs holds the address of the table of those scripts. Frames 30, 36, 88 and 95, which survived, are included to complete the animations. What each move is for is our reading of the drawings.",
  [("Scripts", "SLPM_801.65, 31 pointers at 0x80010800"), ("Frames", "AREA08/D002.000 +0x3FA28 (106 frames)")], ["jpdemo-topdown"], build=JD, docs=("Top-down Tomba", CUT))
E("jpdemo-items", "demos", JD, "Item icons that were replaced", "dropped", "A corkscrew, a curly key, a bottle, a powder and rocks, a leaf, and one generic pig bag.", "The final game has other icons in those slots. Except the bag, their descriptions are placeholders in the demo.",
  [("Texture", "SYSTEM/A00012.000, slots 24, 34, 36, 44, 45, 52, 61")], ["items-jpdemo"], build=JD, docs=("Items of the JP demo", CUT), purpose="Slot 24 is described as the precious bag that seals an Evil Pig: a single bag, before there were seven.")
E("jpdemo-eventicons", "demos", JD, "Earlier event icons", "dropped", "Puddle, axe, red-hat dwarf, slot machine, a bowl with a II, pig, coin and jar.", "Their pictures are not on the final disc, which has other icons for the same event numbers.", [("Texture", "SYSTEM/A00012.000")], ["event-icons-jpdemo"], build=JD, docs=("Event icons", CUT))
E("jpdemo-tomba", "demos", JD, "Earlier \"you are here\" marker of the map", "dropped", "A little standing Tomba that marks on the map where you are.", "The map screen of the demo places it over the current area. The final game does the same with the same palette, but with a new drawing.",
  [("Texture", "SYSTEM/A00012.000 (10,67) 28x36"), ("Code", "SYSTEM/DSPSUB.BIN +0x4278")], ["jpdemo-small-tomba"], build=JD, docs=("VRAM sweep", CUT))
E("jpdemo-notice", "demos", JD, "Start-up notice", "dropped", "A Japanese notice: the software is in development and may misbehave, and the disc cannot be exchanged.", "Shown by the demo only.", [("Texture", "SYSTEM/A00007.000, 4 bpp, 256x256: the left half above the right half"), ("Palette", "SYSTEM/A00006.000")], ["jpdemo-notice"], build=JD, docs=("VRAM sweep", CUT))
E("jpdemo-baron", "demos", JD, "Baron lying on the ground", "dropped", "The dog Baron placed as an item to pick up.", "No final disc places item 14; there he joins through an event.", [("Placement", "AREA00 section 2, layer 5 type 4 subtype 14 at (3020,-512)")], build=JD, docs=("Items of the JP demo", CUT))
E("pp8-title", "demos", PP8, "The first title landscape", "dropped", "A rock spire over a river and green plains, behind the title.", "The final game has another landscape in the same format.", [("Picture", "SYSTEM/SYS005.GAM"), ("Palette", "SYSTEM/SYS006.000")], ["pp8-title"], build=PP8, docs=("Study of the cut content", CUT))
E("pp8-bird", "demos", PP8, "The first Kokka bird, in purple", "dropped", "The red Kokka bird of the finished village was first a purple enemy. It flies over the village of the demo; Tomba can hit it, jump on it and throw it.", "Seen working in the demo (run in an emulator). Its 18 drawings show the same poses, in the same order, as the red bird's first ones, but every one was drawn again.",
  [("Texture", "AREA00/TIM000.GAM, x 1792 to 2047"), ("Sprite table", "AREA00/DATA000.GAM +0x74F0, 18 frames"), ("Scripts", "TOMBA.EXE, seven, table at 0x80013DE4"), ("Code", "TOMBA.EXE 0x8007C58C"), ("Placement", "one in the village, at (1024, -200, 87)")], ["pp8-bird"], build=PP8, docs=("PrePre 8", "../PREPRE8.md"),
  purpose="When Tomba throws it, the demo holds frame 14 and turns the whole drawing, about 28 degrees per screen refresh. Frames 15-17 were drawn for the same spin and are never seen.")
E("pp8-eventicons", "demos", PP8, "Earliest event icons", "dropped", "Puddle, axe and green-hat dwarf.", "Their pictures are not on the final disc.", [("Texture", "SYSTEM/SYS008.000")], ["event-icons-prepre8"], build=PP8, docs=("Event icons", CUT))
E("pp8-menus", "demos", PP8, "Test menus", "verified", "Sound output, music player, memory card and CD loading tests, and an enemy counter.", "Code without a caller in the demo.", [("Code", "TOMBA.EXE 0x800854B4, 0x80083D88")], build=PP8, docs=("PrePre 8 code findings", CUT))
E("pp8-script", "demos", PP8, "The first wording of the dialogue", "dropped", "The first talks of the village, and the scenes of the dwarfs' forest: the lost dwarf child, the hurt puppy and the thief in the trap. All three scenes are in the finished game with other words. In this version it is the dwarf nurse who gives Baron his name.", "Decoded from the demo's program (`tools/prepre8_text.py`). The drawings of the people of the forest are missing from the disc.", [("File", "TOMBA.EXE")], build=PP8, docs=("PrePre 8", "../PREPRE8.md"))
E("pp8-samples", "demos", PP8, "22 sound samples", "dropped", "Samples that the finished game does not have. The Japanese demo still has eleven of them: JOCHU 31 to 35, and the ones of S_AREA01 and ME.", "Every sample was compared with all the sound banks of the European, Japanese and American games.", [("JOCHU", "2, 6, 12, 13, 20-22, 24-26, 28, 31-35"), ("S_AREA01", "1, 26, 29, 30"), ("ME", "3, 4")], build=PP8, docs=("Possible", CUT))
ENTRIES[-1]["sounds"] = ["pp8/SYSTEM/JOCHU:%d" % k for k in (2, 6, 12, 13, 20, 21, 22, 24, 25, 26, 28, 31, 32, 33, 34, 35)] + ["pp8/AREA00/S_AREA01:%d" % k for k in (1, 26, 29, 30)] + ["pp8/AREA00/ME:%d" % k for k in (3, 4)]
E("pp8-village", "demos", PP8, "The first Village of All Beginnings", "dropped", "The village with loose round trees instead of the wall of forest, a bare slope, another house by the river, and the same small red castle.",
  "1,839 of its 3,192 polygons are not in the village of the Japanese demo. Drawn flat from the front, without sky.", [("File", "AREA00/DATA001.GAM")], ["room-pp8-village"], build=PP8)
E("pp8-events", "demos", PP8, "Event titles that never came back", "dropped", "The demo's table has 169 titles. Among those the final game lacks: The Riddle of the Graffiti Floor, and Save the Mermaid King.",
  "Read from the title table of the demo's program.", [("Table", "TOMBA.EXE, string bank near 0x800AB038")], build=PP8, docs=("PrePre 8 events", "../PREPRE8_EVENTS.md"))
E("pp8-rooms", "demos", PP8, "First models of two rooms", "dropped", "Ol' Pond as it was first built, with a pig sign on the house, and a street of thatched houses with a watch tower and a river, which has no name. Ol' Pond is in the finished game with the same scene, but its model was made again.", "The demo's code can go to both from the village. Hyper Re-mix No. 12 has both again, without the pig sign; later discs have neither model. Drawn flat from the front, without sky.", [("Files", "AREA00/DATA003.GAM and DATA004.GAM")], ["room-pond", "room-street"], build=PP8, docs=("PrePre 8 code findings", CUT))
E("pp8-monkey", "demos", PP8, "First drawing of the Hungry Monkey, with an umbrella", "dropped", "The monkey that Tomba feeds with bananas, standing in the village with a closed umbrella that he opens. He is in the finished game, drawn again and without it.",
  "He works in the demo: he asks for a banana and teaches Tomba to dash. No later disc has these two drawings. In the finished game he also has to do with an umbrella, but later: on Phoenix Mountain he gives Tomba the Funky Parasol.",
  [("Texture", "AREA00/TIM001.GAM"), ("Sprite table", "AREA00/DATA000.GAM +0x4388, frames 16 and 17"), ("Scripts", "TOMBA.EXE 0x80014210, 0x80014218"), ("Code", "TOMBA.EXE 0x80080B98")], ["pp8-monkey"], build=PP8, docs=("PrePre 8", "../PREPRE8.md"))
E("pp8-yan", "demos", PP8, "First drawing of Yan, and his rumour", "dropped", "The wild-haired boy who hides around the world. He is in the finished game, drawn again. In this demo he hides twice in the village, and when he is found he tells the rumour of a big puddle.",
  "He works in the demo. No later disc has these three drawings, and the finished game does not have the rumour.",
  [("Texture", "AREA00/TIM001.GAM"), ("Sprite table", "AREA00/DATA000.GAM +0x4388, frames 18-20"), ("Scripts", "TOMBA.EXE 0x80014220, 0x80014228, 0x80014238"), ("Code", "TOMBA.EXE 0x800809CC")], ["pp8-yan"], build=PP8, docs=("PrePre 8", "../PREPRE8.md"))
E("pp8-man", "demos", PP8, "First drawing of the man at Ol' Pond", "dropped", "The big man who teaches Tomba to swim, in purple and blue. He is in the finished game, in the same place and with the same scene, drawn again and dressed in pink.",
  "The demo's scene was played next to the American game's. Only one line changes: in the demo he says that Tomba cannot go to the big puddle ahead without swimming, and in the finished game that he cannot go past the door. The second drawing, with a raised arm, has no script and is never seen.",
  [("Texture", "AREA00/TIM010.GAM"), ("Sprite table", "AREA00/DATA000.GAM +0x4388, frames 193 and 194"), ("Script", "TOMBA.EXE 0x80014890")], ["pp8-man"], build=PP8, docs=("PrePre 8", "../PREPRE8.md"))
E("pp8-old-man", "demos", PP8, "An early old man", "verified", "An old man drawn on the page of the 100 Year Old Man's Hut.",
  "The demo's table has his frame and a script, but nothing points at the script. No later disc has this drawing.",
  [("Texture", "AREA00/TIM007.GAM"), ("Sprite table", "AREA00/DATA000.GAM +0x4388, frame 203"), ("Script", "TOMBA.EXE 0x800148D8")], ["pp8-old-man"], build=PP8, docs=("PrePre 8", "../PREPRE8.md"))
E("pp8-countdown", "demos", PP8, "The first vitality meter", "dropped", "A dial of eight slices that empties from green to red, with the number in the middle.",
  "It is Tomba's vitality in this demo, at the top left of the screen. The Hyper PlayStation Re-mix No. 12 demo (SLPM-80167) has the drawings too; no later disc does.",
  [("Texture", "SYSTEM/SYS000.GAM"), ("Sprite table", "AREA00/DATA000.GAM +0x5F00, frames 2-9")], ["pp8-countdown"], build=PP8, docs=("PrePre 8", "../PREPRE8.md"))
E("pp8-tombi", "demos", PP8, "Tomba's first drawings: 14 moves nobody can perform", "verified", "The June 1997 versions of the moves that PrePre Vol. 9 also leaves unused: lifting and carrying, balancing, hanging from a ledge, swinging a weapon in the air.",
  "No word and no instruction of the demo's program holds the address of these scripts. Every drawing was made again for the later demos.",
  [("Frames", "AREA00/PLAYER.WPP (313 frames)"), ("Part table", "AREA00/DATA000.GAM +0x1440"), ("Scripts", "TOMBA.EXE 0x800110AC..0x80011720")], ["pp8-tombi"], build=PP8, docs=("PrePre 8", "../PREPRE8.md"))

# ================================================================== theories
E("red-bird-moves", "creatures", "Kokka birds", "Red Kokka bird: moves it never makes", "verified",
  "The red Kokka bird of the Village of All Beginnings has 83 drawings. Twelve never appear: a look down with open wings while it sits, one more sitting pose, and eight frames of a flight with the legs hanging.",
  "The bird's table at `0x8013AD30` names the script of the sitting look and the extra pose, but none of the functions that move the bird takes those two entries. No script at all shows frames 74 to 81.",
  [("Animation table", "X000 0x8013AD54 and 0x8013AD58"), ("Scripts", "X000 0x8013AEFC, 0x8013AF28"), ("Code", "`updateRedBird`, `redBirdStep0` to `redBirdStep4`")], ["red-bird-moves"])
E("blue-bird-moves", "creatures", "Kokka birds", "Blue Kokka bird: it could walk, glide in circles and lie defeated", "verified",
  "The blue Kokka bird of the Haunted Mansion has 117 drawings and 47 of them never appear: a walk, two looks down with open wings, a flight with the legs hanging, lying flat on the ground, and three long flights in which it turns round and glides.",
  "The scripts are complete and stand in the bird's own table at `0x801345B4`, but its functions never take those entries.",
  [("Sprite table", "SPR 0x35 of AREA04, frames 16-23, 44-57, 70-72, 83-104"), ("Scripts", "X004 0x80134704, 0x801347C0, 0x801347EC, 0x80134848, 0x801348B4, 0x8013490C, 0x80134950, 0x801349AC"), ("Code", "`updateBlackCrow`, `blackCrow...`")], ["blue-bird-moves"])

# ================================================================== only placed in the Japanese game
BT = "Prototype of 1998-02-03"
JPR, RG = "Japan (SLPS-01144)", "Only placed in the Japanese game"
E("jp-logs", "rooms", RG, "Log floors in the Dwarf Village's underground maze", "verified", "26 half logs lie on the floor of the maze in the Japanese game, in groups of three and in a row of six.",
  "The European and American discs place none, but keep the 3D model and the code that draws it, and their floor still has a tile cut out exactly under every missing log. The ground can be walked on in both, so they were decoration.",
  [("Placement", "AREA02 section 3, layer 4 type 0x41, model 6"), ("Files", "AREA02/D307.GAM (Japan), D306.GAM (Europe)"), ("Code", "`tunnelStaticObjHandler`")], build=JPR)
E("jp-blocks", "rooms", RG, "Five grassy blocks in the Village of All Beginnings", "verified", "Solid blocks with grass or hay on top: three rising like a staircase on the left side of the village, and two higher up further right.",
  "The European and American games place none, have no model for them, and their handler for this kind of object is an empty function.",
  [("Placement", "AREA00 at (1021,-120), (1117,-197), (1198,-251), (2546,-476) and (2612,-370)"), ("Models", "AREA00/D003.GAM, 0x2E to 0x30, 0x35 and 0x36"), ("Code", "X00 0x8011D824; `updateL4Type08Object` in Europe")], build=JPR)
E("jp-tower", "rooms", RG, "A fourth swaying stone tower", "verified", "A tower of eight stacked stones near the other three of the Village of All Beginnings.",
  "The European game only places the first three. Its code still knows the fourth, and the place where that tower's companion object would appear is still in the data.",
  [("Placement", "AREA00 section 2, layer 4 type 1 subtype 3 at (2792,-298)"), ("Code left in Europe", "`updateStackedRocks`, X000 `D_80138814[3]`")], build=JPR)

# ================================================================== movies
PLAY = "Only the early versions"
E("mov-bunmei", "movies", "On the finished disc, never played", "The three towns become one (BUNMEI.STR)", "verified",
  "A 15-second movie in which the three cut towns of the Village of Civilization light up one after the other, first the wood town, then the stone town and the iron town, until a white flash turns them into one town.",
  "It is movie number 11 of the game's list. The scene that should play it, in front of the waterfall, starts number 12 instead, a movie of the village without these towns. One leftover instruction still moves the disc's reading head to number 11 just before.",
  [("File", "MOVIE/BUNMEI.STR, 227 frames, 320x224"), ("Scene", "`waterfallElderHintScene`, X017 0x80119204 (plays 12) and 0x801191A0 (looks for 11)"), ("Also on", "the Japanese, American and prototype discs, never played there either")], video="bunmei",
  purpose="it is the only place where the three towns can be seen: their maps are on no disc")
E("mov-trailer", "movies", PLAY, "Trailer with early scenes (TOMBA.STR)", "dropped",
  "A 97-second trailer shown at the end of the Japanese demo. It was recorded from a game that was still being made, and some of what it shows is different in the finished one.",
  "Watched from start to end and compared with the rooms of the finished game.",
  [("File", "MOVIE/TOMBA.STR, 1,455 frames"), ("Also on", "the Taikenban Vol. 2 disc")], ["still-trailer"], build=JD, video="trailer",
  table=(["Time", "In the trailer", "In the finished game"], [
      ["0:47 to 0:54", "Purple Kokka birds at the Haunted Mansion, sitting on the big spotted eggs, over a plain purple sky", "Blue birds, and a forest with a lake behind"],
      ["1:22", "Picking up a frog shows its name and the word GET!! in a box at the bottom", "The box with GET!! stayed in the finished Japanese game"]]))
E("mov-100us", "movies", PLAY, "The 100 Year Old Man's story with English subtitles (100US.STR)", "dropped",
  "The movie of the first old man, with the Japanese voices and the English text burned into the picture. It calls the Evil Pigs \"KOMABUTA\", a Japanese word that the finished text no longer has.",
  "The American disc has a file with the same name, but it is another, longer recording without subtitles in the picture.", [("File", "MOVIE/100US.STR, 467 frames, dated 26 October 1997")], build=BT, video="oldman-us")
E("mov-opening-pp8", "movies", PLAY, "The first, short opening (OPING.STR)", "dropped", "A 42-second cut of the opening: the landscape, feet in the grass, Tomba, the red bird, Tomba shouting and a pig. The finished opening is more than twice as long.",
  "626 frames against the 1,395 of the European opening.", [("File", "TOMBA/MOVIE/OPING.STR")], build=PP8, video="opening-pp8")
E("mov-instrumental", "movies", PLAY, "The Japanese opening without the song (OP_INST.STR)", "dropped", "The same pictures as the Japanese opening, with an instrumental track in place of the song.",
  "All the 10,850 picture sectors are the same as in the Japanese file OP_UTA.STR, and all the 1,550 sound sectors are different. The American file of the same name is a longer recording.", [("File", "MOVIE/OP_INST.STR, 1,414 frames, dated 25 October 1997")], build=BT)

# ================================================================== the other demos
E("early-village", "demos", JD, "An earlier Village of All Beginnings", "dropped", "The same village as in the finished game, still without the straw roofs, with another house by the river and without one of the pillars.",
  "Both models drawn flat from the front, without the painted sky. The demo's file shares almost nothing with the finished one.", [("File", "AREA00/D003.GAM")], ["room-demo-village"], build=JD)
E("jpdemo-appraisal", "demos", JD, "An old man who appraises items", "dropped", "The 100 Year Old Man offers to look at the items whose use Tomba does not know. The finished game has nothing like it.",
  "Two lines of his in the text of four demos, from September to November 1997, and in no later version.", [("Text", "AREA00/A006.GAM, dialogues 59 and 64"), ("Also on", "Hyper Re-mix No. 12, Taikenban Vol. 2 and Dengeki D5")], build=JD)
E("jpdemo-overlays", "demos", JD, "Program pieces of fourteen areas", "verified", "The demo only has the village, but its disc carries small programs of areas 1 to 14, a debug information panel and an early set of files of the Dwarf Village under another number (8 instead of 2).",
  "The demo's program never loads them. Most match the finished areas with the same number. Number 11 matches what is now area 16, so the areas were renumbered later.", [("Files", "AREA01 to AREA14/CAnn.BIN, AREA08/INFO.BIN, AREA08/*.GAM")], build=JD)
E("jpdemo-samples", "demos", JD, "One more sound sample", "dropped", "A sample that only this disc has.", "Compared with every sound bank of the European, Japanese and American games and of PrePre Vol. 8. Eleven more samples of this demo are missing from the finished game too: PrePre Vol. 8 already had them, and they are in its list.",
  [("Bank", "AREA08/SND002_.WVD, which the demo never loads")], build=JD)
ENTRIES[-1]["sounds"] = ["jpdemo/AREA08/SND002_.WVD:36"]
E("pp9-switched-off", "demos", PP9, "Quests switched off inside the demo", "dropped", "The scripts of the Dwarf Village hold three quests that the demo jumps over so that it ends early: A Lost Child, Stop the Fight! and Something's Cookin'?. The finished game has all three.",
  "Each one sits behind a jump that is always taken. One reward was different: the dwarf of Something's Cookin'? would have given the Charity Wings. In the European and American games he gives one more point of vitality.",
  [("Scripts", "AREA01/0200.WSS, 0210.WSS"), ("Events", "14, 20 and 177")], build=PP9)
HY, YO, D5 = "Hyper PlayStation Re-mix No. 12 (SLPM-80167)", "Yoi Ko to Yoi Otona no PlayStation Taikenban Vol. 2 (PAPX-90023)", "Dengeki PlayStation D5 (SLPM-80186)"
E("hyper-kokka", "demos", HY, "Kokka bird: sixteen drawings that were replaced", "dropped", "The first red Kokka bird. Sixteen of its 82 drawings, looking round on its perch and one of its flights, were drawn again for the finished game.",
  "The other 66 are the same, pixel by pixel, in the European game.", [("File", "AREA00/COCKA.WPP, entries 22-29 and 34-41")], ["hyper-kokka"], build=HY)
E("yoiko2-lines", "demos", YO, "Two lines that only this disc has", "dropped", "The 100 Year Old Man ends the demo with \"...is what I would like to say, but this version ends here\", and the hint of the Motocross Course reads \"it seems you have to be able to swim\".",
  "Compared with the text of the other demos and of the Japanese game. Dengeki D5 also ends with a line of this kind, in other words.", [("Text", "AREA00/A006.GAM, dialogue 56; event hint 4")], build=YO)
E("d5-hints", "demos", D5, "Event hints that were written again", "dropped", "A dozen hints of its list say something that no other disc says. The numbers belong to events that the finished game does have or has dropped, with another hint or with none.",
  "Read from the demo's list of hints and compared with the Japanese demo and the finished Japanese game. The English is ours.", [("Text", "SYSTEM, list of event hints")], build=D5,
  table=(["Event", "Hint on this disc"], [["19", "There is something inside the crystal of the mysterious forest"], ["26", "Be taught a secret spell"], ["28", "The door is closed: there is no way out"], ["81", "Careful, it bites"], ["83", "A banquet"],
                                          ["87", "Melt it, and a path appears"], ["88", "Become a snowball and roll down"], ["112", "A hidden power that stops things from moving"], ["114", "What the medicine needs"],
                                          ["115", "Words that make something move"], ["120", "Win, and get something good"], ["121", "Is a forgotten thing a memory?"], ["173", "What's that!? A banana"]]))

# ================================================================== the prototype of February 1998
E("beta-script", "beta", "Text", "The first English script", "dropped", "About half of the lines are worded differently from the American game. Some names changed too.",
  "5,270 of the 10,581 lines differ from the American disc, without counting line breaks.", [("Text", "inside the area files of the prototype")], build=BT,
  table=(["In the prototype", "In the finished American game"], [["Potencial MAX !", "Experience MAX!, or with the kind of experience: Wind experience MAX!"], ["Giant Bird", "Phoenix"], ["Treasured Fish", "Sacred Fish"], ["Grandpa's Keepsake", "Grandpa's Bracelet"],
                                                                 ["Energy Bar", "Fuel Bar"], ["100,000,000 Year Old Bell / Key", "Million Year Old Bell / Key"], ["Invisible Mirror", "Dirty Mirror"], ["Bonsugi", "Bonsugee"],
                                                                 ["KOMABUTA", "Evil Pig"], ["One dwarf rescued!", "Six dwarves remaining!"]]))
E("beta-titles", "beta", "Text", "Event titles that were changed", "dropped", "About sixty event titles have another name in the finished American game. These are the ones that say something different.", "Compared with the American list of titles, one by one.", [("Text", "list of event titles")], build=BT,
  table=(["In the prototype", "In the finished American game"], [
      ["Camp Memories", "Something's Cookin'?"],
      ["The Legendary Leaf Butterfly", "Leaf Butterflies"],
      ["Lost of fire", "Where'd the Lights Go?"],
      ["The Lost Dwarf", "A Lost Child"],
      ["The Forest's Evil Pig Bag", "The Evil Pig Bag"],
      ["To Giant Bird Mountain...", "To Phoenix Mountain..."],
      ["Underground Robber", "The Great Escape"],
      ["The Spirit of Stormy Mountain", "A Stormy Pig Bag"],
      ["Fire's Worst Enemy", "The Fire Pig Bag"],
      ["Tears, please", "Tears from a Flower"],
      ["Gather and Come Back...", "Some Cheese Please"],
      ["Friends of the 100 Year Old Man", "The 1,000 Year Old Man?"],
      ["Door with the Small Key", "A Small Key Hole!"],
      ["Just Wanna Be Myself Again", "The Mouse Pig Bag"],
      ["The Thief's Wish", "The Haunted Pig Bag"],
      ["The Suspicious-Looking Door", "A Large Key Hole!"],
      ["The Deep Jungle", "The Jungle Pig Bag"],
      ["Banana Juice", "A Refreshing Drink"],
      ["How to Make a Bomb", "I Need a Bomb"],
      ["Cutie? Mizuno the Witch...", "The Cute Witch"],
      ["The Village Undersea", "The Underwater Pig Bag"],
      ["The Mermaid's Memories", "The Mermaid's Necklace"],
      ["BB 'D Almighty Fish", "Mighty Fish Food"],
      ["Magic's Energy Source?", "Source of Evil Magic"],
      ["The Witch Who Caught A Cold", "Take Two of These"],
      ["The 100,000,000 Year Old Man's Wish", "Million Year Old Wish"],
      ["Dream? Illusion? Find the Treasures", "Underground Treasure"],
      ["Hungry?", "I'm So Hungry"],
      ["Where are you, my son...", "Take Out"],
      ["A Real Magic Pig", "The Real Evil Pig"],
      ["The Million Tower", "The Flower Tower"]]))
SHOT = "Both games played in an emulator, at the same moment."
E("beta-title-screen", "beta", "Screens and menus", "Title screen", "dropped", "The menu says NEW START and LOAD START in plain white. The finished game says NEW GAME and LOAD GAME in colours, and adds the trademark sign and the year 1997.",
  SHOT, [("Build", "3 February 1998, 4:12")], ["beta-shot-title"], build=BT)
E("beta-options", "beta", "Screens and menus", "Options without the screen adjustment", "dropped", "The option screen has the speed of the text, the sound and the buttons. The finished American game adds ADJUST SCREEN.",
  "Seen in an emulator, and compared with the text of the American disc.", [("Code", "SYSTEM/OPTSUB00.BIN")], ["beta-shot-options"], build=BT)
E("beta-dialogue", "beta", "Screens and menus", "Slower text and another box", "dropped", "The letters come out more slowly than in the finished game, and the box of this talk is larger. In the first scene Tomba does not jump with fright when the old man calls him.",
  SHOT, [("Scene", "start of a new game")], ["beta-shot-dialogue"], build=BT)
E("beta-status", "beta", "Screens and menus", "The Status page counts down from 100", "dropped", "Experience reads \"Last 100\", and the finished game reads \"Next 10\". The names of the places are in a smaller type and two words run together, \"Village ofAll Beginnings\". The list of events has no total.",
  SHOT, [("Page", "Status")], ["beta-shot-status"], build=BT)
E("beta-map", "beta", "Screens and menus", "All the roads of the map from the start", "dropped", "A new game already shows every road and every place of the map. The finished game shows only a few of them at first. The place name is in small black letters, hard to read over the picture.",
  SHOT, [("Page", "Map")], ["beta-shot-map"], build=BT)
E("beta-wings", "beta", "Play", "A new game starts with the Charity Wings", "dropped", "Tomba has one Charity Wings from the first moment, next to the Blackjack and the Normal Pants. The American game starts without it.",
  "The item page of a new game was opened in both.", [("Page", "Item")], build=BT)
E("beta-debug", "beta", "Play", "Debug help left on", "verified", "The prototype starts with infinite lives. The second controller works as a debug pad: Start turns invincibility on and off, and Select turns infinite lives on and off.",
  "Pressed in an emulator while playing. In the American game the same buttons do nothing.", [("Infinite lives", "0x1F8001BB"), ("Invincibility", "0x1F8001A4"), ("Second controller allowed", "0x1F8001C4")], build=BT)
E("beta-rooms", "beta", "Rooms", "Things that were not in the rooms yet", "dropped", "96 rooms were opened in the prototype and in the American game. Most are the same. In some, something is missing or in another place.",
  "Every room was opened with the area select that both discs keep, and the pictures were compared.", [("Method", "debug area select")], ["beta-shot-rooms"], build=BT,
  table=(["Room", "In the prototype"], [["The beach of the cave", "No save sign"], ["North side of the mansion", "No signpost next to the door. The camera is a little nearer on the four sides of the mansion"], ["Charity Square", "Fewer balloons"],
                                        ["Mushroom Forest", "No dark smoke on the wall at the right"], ["Masakari Jungle, river, hill and Trick Village", "Brighter plants"], ["Trick Village, purified", "One bush missing"],
                                        ["Seven of the eight Evil Pig rooms", "Tomba stands still; in the finished game he is frightened"], ["Clock Tower and Iron Castle entrances", "Tomba is seen from behind when he arrives"],
                                        ["Y Crossing", "No clouds"], ["Dried Wishing Well", "A wider box for the picture of the lift"]]))
E("beta-places", "beta", "Text", "Place names of the map that were changed", "dropped", "The map page calls these places something else. Giant Bird is the Phoenix, and Country of Civilization is the region around the Village of Civilization.",
  "Read from the map page's list of names in both games.", [("Text", "map page")], build=BT,
  table=(["In the prototype", "In the finished American game"], [
      ["Old Man's Hut", "100 Year Old Man's Hut"], ["Behind the Barn", "Behind the Hut"], ["Ol' Lake", "Ol' Pond"], ["Dwarf Village Square", "Dwarf Elder's Hut"], ["100 Mil Year Old Man's Room", "Million Year Old Man's Room"],
      ["Windy Valley", "Stormy Mountain"], ["Giant Bird's Nest", "Phoenix's Nest"], ["Giant Bird's Mountain", "Phoenix Mountain"], ["Thief's Room 1, 2, 3", "Thief's Room One, Two, Three"], ["Masakari Colony's Jungle", "Masakari Jungle"],
      ["Swim River", "Masakari River"], ["Evil Pig Area 1 to 8", "Evil Pig Area One to Eight"], ["Civilization Town", "Village of Civilization"], ["Mermaid's Sea", "Mermaid's Landing"]]))
E("beta-voices", "beta", "Sound", "Everybody has the same voice", "dropped", "The little sound that goes with the text is the same for every character. In the finished American game each kind of character has its own.",
  "All the 2,068 voice marks of the text carry the same number, 11. The American game uses 6, 12, 13, 15 and others.", [("Text", "voice marks of the dialogue")], build=BT)
E("beta-palettes", "beta", "Data", "Two small palettes of its own", "uncertain", "Two palette files that no finished disc has. We have not found which drawing they belong to.", "The prototype loads them in the same step as the palettes of its interface.", [("Files", "SYSTEM/A000132.000 (320 bytes) and A000133.000 (32 bytes)")], build=BT)


THEORY = {}


def TH(ids, level, text, see=(), note="keep"):
    """Adds the theory of one or more entries: what the thing was for, or which cut event it belongs to.
    level  "disc"  a text, title or script on a disc says it, or nearly      "guess"  our reading, with nothing on a disc to confirm it
    see    ids of the other entries of the same story;  note: replaces the entry's own notes"""
    for i in ids.split():
        THEORY[i] = (level, text, [x for x in see if x != i])
        if note != "keep":
            next(e for e in ENTRIES if e["id"] == i)["purpose"] = note


CHIEF = ("funga-chief", "chief-speech", "event-59", "item-140", "event-184", "funga-stage")
DRUM = ("item-119", "item-122", "item-123", "item-137", "chief-speech")
BOMB = ("item-108", "item-59", "item-109", "event-74", "event-76", "electric-eel")
GRAF = ("tunnel-glyphs", "graffiti-rocks", "graffiti-lines", "event-67", "pp9-rock", "question-bubble")
SIS = ("item-90", "event-138", "event-139", "event-140")
RAFT = ("item-91", "event-18", "woodcutter", "woodcutter-lines", "event-52", "event-96")
GEAR = ("item-61", "item-62", "event-97", "event-98", "event-99", "clock-gears")
TOWNS = ("town-11", "town-16", "town-17", "town-18")

# the Funga chief
BODY = ("menu-body-words", "menu-body-icon", "jp-menu-icons")
TH("menu-body-words menu-body-icon jp-menu-icons", "disc", "The Status page was meant to show Tomba's state with two icons, a face for his mood and a belly for his body (normal, fat or thin), and with words for what he carried or had learned. "
   "The code of an early demo draws both icons, with the body always normal. Only the face was kept.", BODY)
TH("signboard", "guess", "For a sign that could be read, next to the plain one of the direction signs.")
TH("turning-feather", "guess", "For a feather that fell or floated while turning, instead of the still one. The Japanese demo keeps a pose of Tomba gliding, seen from above, perhaps with the Charity Wings: these drawings may have been made for it.", ("wings-glide",))
TH("tomba-moves", "guess", "Steps between two used moves, left out so that Tomba answers the buttons faster. The drawings in the water are a slow turn that the game skips.")
TH("pal-dwarf-sheet", "guess", "The dwarfs of an earlier version of the village. When their sheet was replaced, the page was taken out of the room but not out of the two files that bring the characters back after the menu.", ("pal-dwarf-sheet", "pp9-dwarfs"))
TH("pp8-monkey", "guess", "The umbrella is probably the first Funky Parasol.")
TH("pp8-yan", "disc", "The start of event 6, A Big Puddle?.", ("event-6",))
TH("pp8-man", "disc", "The same character as in the finished game. The puddle he speaks of is the one of event 6.", ("event-6", "pp8-rooms"))
TH("pp8-old-man", "guess", "Perhaps the first drawing of the 100 Year Old Man: he shares the page with the picture of the 100 Year Old Man's Hut.")

TH("item-pickups", "guess", "All three belong to the cut story of the civilization towns. That their objects were drawn suggests that Tomba was to find or receive them in the world, not only in the menu.", ("item-59", "item-61", "item-62"))
TH("stone-plants", "guess", "Ground plants that would have moved in the pig's jungle room, like the swaying plants of Masakari Jungle. The empty CLUT places suggest that they were dropped before the room was coloured.")
TH("evil-pig-weapons", "guess", "The weapons look drawn as a full turn, one picture per angle, and each pig's attacks then used only some of the angles.")
TH("old-men-sticks", "guess", "The sticks were probably drawn in many angles so that they could move with the hand. In the end the old men keep them almost still.")
TH("million-man-pose", "guess", "Perhaps for a moment in which he turns away to think.")
TH("funga-chief", "disc", "Part of a cut jungle story. The chief would judge whether Tomba had hurt his people, and ask him to find the spear he had lost (event 59). His speech, the spear and the place "
   "behind the palisade where he was most likely met are all still on the disc.", CHIEF,
   "The palette in the table is only right in lists 3 and 7: with the palette of the other jungle rooms he comes out brown and yellow.")
TH("funga-stage", "guess", "Most likely where the Funga chief was to be met: his drawings and animations are loaded in this same room, and his speech is in this area's text.", CHIEF, None)
TH("chief-speech", "disc", "The trial of a cut jungle story, probably event 184, Am I a Bad Kid?. Its Japanese hint says that friends are important, and the speech judges whether Tomba hurt the chief's friends.", CHIEF)
TH("event-184", "guess", "The chief's trial: its Japanese hint says that friends are important, and his speech judges whether Tomba hurt his friends.", CHIEF)
TH("event-59 item-140", "disc", "The spear is the goal of event 59: its hint reads \"Find the Masakari Chief's spear\". What the chief gave in return is not known.", CHIEF, None)
TH("event-60 event-61 event-186", "disc", "Part of the Masakari chain of the jungle, together with the chief's request and trial: the titles stand together in the Japanese jungle's own list.", ("event-60", "event-61", "event-186") + CHIEF[:3])
TH("event-6", "disc", "The big puddle is the pool above the waterfall, the one that Tomba reaches by swimming from Ol' Pond: in PrePre 8 Yan tells the rumour, and the man at the pond says that Tomba cannot go on to the big puddle because he cannot swim. "
   "The hint says that Tomba \"heard the story of the big puddle\", so hearing it was probably enough to start the event.", ("pp8-man", "pp8-yan", "pp8-rooms"))
# the drum
TH("item-119 item-122 item-123", "disc", "One of the three materials of the great Funga drum. The Japanese descriptions call them drum materials: leather that sounds good, hard wood, and glue that joins the two. A Civilization "
   "craftsman offers to build the drum if Tomba brings them, and the chief says he would dance if he had one.", DRUM, None)
TH("item-137", "guess", "Its Japanese name is simply Small Drum: \"small, but it sounds good\". It may be a practice or toy version of the great Funga drum, whose drawing it shares.", DRUM)
# the bomb
TH("item-108 event-74 electric-eel", "disc", "An ingredient of a bomb. In the Japanese text Dr. Gantetsu, of the cut iron town, needs a little electricity to run the machine in his hut and asks for an electric eel from the jungle, plus black "
   "water, to blow up the rusted door of the Iron Castle.", BOMB)
TH("electric-eel", "disc", "The animal to catch in event 74. In the Japanese text Dr. Gantetsu, of the cut iron town, asks for an electric eel from the jungle to run the machine that makes a bomb.", BOMB,
   "The script was first pointed out by SiergiejW (TombaEdit research).")
TH("item-59", "disc", "To catch the electric eel. In the Japanese text Dr. Gantetsu stops Tomba: \"Are you going to catch an electric eel with your bare hands? Here, take this.\" The gloves are described as safe for holding dangerous things.", BOMB, None)
TH("item-109 event-76", "disc", "The base of the bomb that Dr. Gantetsu, of the cut iron town, would make to blow up the rusted door of the Iron Castle. By its description (a strange, dangerous black water) it is most likely oil.", BOMB, None)
TH("event-100", "guess", "Its Japanese hint speaks of a door with a keyhole that will not open. It may be the rusted door of the Iron Castle, first opened with a key and later with a bomb.", ("town-17",) + BOMB[:1])
TH("item-147", "guess", "Fuel for the generator of the cut towns: their Japanese dialogue talks about fuel and coal, and the item is described as \"it seems there are stones that burn\".", TOWNS, None)
# the graffiti
TH("tunnel-glyphs", "disc", "The tiles of a floor puzzle that guarded the treasure of the underground maze. The PrePre 8 demo has an event called The Riddle of the Graffiti Floor, and a Japanese line sends the player to the graffiti rocks "
   "for the solution.", GRAF, None)
TH("graffiti-rocks", "disc", "The clues of that floor puzzle: a villager says there are six rocks in all, and that a dot is 1 and a bar is 5, in base twenty. The sixth has not been found.", GRAF,
   "18, 139 and 59 have no palette of their own, so they are shown with the one of the 2 (the stone is the same drawing).")
TH("event-67 graffiti-lines pp9-rock", "disc", "Part of the cut puzzle of the graffiti floor: read the numbers on six rocks and use them in the underground maze.", GRAF)
TH("question-bubble", "disc", "For examining things Tomba does not understand. It is still used that way in the PrePre 9 demo: Tomba looks at the graffiti rock and the \"?\" appears.", GRAF, None)
# the three sisters
TH("item-90 event-140", "disc", "The letter of event 140, A Letter to the Three Sisters. The Japanese description says it is addressed to them and that its content is strange. Who wrote it is not known.", SIS, None)
TH("event-138 event-139", "guess", "Games of the three sisters of the Trick Village: PrePre 8 calls them the three sisters of the Trick Fort. The Japanese hint of Catch Me If You Can says to keep calm and look for the exit, so it may have been a chase in a maze.", SIS)
# raft and bridge
TH("item-91 event-18", "guess", "Wood for a raft. The Japanese description says it is just the wood to make one, the hint of event 18 says to ask the lumberjack dwarf for wood, and a craftsman of the cut wood town offers to build a raft if "
   "Tomba brings the wood. No single text joins all three.", RAFT, None)
TH("woodcutter woodcutter-lines", "guess", "He would have cut the tree of event 18, The Dwarves' Help. The wood was probably for a raft: a craftsman of the cut wood town asks for it.", RAFT, None)
TH("event-52", "guess", "Only the Japanese Phoenix Mountain has this title, so the missing bridge was probably there. PrePre 8 calls it Baby Bridge?.", RAFT)
TH("event-95 event-96", "guess", "Two halves of the same obstacle on the way to the wood town. The hint of event 95 says that a broken bridge blocks the way, and a resident complains about a big rock. The raft may have been the way round.", ("event-95", "event-96", "town-11", "item-91"), "keep")
# gears
TH("item-61 event-99", "disc", "The raw material of the Iron Wheel. The Japanese text calls it a lump of iron that could make a strong tool, and the smith of the cut iron town looks for something harder than stone.", GEAR, None)
TH("item-62 event-97 event-98 clock-gears", "disc", "Part of the cut quest to mend the Clock Tower: Tomba finds the stone gears broken, the iron town's smith makes one of iron, and the clock runs again.", GEAR)
# towns
TH("town-11 town-16 town-17 town-18", "disc", "The three peoples of wood, stone and iron had fallen out. Tomba would mend the clock tower and the generator, and the towns would become one, as the movie BUNMEI.STR still shows.", TOWNS + ("event-94", "event-77"))
TH("event-94", "disc", "Making peace between the three towns: the residents say they were better friends in the past, and blame the wall for their quarrel.", TOWNS)
TH("event-77", "guess", "The machine of the reunited towns: its Japanese hint reads \"the machine that came back to life\".", TOWNS)
TH("event-89", "disc", "A visit to the green fortune-teller's hut. A resident of the cut wood town says a fortune-teller lives there, but has a condition.", ("civ-residents", "town-11"))
TH("event-83", "guess", "Its Japanese hint wonders how an iron car can be made to run, and the title list of the Dwarf Village has it too, as The Iron Car That Won't Move. It may be the mine cart of the tunnels, where some lines talk of burning water.", ("item-109",))
TH("civ-residents old-lumberjack iron-found civ-lines town-patrols", "disc", "Part of the cut towns of the Village of Civilization.", TOWNS)
# single items
TH("item-52", "guess", "Putting out the flames of the Lava Caves: the only place where it can be used. The Japanese description calls it a miracle item that calls the clouds and makes it rain. No code joins the two.", (), None)
TH("item-57 item-58", "guess", "Two halves to join into one map. The Japanese description says each is half of a large map that shows the world, so together they may have given a world map. Who had them is not known. The Japanese names also call number 57 "
   "the right half and number 58 the left, the opposite of what the drawings suggest.", ("item-57", "item-58"))
TH("item-97", "guess", "For digging something up: the Japanese text only says it is very good for digging the ground. The disc does not say where.")
TH("item-110 item-114", "guess", "One of a set of candies with a surprise effect: every one of them is described as \"you will know when you eat it\". This one's effect was never written.", tuple("item-%d" % i for i in range(110, 115)))
TH("item-111 item-112 item-113", "disc", "Healing items. The green candy shares its code with the Lunch Box and the black one with the Large Lunch Box, so those may have made the candies unnecessary.", tuple("item-%d" % i for i in range(110, 115)), None)
TH("berries", "guess", "Rarer berries that heal more: the reward code already gives them twice as much vitality. Perhaps left out to keep the game from being too easy.")
TH("item-placeholders", "disc", "The Japanese names give some of them away: an extra life (133), one more point of maximum vitality (134), a map of the underground maze (131) and a letter from the 10,000 Year Old Man (107).")
# creatures and scenery
TH("green-guide", "guess", "A second guide to choose from, or one for another part of the mansion: the ten-entry table suggests that the guide was once picked by a number, 0 or 1.", ("mansion-sombrero",), None)
TH("mansion-sombrero", "guess", "A second worker with the same lines and moves. The green guide of the same mansion is another sombrero copy of a brown-hat character, so there may have been a pair of each.", ("green-guide",))
TH("whelk", "guess", "An enemy of the flooded Trick Village, able to hide in its shell.", ("puffer-fish", "small-fish"), None)
TH("puffer-fish", "guess", "An enemy of the flooded Trick Village: it has a defeated pose. The village only keeps two kinds of fish.", ("whelk", "small-fish"))
TH("small-fish", "guess", "Living background for the same flooded village, one loop per colour.", ("whelk", "puffer-fish"), None)
TH("jellyfish octopus", "guess", "A way to come down and stand on the ground. In the game both only fly, so probably an attack or a rest that was dropped.", ("jellyfish", "octopus"), None)
TH("wind-villagers", "guess", "More lively conversations: talking and waving while the wind blows. In the game these villagers keep one pose while they talk.")
TH("hop-plant-tuft", "guess", "Decoration for Phoenix Mountain, to show that the wind blows.")
TH("golden-flower", "guess", "A flower that would open little by little, probably replaced by another way of drawing it before the picture was made.")
TH("stone-slab", "guess", "The first version of the door of this room, replaced by the 3D one.", (), None)
TH("gokart-cacti", "guess", "Roadside scenery for the go-kart race.")
TH("jungle-decor", "guess", "Moving scenery for the jungle.")
TH("event-45", "disc", "A slot machine whose prizes get better the more AP Tomba has. The Japanese lists of Baccus Village and of the Dwarf Village both have the title, so it may have stood in either.", ("jpdemo-eventicons",))
TH("event-32", "guess", "Its Japanese hint asks where the coin was blown in from by the wind, and only the Phoenix Mountain list has the title. It may be a coin found in the windy part of the mountain.", ("wind-villagers",))
TH("lost-places", "guess", "The three towns of wood, stone and iron were first a land of their own, apart from Civilization, and were joined to it later: in the finished Japanese game a resident of the Clock Tower says that the tower, the Iron Castle and the workshop together are the "
   "Land of Civilization. The Remote Island is almost surely the island with a pig's head that Tomba sees from the Watch Tower and that is drawn on the Japanese world map, and Pig Island is most likely its later name. The Land of Everlasting Spring comes last, just after the regions freed from their Evil Pig: it may be what the land of the Frozen Village turned into.",
   ("remote-island", "lost-places-events", "demo-place-list", "name-towns", "pig-island", "event-91", "event-109", "town-11", "town-16", "town-17"))
TH("remote-island", "guess", "This is the Remote Island of the demos' lists, a whole region that was cut: its five places are named after the ear, the head, the nose and the mouth, plus a great tree, and the map has an island with that head. It is most likely the Pig Island of the save list as well: "
   "the island is a pig's head and the pigs take their gold there. The five events Secret of the Island, Parts 1 to 5, and the Challenge of the Great Tree of Courage would have been played there. The island was painted out when the map was drawn again for the American game, but its movies stayed.",
   ("lost-places", "lost-places-events", "pig-island"))
TH("pig-island", "guess", "Most likely the island with a pig's head that Tomba sees from the Watch Tower and that the Japanese map still shows. It would have been a place of its own. In the finished game only the name is left, given to the walls at the top of the tower.", ("remote-island",))
TH("caterpillar-route flower-seeker-walk seven-friends-fly water-level", "guess", "An earlier version, or the end of a scene, that was replaced by the behaviour the game has now.")
TH("pp8-tombi", "guess", "He carried something large in his arms: he leans back and takes short steps. What it was is not on the disc: no object, text or code of the demos goes with it, and the move was already unused in June 1997. A box or a rock would fit the pose.", ("pp9-tombi",))
TH("pp9-tombi", "guess", "Carrying: a large, heavy thing such as a box or a rock; no object, text or code of the demos goes with it. Squatting with his hands on the ground may be the start of another lift, but in PrePre Vol. 8 the same move ends with a small jump. Balance walk, loss of balance, hanging and hand over hand are stored one after the other, as if for a rope or a beam. The vomiting is stored right before the animation of the final game in which the Kokka chicks come out of Tomba's mouth, so it may be its first version. The three weapon swings in the air use the same three directions as the swings on the ground.", ("pp8-tombi",))
TH("pp8-bird hyper-kokka", "disc", "The Kokka bird while it was being made: purple in June 1997, red in September with some other drawings, and red in the finished village.", ("pp8-bird", "hyper-kokka", "red-bird-moves"))
TH("blue-bird-moves", "guess", "A bird that could land, walk and take off again, and another end for it when it was beaten. The gliding flights look made for a bird that circles around something.", ("red-bird-moves", "pp8-bird"))
TH("red-bird-moves", "guess", "More variety for a bird that waits on its perch. The blue bird has the same look down, also unused.", ("blue-bird-moves", "pp8-bird"))
TH("mov-bunmei", "disc", "The end of the story of the three towns: Tomba brings them together. The scene that is left plays another movie, without the towns.", TOWNS + ("event-77",))
TH("jp-logs", "guess", "Logs to walk on, perhaps related to the floor puzzle of the same maze.", ("tunnel-glyphs",))
TH("yoiko2-lines", "guess", "The course was perhaps behind water, out of reach until Tomba learned to swim. The two events about the water itself, A Big Puddle? and I Can't Swim, have hints of their own on this disc.", ("motocross",))
TH("mov-100us", "guess", "A first try at the American version: subtitles on the Japanese recording, before a longer one was made.")
for n, old, en, jp, fr, level, text, see in UNTITLED:
    TH("event-%d" % n, level, text, see)

# ================================================================== the cut stories: (id, title, picture, summary, paragraphs, [(heading, ids)])
# a picture is an id of tools/unused_gfx.py, "video:" and an id of tools/unused_media.py, or "icons:" and icons
STORIES = [
    ("civilization", "The three towns of the Village of Civilization", "video:bunmei", "Three peoples who had fallen out, three towns, and a machine that would bring them together.",
     ["The biggest cut of the game. Behind the Village of Civilization there were three towns seen from above: one of wood, one of stone and one of iron. Their peoples had quarrelled, and a wall kept them apart. Tomba would do favours for all three, "
      "wake up the Civilization Machine and make them live together in one town.",
      "The people, their lines, their walks and the program of the towns are still on the disc. What is missing are the maps: no disc has them. The movie BUNMEI.STR, never played, is the only place where the towns can be seen.",
      "The idea can be followed from disc to disc. In June 1997, PrePre Vol. 8 has only titles of events. In September, Hyper Re-mix No. 12 names the three towns, in a Land of the Craftsmen of their own. In October, Dengeki D5 has the first hints, and one of them already tells the end: when the spell breaks, the three towns become one. The pictures, the program, the people and their lines first appear in the finished Japanese game of December, already without the maps."],
     [("The towns", "town-11 town-16 town-17 town-18 mov-bunmei name-towns lost-places"), ("The people", "civ-residents old-lumberjack town-patrols civ-lines iron-found"),
      ("The quests", "event-94 event-77 event-83 event-89 event-95 event-96 event-100 event-143"), ("Things to carry", "item-61 item-62 item-109 item-147 item-pickups"), ("The program", "file-infocopies")]),
    ("clock-tower", "Mending the Clock Tower", "icons:items-unused/61 item-iron-wheel/62", "The stone gears break, and somebody has to make one of iron.",
     ["The great clock of the Village of Civilization had stopped. Tomba would find its stone gears broken, take iron to the smith of the iron town, get an iron wheel from him and set the clock going again.",
      "The code that turns the gears again is complete and nobody calls it. The wheel, the iron and three event titles are left too."],
     [("The quest", "event-97 event-98 event-99"), ("Things to carry", "item-61 item-62 item-pickups"), ("The program", "clock-gears")]),
    ("electric-eel", "An electric eel, black water and a bomb", "electric-eel", "How Dr. Gantetsu would blow up the rusted door of the Iron Castle.",
     ["In the Japanese text, Dr. Gantetsu of the iron town wants to build a bomb. He needs black water, and an electric eel from the jungle to run his machine. He even lends Tomba some rubber gloves: \"Are you going to catch an electric eel with your bare hands?\"",
      "The eel has its drawings and its swim, and the three items are in the item list with names and icons."],
     [("The quest", "event-74 event-76 event-100"), ("The eel", "electric-eel"), ("Things to carry", "item-108 item-59 item-109 item-pickups")]),
    ("funga", "The Funga chief and the Masakari people", "funga-chief", "A chief behind a palisade, a lost spear and a trial.",
     ["A chief in a feather crown was waiting on a stage in Masakari Jungle. He would judge Tomba for hurting his people, and ask him to find the spear he had lost. Three more titles speak of the language, the secret and the village of the Masakari.",
      "The chief is complete: he stands, sits, talks and gets up. His drawings are loaded in the very room where his stage is, closed off behind a fence."],
     [("The chief", "funga-chief chief-speech funga-stage jungle-mask"), ("The quests", "event-59 event-184 event-60 event-61 event-186"), ("Things to carry", "item-140")]),
    ("funga-drum", "The materials of the great drum", "icons:items-unused/119 items-unused/122 items-unused/123", "Leather, wood and sap to build the Funga drum.",
     ["The great Funga drum of the finished game was going to be built out of three things: leather that sounds good, hard wood, and glue to join them. The three are still in the item list, with a small drum that nobody ever gives."],
     [("Things to carry", "item-119 item-122 item-123 item-137")]),
    ("graffiti", "The graffiti rocks and the floor puzzle", "graffiti-rocks", "Six rocks with Maya numbers, and a floor with the same signs.",
     ["Some rocks of the game have plaques with dots and bars. They are numbers in base twenty: a dot is one and a bar is five. A villager would have explained that there are six rocks, and the underground maze of the Dwarf Village had a floor with the numbers from 1 to 9 and ten symbols.",
      "In the PrePre Vol. 9 demo one of the rocks can still be examined: the camera goes close to it and Tomba wonders. In the finished game the rocks are only decoration, and the floor tiles are never drawn."],
     [("The signs", "tunnel-glyphs graffiti-rocks question-bubble"), ("The clues", "graffiti-lines event-67 pp9-rock pp8-events"), ("The place", "jp-logs")]),
    ("raft", "The woodcutter, the raft and the broken bridge", "icons:items-unused/91", "A dwarf who would cut a tree, and a craftsman who would make a raft of it.",
     ["The Dwarves' Help was an event about wood: a dwarf woodcutter offers to cut a tree, and a craftsman of the wood town would build a raft with it. Two more titles speak of ways that cannot be crossed.",
      "The woodcutter is still in the game, chopping in a place that nobody can reach."],
     [("The dwarf", "woodcutter woodcutter-lines item-91"), ("The quests", "event-18 event-52 event-95 event-96 event-130")]),
    ("sisters", "The three sisters of Trick Village", "icons:items-unused/90", "Hide and seek, a chase and a strange letter.",
     ["Three events in a row belonged to three sisters: a chase, a game of hide and seek, and a letter addressed to them whose content \"is strange\". Nothing but the titles, the hints and the letter is left."],
     [("The quests", "event-138 event-139 event-140"), ("Things to carry", "item-90")]),
    ("pigs", "Pig Town, Pig Island and the clouds", "", "Places of the Evil Pigs that are only names.",
     ["Hints without a title speak of a Pig Town and of glasses to see it with. The save screen has the name of a Pig Island with an outer wall and a tower, and two more hints talk about the earth, the sky and the inside of a cloud. In the autumn of 1997 the menus of the demos still listed a Land of the Pigs with its town, and a Remote Island. An island with the shape of a pig's head is still seen from the Watch Tower, with pigs taking gold to it, and the world map of the Japanese game still draws it. There are no rooms, no people and no lines for any of them."],
     [("The names", "pig-island remote-island lost-places lost-places-events demo-place-list"), ("The quests", "event-91 event-109 event-136 event-137")]),
    ("trick-village", "More life in the flooded Trick Village", "whelk", "Three kinds of sea creature that were never let out.",
     ["Before it is purified, Trick Village is under water and has two kinds of fish. Three more were drawn and animated for it: a whelk that hides in its shell, a puffer fish and a shoal of small fish in four colours."],
     [("The creatures", "whelk puffer-fish small-fish")]),
    ("candies", "Five candies with a surprise", "icons:%s" % " ".join("items-unused/%d" % i for i in range(110, 115)), "\"You will know when you eat it\".",
     ["Five candies, red, blue, green, black and silver, stand one after the other in the item list. Three of them still work and heal Tomba. The other two do nothing."],
     [("The candies", "item-110 item-111 item-112 item-113 item-114")]),
    ("kokka", "How the Kokka birds changed", "pp8-bird", "Purple, then red, then blue, with moves that were lost on the way.",
     ["The bird of the village began as a purple enemy in the demo of June 1997. In September it was already red and had 82 drawings, and in the October trailer purple ones sit on the eggs of the Haunted Mansion. The finished game has red birds in the village and blue ones in the mansion.",
      "The blue ones could do much more than they do: they have a walk, three gliding flights and a way of lying defeated."],
     [("The early birds", "pp8-bird hyper-kokka mov-trailer"), ("Moves that were left out", "red-bird-moves blue-bird-moves")]),
    ("tomba", "What Tomba could do", "pp9-tombi", "Carry, balance, hang, and glide with the Charity Wings.",
     ["The demos have a whole set of moves that nobody can perform: Tomba lifts something heavy and walks with it, keeps his balance on an edge, hangs from a ledge and from the ceiling hand over hand, and edges along a wall. They were drawn in June 1997, drawn again in October, and taken out before the game was finished.",
      "What he carried is on no disc. Seen from above, he could also hang from one raised arm, next to the feather of the Charity Wings."],
     [("Moves", "pp8-tombi pp9-tombi wings-glide jpdemo-topdown tomba-moves"), ("The program", "player-helpers")]),
    ("status", "Thin, fat, chick or frog", "menu-body-words", "A status page that told how Tomba was feeling.",
     ["The Status page was going to show Tomba's mood with a face and his body with a belly, and to say with a word if he was thin, fat, full of chicks or frogs. The Japanese disc has the full set of icons, the European one the words."],
     [("What is left", "menu-body-words menu-body-icon jp-menu-icons pp8-countdown")]),
    ("village", "The first Village of All Beginnings", "room-pp8-village", "Another village, other rooms, and the first drawings of people who were drawn again.",
     ["In the oldest demo the village has other houses, loose round trees and a bare slope. Two rooms hang from it: a street of thatched houses with a watch tower, which disappeared, and Ol' Pond, which was built again for the finished game.",
      "Three of its people stayed in the game with a new drawing: the Hungry Monkey, who still carries an umbrella here, Yan, and the man who teaches Tomba to swim. What was lost is the rumour that Yan tells, the one of event 6, A Big Puddle?."],
     [("The places", "pp8-village pp8-rooms early-village jp-blocks jp-tower"), ("The people", "pp8-monkey pp8-yan pp8-man pp8-old-man"), ("The story", "pp8-script pp8-events event-6 mov-opening-pp8 pp8-title")]),
]

# what each known version is worth to this site: serial -> (entry ids to link, note)
VERSION_NOTES = {
    "PCPX-96084": "The oldest known version. Studied here.", "SLPM-80167": "Studied here.", "SLPM-80165": "Studied here.", "PAPX-90023": "Studied here.", "PCPX-96093": "Studied here.", "SLPM-80186": "Studied here.",
    "SLPS-01144": "The finished Japanese game. Studied here.", "JP0747-NPJJ00566": "The Japanese game for the PlayStation Network.", "proto-us": "The first English version, never sold. Studied here.",
    "SCUS-94236": "The finished American game. Used to compare.", "SCES-01330": "The finished European game in French, German, Italian and Dutch. Its files were compared with SCES-01331: nothing more on it.",
    "SCES-01331": "The finished European game. The main source of this site.",
}
STORIES = [("story-" + _s[0],) + _s[1:] for _s in STORIES]     # their anchors never clash with an entry's
