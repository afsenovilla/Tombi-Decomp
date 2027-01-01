# The video memory, file by file

Every file that the European game (SCES-01331) puts in video memory, where it goes, which room or screen needs it, and whether the American game (SCUS-94236), the beta of 1998-02-03 and the Japanese game (SLPS-01144) have the same file. Written by `tools/vram_map.py` from the load lists `SYS/LD0*.BIN`; do not edit by hand. The unused drawings found in these files are in [CUT_CONTENT.md](CUT_CONTENT.md), "Finds in the video memory", and, with pictures, in the [index of unused content](unused/index.html).

## How it is laid out

The video memory is 1024 x 512 words of 16 bits. Places below are (x, y) and sizes are width x height **in words**. A 16 colour page holds 4 pixels per word (64 x 256 words = 256 x 256 pixels), a 256 colour
picture 2 pixels per word, and a palette colour takes one word.

| Place (words) | What is there |
|---|---|
| (0, 0) 64 x 128 | no room loads anything here; the logo, the title and "Now Loading" use it |
| (0, 128) 64 x 128 | the area's page `A000` |
| (64, 0) to (1023, 255) | the pages of the room: characters first (the character lists below bring them back after the menu), then scenery and backdrop |
| (0, 256) to (255, 511) | more pages of the room, the area's own pages (`A00x`), Tomba's current drawing |
| (128, 480) 256 x 32 | the room's palettes (`CLUTnn`): 16 blocks of 16 colours per row |
| (256, 256) 64 x 256 | `SYSTEM/A10003`, always loaded; its last 32 rows are covered by palettes |
| (320, 256) 64 x 256 | `SYSTEM/A00000`, always loaded; its last 32 rows are covered by palettes |
| (384, 256) to (1023, 511) | the two pictures sent to the screen, 320 x 256 each: (384, 256) and (704, 256) |

A palette number (CLUT) such as 0x7892 means x = (0x7892 & 0x3F) * 16, y = 0x7892 >> 6. A page number p means x = (p & 15) * 64, y = (p >> 4) * 256.
Files ending in `.GAM` are packed on the disc (`tools/gam_unpack.py`), the `.000` ones are not.

## Screens and menus

### List 0: Start-up, and always in memory

| File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|
| `SYSTEM/A00000.GAM` | (320, 256) | 64 x 256 | Small font, Tomba's vitality and score numbers, AP digits, puffs, sparks, signs, axe and boomerang | same | **differs** | **differs** |
| `SYSTEM/A00001.000` | (368, 480) | 16 x 16 | Palettes of A00000 | same | same | same |
| `SYSTEM/A00002.000` | (368, 496) | 16 x 4 | Palettes of A00000 (small font) | same | same | same |
| `SYSTEM/A10003.GAM` | (256, 256) | 64 x 256 | Flashes, gems, bubbles, fruit, feather, umbrella, "GET!!", "TRY AGAIN", pig and water effects | `SYSTEM/A00003.GAM` | **differs** | **differs** |
| `SYSTEM/A10004.000` | (352, 480) | 16 x 16 | Palettes of A10003 | `SYSTEM/A00004.000` | `SYSTEM/A00004.000` | **differs** |
| `SYSTEM/A00005.000` | (336, 496) | 16 x 9 | Palettes of the effects | same | same | **differs** |
| `SYSTEM/A00006.GAM` | (0, 0) | 384 x 256 | Whoopee Camp logo | same | same | same |
| `SYSTEM/A00007.000` | (128, 511) | 256 x 1 | Palette of A00006 | same | same | same |

### List 1: Start-up logo again

| File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|
| `SYSTEM/A00100.GAM` | (0, 0) | 384 x 256 | Whoopee Camp logo | `SYSTEM/A00006.GAM` | `SYSTEM/A00006.GAM` | `SYSTEM/A00006.GAM` |
| `SYSTEM/A00101.000` | (128, 511) | 256 x 1 | Palette of A00100 | `SYSTEM/A00007.000` | `SYSTEM/A00007.000` | `SYSTEM/A00007.000` |

### List 2: Title screen

| File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|
| `SYSTEM/A00200.GAM` | (0, 0) | 256 x 256 | Title landscape, left part | `SYSTEM/A00010.GAM` | `SYSTEM/A00010.GAM` | `SYSTEM/A00010.GAM` |
| `SYSTEM/A00201.000` | (128, 511) | 256 x 1 | Palette of A00200 | `SYSTEM/A00011.000` | `SYSTEM/A00011.000` | `SYSTEM/A00011.000` |
| `SYSTEM/A00202.000` | (256, 0) | 128 x 256 | TOMBI! logo | **differs** | **differs** | **differs** |
| `SYSTEM/A00203.000` | (128, 510) | 256 x 1 | Palette of the logo | **differs** | **differs** | **differs** |
| `SYSTEM/A00204.000` | (384, 0) | 64 x 256 | Title font and buttons | **differs** | **differs** | **differs** |
| `SYSTEM/A00205.000` | (320, 480) | 16 x 3 | Palettes of A00204 | `SYSTEM/A000132.000` | **differs** | **differs** |
| `SYSTEM/A00206.000` | (336, 480) | 16 x 8 | Palettes of A00204 | `SYSTEM/A000133.000` | **differs** | **differs** |

### List 3: Pause menu: items and events

| File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|
| `SYSTEM/A00300.000` | (128, 0) | 192 x 256 | Font, item icons and event icons | **differs** | **differs** | **differs** |
| `SYSTEM/A10301.000` | (64, 0) | 64 x 256 | Menu boards: words, mood and body icons, hand, frames | **differs** | `SYSTEM/A000131.000` | **differs** |

### List 4: Save and load screen, green

| File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|
| `SYSTEM/A00400.000` | (64, 0) | 192 x 256 | Small font, frames, GAME and LOAD icons; TOMBI! wallpaper | **differs** | **differs** | **differs** |
| `SYSTEM/A00401.000` | (256, 0) | 64 x 256 | Font | **differs** | **differs** | **differs** |
| `SYSTEM/DSPCLUT.TIM` | (288, 480) | 48 x 31 | Palettes of the menus | same | same | **differs** |
| `SYSTEM/A00402.000` | (128, 511) | 256 x 1 | Palette of the wallpaper | **differs** | **differs** | **differs** |

### List 5: Save and load screen, pink

| File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|
| `SYSTEM/A00500.000` | (64, 0) | 192 x 256 | Small font, frames, GAME and LOAD icons; TOMBI! wallpaper | **differs** | **differs** | **differs** |
| `SYSTEM/A00501.000` | (256, 0) | 64 x 256 | Font | **differs** | **differs** | **differs** |
| `SYSTEM/DSPCLUT.TIM` | (288, 480) | 48 x 31 | Palettes of the menus | same | same | **differs** |
| `SYSTEM/A00502.000` | (128, 511) | 256 x 1 | Palette of the wallpaper | **differs** | **differs** | **differs** |

### List 6: Pause menu: status

| File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|
| `SYSTEM/A00600.000` | (128, 0) | 128 x 256 | Font and item icons | **differs** | **differs** | **differs** |
| `SYSTEM/A10601.000` | (64, 0) | 64 x 256 | Menu boards (as A10301) | **differs** | `SYSTEM/A000131.000` | **differs** |

### List 7: Pause menu: map

| File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|
| `SYSTEM/A00700.000` | (128, 0) | 64 x 256 | Font | **differs** | **differs** | **differs** |
| `SYSTEM/A00701.000` | (192, 0) | 256 x 256 | World map, with the cloud that hides its parts | `SYSTEM/A00024.000` | `SYSTEM/A00024.000` | **differs** |
| `SYSTEM/A00702.000` | (128, 511) | 256 x 1 | Palette of the map | `SYSTEM/A00025.000` | `SYSTEM/A00025.000` | **differs** |
| `SYSTEM/DSPCLUT.TIM` | (288, 480) | 48 x 31 | Palettes of the menus | same | same | **differs** |
| `SYSTEM/A10703.000` | (64, 0) | 64 x 256 | Menu boards (as A10301) | **differs** | `SYSTEM/A000131.000` | **differs** |

### List 8: Options screen

| File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|
| `SYSTEM/A00800.GAM` | (128, 0) | 64 x 256 | Font | **differs** | **differs** | **differs** |
| `SYSTEM/A00801.GAM` | (384, 0) | 192 x 256 | Wallpaper of Tomba and pigs, small font, buttons | **differs** | **differs** | **differs** |
| `SYSTEM/A00802.000` | (128, 509) | 256 x 1 | Palette of the wallpaper | `SYSTEM/A00027.000` | `SYSTEM/A00027.000` | `SYSTEM/A00027.000` |
| `SYSTEM/A00803.000` | (128, 480) | 16 x 3 | Palettes of the options | `SYSTEM/A000132.000` | **differs** | **differs** |
| `SYSTEM/A00804.000` | (576, 0) | 64 x 256 | Fonts and button pictures | **differs** | **differs** | **differs** |
| `SYSTEM/A00805.000` | (304, 480) | 16 x 16 | Palettes of the options | `SYSTEM/A00029B.000` | **differs** | **differs** |

### List 9: "Now Loading" picture

| File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|
| `SYSTEM/A00900.000` | (0, 0) | 64 x 72 | The words "Now Loading" and a pig in two poses, with their palettes in the last row | `SYSTEM/A00030.000` | `SYSTEM/A00030.000` | **differs** |

### List 94: Publisher's card before the game

| File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|
| `SYSTEM/A09400.GAM` | (0, 0) | 320 x 512 | "Sony Computer Entertainment Europe Presents" | **differs** | **differs** | **differs** |
| `SYSTEM/A09401.000` | (128, 480) | 256 x 1 | Palette of A09400 | **differs** | **differs** | **differs** |

## Character pages that come back after the menu

The pause menu overwrites the first pages of the room, so each room has a list in `SYSTEM/` that puts them back. "Same as" is the room whose pages have the same words at the same place, and how many of them.

| List | File | Place | Size | Same as | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| 10 | `SYSTEM/A01000.000` | (64, 0) | 384 x 256 | AREA00 s0 Village; AREA00 s1 Forest of All Beginnings | `SYSTEM/A00031.000` | `SYSTEM/A00031.000` | **differs** |
| 11 | `SYSTEM/A01100.000` | (64, 0) | 512 x 256 | AREA00 s3 100 Year Old Man's Hut; AREA13 s1 Pig Island Cave | `SYSTEM/A00033.000` | `SYSTEM/A00033.000` | **differs** |
| 12 | `SYSTEM/A01200.000` | (64, 0) | 128 x 256 | AREA00 s4 Behind the Hut; AREA06 s0 Beach | `SYSTEM/A00056.000` | `SYSTEM/A00056.000` | `SYSTEM/A00056.000` |
| 13 | `SYSTEM/A01300.000` | (64, 0) | 128 x 256 | AREA00 s5 Ol' Pond | `SYSTEM/A00037.000` | `SYSTEM/A00037.000` | **differs** |
| 13 | `SYSTEM/A01301.000` | (256, 0) | 64 x 256 | AREA00 s5 Ol' Pond | `SYSTEM/A00038.000` | `SYSTEM/A00038.000` | `SYSTEM/A00038.000` |
| 13 | `SYSTEM/A01302.000` | (384, 0) | 64 x 256 | AREA00 s5 Ol' Pond | `SYSTEM/A00039.000` | `SYSTEM/A00039.000` | `SYSTEM/A00039.000` |
| 14 | `SYSTEM/A01400.000` | (64, 0) | 384 x 256 | AREA01 s0 Forest of 100 Flowers; AREA01 s1 Forest: right entrance | `SYSTEM/A00041.000` | `SYSTEM/A00041.000` | **differs** |
| 15 | `SYSTEM/A01500.000` | (64, 0) | 384 x 256 | AREA01 s2 Wobbly Wharf; AREA07 s2 Wobbly Wharf | `SYSTEM/A00045.000` | `SYSTEM/A00045.000` | **differs** |
| 16 | `SYSTEM/A01600.000` | (64, 0) | 384 x 256 | AREA01 s3 Watch Tower; AREA07 s3 Watch Tower (81 %) | `SYSTEM/A00049.000` | `SYSTEM/A00049.000` | **differs** |
| 17 | `SYSTEM/A01700.000` | (64, 0) | 384 x 256 | AREA01 s4 Charity Square; AREA07 s4 Charity Square | `SYSTEM/A00054.000` | `SYSTEM/A00054.000` | **differs** |
| 18 | `SYSTEM/A01800.000` | (64, 0) | 192 x 256 | AREA02 s0 Dwarf Village; AREA19 s0 Dwarf Elder's Hut (86 %) | `SYSTEM/A00061.000` | `SYSTEM/A00061.000` | **differs** |
| 18 | `SYSTEM/A01801.000` | (256, 0) | 256 x 256 | AREA02 s0 Dwarf Village; AREA19 s0 Dwarf Elder's Hut (86 %) | `SYSTEM/A00062.000` | `SYSTEM/A00062.000` | `SYSTEM/A00062.000` |
| 19 | `SYSTEM/A01900.000` | (64, 0) | 384 x 256 | AREA02 s1 Dwarf Elder's Hut (86 %) | `SYSTEM/A00067.000` | `SYSTEM/A00067.000` | **differs** |
| 20 | `SYSTEM/A02000.000` | (128, 0) | 128 x 256 | AREA02 s2 Underground Prison | `SYSTEM/A000710.000` | `SYSTEM/A000710.000` | `SYSTEM/A000710.000` |
| 20 | `SYSTEM/A02001.000` | (256, 0) | 128 x 256 | AREA02 s2 Underground Prison | `SYSTEM/A000711.000` | `SYSTEM/A000711.000` | `SYSTEM/A000711.000` |
| 21 | `SYSTEM/A02100.000` | (128, 0) | 192 x 256 | AREA02 s3 Underground Maze | `SYSTEM/A00187.000` | `SYSTEM/A00187.000` | **differs** |
| 22 | `SYSTEM/A02200.000` | (128, 0) | 128 x 256 | AREA02 s4 Million Year Old Man | `SYSTEM/A001890.000` | `SYSTEM/A001890.000` | `SYSTEM/A001890.000` |
| 22 | `SYSTEM/A02201.000` | (256, 0) | 128 x 256 | AREA02 s4 Million Year Old Man | `SYSTEM/A001891.000` | `SYSTEM/A001891.000` | `SYSTEM/A001891.000` |
| 22 | `SYSTEM/A02202.000` | (384, 0) | 64 x 256 | AREA02 s4 Million Year Old Man | `SYSTEM/A001892.000` | `SYSTEM/A001892.000` | `SYSTEM/A001892.000` |
| 23 | `SYSTEM/A02300.000` | (128, 0) | 128 x 256 | AREA02 s5 Small Strange Room | `SYSTEM/A00210.000` | `SYSTEM/A00210.000` | `SYSTEM/A00210.000` |
| 23 | `SYSTEM/A02301.000` | (256, 0) | 128 x 256 | AREA02 s5 Small Strange Room | `SYSTEM/A00211.000` | `SYSTEM/A00211.000` | `SYSTEM/A00211.000` |
| 23 | `SYSTEM/A02302.000` | (384, 0) | 64 x 256 | AREA02 s5 Small Strange Room | `SYSTEM/A00212.000` | `SYSTEM/A00212.000` | **differs** |
| 24 | `SYSTEM/A02400.000` | (64, 0) | 192 x 256 | AREA03 s0 Stormy Mountain | `SYSTEM/A00074.000` | `SYSTEM/A00074.000` | **differs** |
| 24 | `SYSTEM/A02401.000` | (256, 0) | 192 x 256 | AREA03 s0 Stormy Mountain | `SYSTEM/A00075.000` | `SYSTEM/A00075.000` | **differs** |
| 25 | `SYSTEM/A02500.000` | (64, 0) | 128 x 256 | AREA03 s1 Stormy Mountain 2; AREA03 s5 Stormy Mtn 2 (purified) | `SYSTEM/A002014.000` | `SYSTEM/A002014.000` | **differs** |
| 25 | `SYSTEM/A02501.000` | (320, 0) | 128 x 256 | AREA03 s1 Stormy Mountain 2; AREA03 s5 Stormy Mtn 2 (purified) | `SYSTEM/A002015.000` | `SYSTEM/A002015.000` | `SYSTEM/A002015.000` |
| 26 | `SYSTEM/A02600.000` | (64, 0) | 192 x 256 | AREA03 s2 Lava Caves | `SYSTEM/A00077.000` | `SYSTEM/A00077.000` | **differs** |
| 26 | `SYSTEM/A02601.000` | (256, 0) | 192 x 256 | AREA03 s2 Lava Caves | `SYSTEM/A00077A.000` | `SYSTEM/A00077A.000` | **differs** |
| 27 | `SYSTEM/A02700.000` | (64, 0) | 128 x 256 | AREA03 s3 Phoenix Nest | `SYSTEM/A00079.000` | `SYSTEM/A00079.000` | **differs** |
| 27 | `SYSTEM/A02701.000` | (320, 0) | 64 x 256 | AREA03 s3 Phoenix Nest | `SYSTEM/A00079A.000` | `SYSTEM/A00079A.000` | `SYSTEM/A00079A.000` |
| 28 | `SYSTEM/A02800.000` | (64, 0) | 192 x 256 | AREA04 s0 North side of Mansion; AREA04 s1 West side of Mansion | `SYSTEM/A00081.000` | `SYSTEM/A00081.000` | `SYSTEM/A00081.000` |
| 28 | `SYSTEM/A02801.000` | (256, 0) | 192 x 256 | AREA04 s0 North side of Mansion; AREA04 s1 West side of Mansion | `SYSTEM/A00081A.000` | `SYSTEM/A00081A.000` | **differs** |
| 30 | `SYSTEM/A03000.000` | (64, 0) | 384 x 256 | AREA04 s4 Sunny Room; AREA04 s5 Thief's Room 1 | `SYSTEM/A00082A.000` | `SYSTEM/A00082A.000` | **differs** |
| 31 | `SYSTEM/A03100.000` | (64, 0) | 384 x 256 | AREA04 s4 Sunny Room; AREA04 s5 Thief's Room 1 | `SYSTEM/A00082A.000` | `SYSTEM/A00082A.000` | **differs** |
| 32 | `SYSTEM/A03200.000` | (128, 0) | 192 x 256 | AREA04 s8 Hiding Room; AREA12 s8 Hiding Room | `AREA04/B800.000` | `AREA04/B800.000` | **differs** |
| 33 | `SYSTEM/A03300.000` | (128, 0) | 64 x 256 | AREA03 s1 Stormy Mountain 2; AREA03 s5 Stormy Mtn 2 (purified) | `SYSTEM/A001860.000` | `SYSTEM/A001860.000` | **differs** |
| 34 | `SYSTEM/A03400.000` | (64, 0) | 384 x 256 | AREA04 s4 Sunny Room; AREA04 s5 Thief's Room 1 | `SYSTEM/A00082A.000` | `SYSTEM/A00082A.000` | **differs** |
| 35 | `SYSTEM/A03500.000` | (64, 0) | 384 x 256 | AREA04 s4 Sunny Room; AREA04 s5 Thief's Room 1 | `SYSTEM/A00082A.000` | `SYSTEM/A00082A.000` | **differs** |
| 36 | `SYSTEM/A03600.000` | (64, 0) | 128 x 256 | AREA04 s15 1000 Year Old Man; AREA12 s15 1000 Year Old Man | `SYSTEM/A002012.000` | `SYSTEM/A002012.000` | **differs** |
| 37 | `SYSTEM/A03700.000` | (64, 0) | 384 x 256 | AREA04 s4 Sunny Room; AREA04 s5 Thief's Room 1 | `SYSTEM/A00082A.000` | `SYSTEM/A00082A.000` | **differs** |
| 38 | `SYSTEM/A03800.000` | (64, 0) | 384 x 256 | AREA04 s4 Sunny Room; AREA04 s5 Thief's Room 1 | `SYSTEM/A00082A.000` | `SYSTEM/A00082A.000` | **differs** |
| 39 | `SYSTEM/A03900.000` | (64, 0) | 448 x 256 | AREA05 s0 Baccus Village; AREA05 s2 Baccus Village 2 | `SYSTEM/A00083.000` | `SYSTEM/A00083.000` | **differs** |
| 40 | `SYSTEM/A04000.000` | (64, 0) | 384 x 256 | AREA05 s1 Central Park; AREA05 s3 Central Park 2 | `SYSTEM/A00087.000` | `SYSTEM/A00087.000` | **differs** |
| 41 | `SYSTEM/A04100.000` | (64, 0) | 192 x 256 | AREA06 s0 Beach | `SYSTEM/A00090.000` | `SYSTEM/A00090.000` | **differs** |
| 42 | `SYSTEM/A04200.000` | (128, 0) | 128 x 256 | AREA06 s1 Mermaid; AREA06 s2 section 2 | `SYSTEM/A002000.000` | `SYSTEM/A002000.000` | `SYSTEM/A002000.000` |
| 42 | `SYSTEM/A04201.000` | (256, 0) | 128 x 256 | AREA06 s1 Mermaid; AREA06 s2 section 2 | `SYSTEM/A002001.000` | `SYSTEM/A002001.000` | `SYSTEM/A002001.000` |
| 42 | `SYSTEM/A04202.000` | (384, 0) | 128 x 256 | AREA06 s1 Mermaid; AREA06 s2 section 2 | `SYSTEM/A002002.000` | `SYSTEM/A002002.000` | `SYSTEM/A002002.000` |
| 43 | `SYSTEM/A04300.000` | (64, 0) | 192 x 256 | AREA01 s0 Forest of 100 Flowers; AREA01 s1 Forest: right entrance | `SYSTEM/A00091.000` | `SYSTEM/A00091.000` | **differs** |
| 43 | `SYSTEM/A04301.000` | (256, 0) | 192 x 256 | AREA01 s0 Forest of 100 Flowers; AREA01 s1 Forest: right entrance | `SYSTEM/A00092.000` | `SYSTEM/A00092.000` | **differs** |
| 44 | `SYSTEM/A04400.000` | (64, 0) | 192 x 256 | AREA01 s2 Wobbly Wharf; AREA07 s2 Wobbly Wharf | `SYSTEM/A00095.000` | `SYSTEM/A00095.000` | `SYSTEM/A00095.000` |
| 44 | `SYSTEM/A04401.000` | (256, 0) | 192 x 256 | AREA01 s2 Wobbly Wharf; AREA07 s2 Wobbly Wharf | `SYSTEM/A00096.000` | `SYSTEM/A00096.000` | **differs** |
| 45 | `SYSTEM/A04500.000` | (64, 0) | 256 x 256 | AREA01 s3 Watch Tower; AREA07 s3 Watch Tower | `SYSTEM/A00099.000` | `SYSTEM/A00099.000` | **differs** |
| 45 | `SYSTEM/A04501.000` | (384, 0) | 64 x 256 | AREA01 s3 Watch Tower; AREA07 s3 Watch Tower | `SYSTEM/A00100.000` | `SYSTEM/A00100.000` | `SYSTEM/A00100.000` |
| 46 | `SYSTEM/A04600.000` | (64, 0) | 384 x 256 | AREA01 s4 Charity Square; AREA07 s4 Charity Square | `SYSTEM/A00054.000` | `SYSTEM/A00054.000` | **differs** |
| 47 | `SYSTEM/A04700.000` | (64, 0) | 192 x 256 | AREA08 s0 Baccus Lake; AREA08 s2 Baccus Lake 2 | `SYSTEM/A00109.000` | `SYSTEM/A00109.000` | **differs** |
| 48 | `SYSTEM/A04800.000` | (128, 0) | 128 x 256 | AREA08 s1 Baccus Pier; AREA08 s3 Baccus Pier 2 | `SYSTEM/A001130.000` | `SYSTEM/A001130.000` | `SYSTEM/A001130.000` |
| 48 | `SYSTEM/A04801.000` | (256, 0) | 128 x 256 | AREA08 s1 Baccus Pier; AREA08 s3 Baccus Pier 2 | `SYSTEM/A001131.000` | `SYSTEM/A001131.000` | `SYSTEM/A001131.000` |
| 48 | `SYSTEM/A04802.000` | (384, 0) | 64 x 256 | AREA08 s1 Baccus Pier; AREA08 s3 Baccus Pier 2 | `SYSTEM/A001150.000` | `SYSTEM/A001150.000` | `SYSTEM/A001150.000` |
| 49 | `SYSTEM/A04900.000` | (64, 0) | 384 x 256 | AREA09 s0 Mushroom Forest | `SYSTEM/A00119.000` | `SYSTEM/A00119.000` | **differs** |
| 50 | `SYSTEM/A05000.000` | (64, 0) | 448 x 256 | AREA09 s1 Lake | `SYSTEM/A00123.000` | `SYSTEM/A00123.000` | `SYSTEM/A00123.000` |
| 51 | `SYSTEM/A05100.000` | (128, 0) | 128 x 256 | AREA09 s2 Mansion: clock room | `SYSTEM/A001270.000` | `SYSTEM/A001270.000` | `SYSTEM/A001270.000` |
| 51 | `SYSTEM/A05101.000` | (256, 0) | 128 x 256 | AREA09 s2 Mansion: clock room | `SYSTEM/A001271.000` | `SYSTEM/A001271.000` | `SYSTEM/A001271.000` |
| 51 | `SYSTEM/A05102.000` | (384, 0) | 128 x 256 | AREA09 s2 Mansion: clock room | `SYSTEM/A001272.000` | `SYSTEM/A001272.000` | `SYSTEM/A001272.000` |
| 51 | `SYSTEM/A05103.000` | (512, 0) | 64 x 256 | AREA09 s2 Mansion: clock room | `SYSTEM/A00129.000` | `SYSTEM/A00129.000` | `SYSTEM/A00129.000` |
| 52 | `SYSTEM/A05200.000` | (128, 0) | 128 x 256 | AREA09 s3 Mansion: chandelier | `SYSTEM/A001330.000` | `SYSTEM/A001330.000` | `SYSTEM/A001330.000` |
| 52 | `SYSTEM/A05201.000` | (256, 0) | 128 x 256 | AREA09 s3 Mansion: chandelier | `SYSTEM/A001331.000` | `SYSTEM/A001331.000` | `SYSTEM/A001331.000` |
| 53 | `SYSTEM/A05300.000` | (128, 0) | 128 x 256 | AREA09 s4 Mansion: stairs down | `SYSTEM/A001400.000` | `SYSTEM/A001400.000` | `SYSTEM/A001400.000` |
| 53 | `SYSTEM/A05301.000` | (256, 0) | 128 x 256 | AREA09 s4 Mansion: stairs down | `SYSTEM/A001401.000` | `SYSTEM/A001401.000` | `SYSTEM/A001401.000` |
| 54 | `SYSTEM/A05400.000` | (128, 0) | 128 x 256 | AREA09 s5 Mansion: stairs up | `SYSTEM/A001440.000` | `SYSTEM/A001440.000` | `SYSTEM/A001440.000` |
| 54 | `SYSTEM/A05401.000` | (256, 0) | 128 x 256 | AREA09 s5 Mansion: stairs up | `SYSTEM/A001441.000` | `SYSTEM/A001441.000` | `SYSTEM/A001441.000` |
| 55 | `SYSTEM/A05500.000` | (64, 0) | 128 x 256 | AREA10 s0 Masakari Jungle; AREA10 s4 Jungle (purified) | `SYSTEM/A00136.000` | `SYSTEM/A00136.000` | **differs** |
| 55 | `SYSTEM/A05501.000` | (256, 0) | 64 x 256 | AREA10 s0 Masakari Jungle; AREA10 s4 Jungle (purified) | `SYSTEM/A00137.000` | `SYSTEM/A00137.000` | **differs** |
| 55 | `SYSTEM/A05502.000` | (384, 0) | 64 x 256 | AREA10 s0 Masakari Jungle; AREA10 s4 Jungle (purified) | `SYSTEM/A00138.000` | `SYSTEM/A00138.000` | `SYSTEM/A00137.000` |
| 56 | `SYSTEM/A05600.000` | (256, 0) | 64 x 256 | AREA10 s0 Masakari Jungle; AREA10 s1 Masakari River | `SYSTEM/A00137.000` | `SYSTEM/A00137.000` | **differs** |
| 57 | `SYSTEM/A05700.000` | (64, 0) | 256 x 256 | AREA10 s2 Old Tree Hill; AREA10 s6 Old Tree Hill (purified) | `SYSTEM/A00139.000` | `SYSTEM/A00139.000` | **differs** |
| 58 | `SYSTEM/A05800.000` | (256, 0) | 192 x 256 | AREA10 s3 Trick Village; AREA10 s7 Trick Village (purified) | `SYSTEM/A001462.000` | `SYSTEM/A001462.000` | **differs** |
| 59 | `SYSTEM/A05900.000` | (256, 0) | 192 x 256 | AREA10 s3 Trick Village; AREA10 s7 Trick Village (purified) | `SYSTEM/A001462.000` | `SYSTEM/A001462.000` | **differs** |
| 60 | `SYSTEM/A06000.000` | (128, 0) | 320 x 256 | AREA10 s8 10000 Year Old Man | `SYSTEM/A00207.000` | `SYSTEM/A00207.000` | `SYSTEM/A00207.000` |
| 61 | `SYSTEM/A06100.000` | (64, 0) | 448 x 256 | **no room**: cut Lumberjack Town | `SYSTEM/A00147.000` | `SYSTEM/A00147.000` | `SYSTEM/A00147.000` |
| 62 | `SYSTEM/A06200.000` | (128, 0) | 128 x 256 | AREA11 s1 Lumberjack Factory | `SYSTEM/A001490.000` | `SYSTEM/A001490.000` | `SYSTEM/A001490.000` |
| 62 | `SYSTEM/A06201.000` | (256, 0) | 128 x 256 | AREA11 s1 Lumberjack Factory | `SYSTEM/A001491.000` | `SYSTEM/A001491.000` | `SYSTEM/A001491.000` |
| 63 | `SYSTEM/A06300.000` | (128, 0) | 128 x 256 | AREA11 s2 Dried Wishing Well | `SYSTEM/A001510.000` | `SYSTEM/A001510.000` | `SYSTEM/A001510.000` |
| 63 | `SYSTEM/A06301.000` | (256, 0) | 128 x 256 | AREA11 s2 Dried Wishing Well | `SYSTEM/A001511.000` | `SYSTEM/A001511.000` | `SYSTEM/A001511.000` |
| 64 | `SYSTEM/A06400.000` | (64, 0) | 256 x 256 | AREA04 s7 Keyhole Room; AREA12 s0 North side of Mansion | `SYSTEM/A00218.000` | `SYSTEM/A00218.000` | **differs** |
| 65 | `SYSTEM/A06500.000` | (128, 0) | 192 x 256 | AREA04 s8 Hiding Room; AREA12 s8 Hiding Room | `AREA04/B800.000` | `AREA04/B800.000` | **differs** |
| 66 | `SYSTEM/A06600.000` | (64, 0) | 128 x 256 | AREA04 s15 1000 Year Old Man; AREA12 s15 1000 Year Old Man | `SYSTEM/A002012.000` | `SYSTEM/A002012.000` | **differs** |
| 68 | `SYSTEM/A06800.000` | (64, 0) | 192 x 256 | AREA14 s0 Evil Pig area 1 | `SYSTEM/A001742.000` | **differs** | **differs** |
| 68 | `SYSTEM/A06801.000` | (256, 0) | 192 x 256 | AREA14 s0 Evil Pig area 1 | `SYSTEM/A001743.000` | `SYSTEM/A001743.000` | **differs** |
| 69 | `SYSTEM/A06900.000` | (64, 0) | 192 x 256 | AREA14 s1 Evil Pig area 2 | `SYSTEM/A001742.000` | **differs** | **differs** |
| 69 | `SYSTEM/A06901.000` | (256, 0) | 128 x 256 | AREA14 s1 Evil Pig area 2 | `SYSTEM/A001747.000` | `SYSTEM/A001747.000` | **differs** |
| 70 | `SYSTEM/A07000.000` | (64, 0) | 192 x 256 | AREA14 s2 Evil Pig area 3 | `SYSTEM/A001742.000` | **differs** | **differs** |
| 70 | `SYSTEM/A07001.000` | (256, 0) | 192 x 256 | AREA14 s2 Evil Pig area 3 | `SYSTEM/A001751.000` | `SYSTEM/A001751.000` | **differs** |
| 71 | `SYSTEM/A07100.000` | (64, 0) | 192 x 256 | AREA14 s3 Evil Pig area 4 | `SYSTEM/A001742.000` | **differs** | **differs** |
| 71 | `SYSTEM/A07101.000` | (256, 0) | 192 x 256 | AREA14 s3 Evil Pig area 4 | `SYSTEM/A001755.000` | `SYSTEM/A001755.000` | **differs** |
| 72 | `SYSTEM/A07200.000` | (64, 0) | 192 x 256 | AREA14 s4 Evil Pig area 5 | `SYSTEM/A001742.000` | **differs** | **differs** |
| 72 | `SYSTEM/A07201.000` | (256, 0) | 192 x 256 | AREA14 s4 Evil Pig area 5 | `SYSTEM/A001759.000` | `SYSTEM/A001759.000` | **differs** |
| 73 | `SYSTEM/A07300.000` | (64, 0) | 192 x 256 | AREA14 s5 Evil Pig area 6 | `SYSTEM/A001742.000` | **differs** | **differs** |
| 73 | `SYSTEM/A07301.000` | (256, 0) | 192 x 256 | AREA14 s5 Evil Pig area 6 | `SYSTEM/A001763.000` | `SYSTEM/A001763.000` | **differs** |
| 74 | `SYSTEM/A07400.000` | (64, 0) | 192 x 256 | AREA14 s6 Evil Pig area 7 | `SYSTEM/A001742.000` | **differs** | **differs** |
| 74 | `SYSTEM/A07401.000` | (256, 0) | 192 x 256 | AREA14 s6 Evil Pig area 7 | `SYSTEM/A001767.000` | `SYSTEM/A001767.000` | **differs** |
| 75 | `SYSTEM/A07500.000` | (64, 0) | 192 x 256 | AREA14 s7 Evil Pig area 8 | `SYSTEM/A001742.000` | **differs** | **differs** |
| 75 | `SYSTEM/A07501.000` | (256, 0) | 192 x 256 | AREA14 s7 Evil Pig area 8 | `SYSTEM/A001771.000` | `SYSTEM/A001771.000` | **differs** |
| 76 | `SYSTEM/A07600.000` | (64, 0) | 320 x 256 | **no room**: cut Stonetown | `SYSTEM/A00153.000` | `SYSTEM/A00153.000` | `SYSTEM/A00153.000` |
| 76 | `SYSTEM/A07601.000` | (384, 0) | 128 x 256 | **no room**: cut Stonetown | `SYSTEM/A00154.000` | `SYSTEM/A00154.000` | `SYSTEM/A00154.000` |
| 77 | `SYSTEM/A07700.000` | (128, 0) | 128 x 256 | AREA16 s4 Clock Tower entrance | `SYSTEM/A001560.000` | `SYSTEM/A001560.000` | `SYSTEM/A001560.000` |
| 77 | `SYSTEM/A07701.000` | (256, 0) | 128 x 256 | AREA16 s4 Clock Tower entrance | `SYSTEM/A001561.000` | `SYSTEM/A001561.000` | `SYSTEM/A001561.000` |
| 77 | `SYSTEM/A07702.000` | (384, 0) | 128 x 256 | AREA16 s4 Clock Tower entrance | `SYSTEM/A00157.000` | `SYSTEM/A00157.000` | `SYSTEM/A00157.000` |
| 78 | `SYSTEM/A07800.000` | (128, 0) | 128 x 256 | AREA16 s5 Clock Tower halfway | `SYSTEM/A001590.000` | `SYSTEM/A001590.000` | `SYSTEM/A001590.000` |
| 78 | `SYSTEM/A07801.000` | (256, 0) | 128 x 256 | AREA16 s5 Clock Tower halfway | `SYSTEM/A001591.000` | `SYSTEM/A001591.000` | **differs** |
| 79 | `SYSTEM/A07900.000` | (128, 0) | 128 x 256 | AREA16 s3 Clock Tower engines; AREA16 s6 Engines (no exit) | `SYSTEM/A001610.000` | `SYSTEM/A001610.000` | `SYSTEM/A001610.000` |
| 79 | `SYSTEM/A07901.000` | (256, 0) | 128 x 256 | AREA16 s3 Clock Tower engines; AREA16 s6 Engines (no exit) | `SYSTEM/A001611.000` | `SYSTEM/A001611.000` | **differs** |
| 80 | `SYSTEM/A08000.000` | (64, 0) | 448 x 256 | **no room**: cut Iron Town | `SYSTEM/A00163.000` | `SYSTEM/A00163.000` | `SYSTEM/A00163.000` |
| 81 | `SYSTEM/A08100.000` | (128, 0) | 128 x 256 | AREA17 s1 Iron Castle entrance | `SYSTEM/A001650.000` | `SYSTEM/A001650.000` | `SYSTEM/A001650.000` |
| 81 | `SYSTEM/A08101.000` | (256, 0) | 128 x 256 | AREA17 s1 Iron Castle entrance | `SYSTEM/A001651.000` | `SYSTEM/A001651.000` | `SYSTEM/A001651.000` |
| 82 | `SYSTEM/A08200.000` | (128, 0) | 128 x 256 | AREA17 s2 Iron Castle main room | `SYSTEM/A001670.000` | `SYSTEM/A001670.000` | `SYSTEM/A001670.000` |
| 82 | `SYSTEM/A08201.000` | (256, 0) | 128 x 256 | AREA17 s2 Iron Castle main room | `SYSTEM/A001671.000` | `SYSTEM/A001671.000` | `SYSTEM/A001671.000` |
| 82 | `SYSTEM/A08202.000` | (384, 0) | 128 x 256 | AREA17 s2 Iron Castle main room | `SYSTEM/A001672.000` | `SYSTEM/A001672.000` | `SYSTEM/A001672.000` |
| 83 | `SYSTEM/A08300.000` | (128, 0) | 128 x 256 | AREA17 s3 Iron Castle left room; AREA17 s4 Iron Castle right room | `SYSTEM/A001690.000` | `SYSTEM/A001690.000` | `SYSTEM/A001690.000` |
| 83 | `SYSTEM/A08301.000` | (256, 0) | 128 x 256 | AREA17 s3 Iron Castle left room; AREA17 s4 Iron Castle right room | `SYSTEM/A001691.000` | `SYSTEM/A001691.000` | `SYSTEM/A001691.000` |
| 84 | `SYSTEM/A08400.000` | (128, 0) | 128 x 256 | AREA17 s3 Iron Castle left room; AREA17 s4 Iron Castle right room | `SYSTEM/A001690.000` | `SYSTEM/A001690.000` | `SYSTEM/A001690.000` |
| 84 | `SYSTEM/A08401.000` | (256, 0) | 128 x 256 | AREA17 s3 Iron Castle left room; AREA17 s4 Iron Castle right room | `SYSTEM/A001691.000` | `SYSTEM/A001691.000` | `SYSTEM/A001691.000` |
| 85 | `SYSTEM/A08500.000` | (128, 0) | 128 x 256 | AREA17 s5 Iron Castle engine room | `SYSTEM/A001730.000` | `SYSTEM/A001730.000` | `SYSTEM/A001730.000` |
| 85 | `SYSTEM/A08501.000` | (256, 0) | 128 x 256 | AREA17 s5 Iron Castle engine room | `SYSTEM/A001731.000` | `SYSTEM/A001731.000` | `SYSTEM/A001731.000` |
| 85 | `SYSTEM/A08502.000` | (384, 0) | 128 x 256 | AREA17 s5 Iron Castle engine room | `SYSTEM/A001732.000` | `SYSTEM/A001732.000` | `SYSTEM/A001732.000` |
| 86 | `SYSTEM/A08600.000` | (64, 0) | 320 x 256 | **no room**: interiors of the three cut towns | `SYSTEM/A00175.000` | `SYSTEM/A00175.000` | `SYSTEM/A00175.000` |
| 86 | `SYSTEM/A08601.000` | (384, 0) | 128 x 256 | **no room**: interiors of the three cut towns | `SYSTEM/A00176.000` | `SYSTEM/A00176.000` | `SYSTEM/A00176.000` |
| 88 | `SYSTEM/A08800.000` | (128, 0) | 128 x 256 | AREA18 s2 Witch's Hut | `SYSTEM/A001790.000` | `SYSTEM/A001790.000` | `SYSTEM/A001790.000` |
| 88 | `SYSTEM/A08801.000` | (256, 0) | 128 x 256 | AREA18 s2 Witch's Hut | `SYSTEM/A001791.000` | `SYSTEM/A001791.000` | `SYSTEM/A001791.000` |
| 88 | `SYSTEM/A08802.000` | (384, 0) | 64 x 256 | AREA18 s2 Witch's Hut | `SYSTEM/A001792.000` | `SYSTEM/A001792.000` | **differs** |
| 89 | `SYSTEM/A08900.000` | (128, 0) | 384 x 256 | AREA02 s0 Dwarf Village; AREA19 s0 Dwarf Elder's Hut | `AREA02/B001.000` | `AREA02/B001.000` | `AREA02/B001.000` |
| 90 | `SYSTEM/A09000.000` | (128, 0) | 256 x 256 | AREA19 s1 Dwarf Elder's Hut 2 | `AREA19/B101.000` | `AREA19/B101.000` | `AREA19/B101.000` |
| 90 | `SYSTEM/A09001.000` | (384, 0) | 64 x 256 | AREA19 s1 Dwarf Elder's Hut 2 | `SYSTEM/A001830.000` | `SYSTEM/A001830.000` | **differs** |
| 90 | `SYSTEM/A09002.000` | (448, 0) | 64 x 256 | AREA19 s1 Dwarf Elder's Hut 2 | `SYSTEM/A001831.000` | `SYSTEM/A001831.000` | **differs** |
| 91 | `SYSTEM/A09100.000` | (128, 0) | 128 x 256 | AREA19 s2 Hidden Village | `SYSTEM/A001850.000` | `SYSTEM/A001850.000` | `SYSTEM/A001850.000` |
| 91 | `SYSTEM/A09101.000` | (256, 0) | 128 x 256 | AREA19 s2 Hidden Village | `SYSTEM/A001851.000` | `SYSTEM/A001851.000` | `SYSTEM/A001851.000` |
| 91 | `SYSTEM/A09102.000` | (384, 0) | 128 x 256 | AREA19 s2 Hidden Village | `SYSTEM/A001852.000` | `SYSTEM/A001852.000` | `SYSTEM/A001852.000` |
| 92 | `SYSTEM/A09200.000` | (128, 0) | 64 x 256 | AREA03 s1 Stormy Mountain 2; AREA03 s5 Stormy Mtn 2 (purified) | `SYSTEM/A001860.000` | `SYSTEM/A001860.000` | **differs** |

## Rooms

### AREA00: Village of All Beginnings

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA00/A000.GAM` | (0, 128) | 64 x 128 | page | same | same | **differs** |
| whole area | `AREA00/A001.GAM` | (192, 256) | 64 x 256 | page | same | **differs** | **differs** |
| whole area | `AREA00/A002.GAM` | (576, 0) | 448 x 256 | page | same | **differs** | **differs** |
| whole area | `AREA00/A003.GAM` | (0, 256) | 192 x 256 | page | same | same | **differs** |
| s0 Village | `AREA00/B000.GAM` | (64, 0) | 512 x 256 | page | same | same | **differs** |
| s0 Village | `AREA00/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 Forest of All Beginnings | `AREA00/B100.GAM` | (64, 0) | 512 x 256 | page | `AREA00/B000.GAM` | `AREA00/B000.GAM` | **differs** |
| s1 Forest of All Beginnings | `AREA00/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | `AREA00/CLUT01.GAM` | **differs** | **differs** |
| s2 Forest: hut entrance | `AREA00/B200.GAM` | (64, 0) | 512 x 256 | page | `AREA00/B000.GAM` | `AREA00/B000.GAM` | **differs** |
| s2 Forest: hut entrance | `AREA00/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | `AREA00/CLUT01.GAM` | **differs** | **differs** |
| s3 100 Year Old Man's Hut | `AREA00/B300.GAM` | (64, 0) | 128 x 256 | page | same | same | **differs** |
| s3 100 Year Old Man's Hut | `AREA00/B301.000` | (192, 0) | 384 x 256 | page | same | same | same |
| s3 100 Year Old Man's Hut | `AREA00/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s4 Behind the Hut | `AREA00/B400.GAM` | (64, 0) | 128 x 256 | page | same | same | same |
| s4 Behind the Hut | `AREA00/B401.GAM` | (512, 0) | 64 x 256 | page | same | same | same |
| s4 Behind the Hut | `AREA00/CLUT05.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s5 Ol' Pond | `AREA00/B500.GAM` | (64, 0) | 128 x 256 | page | same | same | **differs** |
| s5 Ol' Pond | `AREA00/B501.GAM` | (256, 0) | 64 x 256 | page | same | same | same |
| s5 Ol' Pond | `AREA00/B502.GAM` | (384, 0) | 64 x 256 | page | same | same | same |
| s5 Ol' Pond | `AREA00/B503.GAM` | (448, 0) | 128 x 256 | page | same | same | **differs** |
| s5 Ol' Pond | `AREA00/CLUT06.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |

### AREA01: Dwarf Forest

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA01/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA01/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| whole area | `AREA01/A002.GAM` | (448, 0) | 256 x 256 | page | same | same | **differs** |
| whole area | `AREA01/A003.GAM` | (768, 0) | 128 x 256 | page | same | same | **differs** |
| whole area | `AREA01/A004.GAM` | (0, 256) | 128 x 256 | page | same | same | **differs** |
| s0 Forest of 100 Flowers | `AREA01/B000.GAM` | (64, 0) | 384 x 256 | page | same | same | **differs** |
| s0 Forest of 100 Flowers | `AREA01/B001.GAM` | (704, 0) | 64 x 256 | page | same | same | same |
| s0 Forest of 100 Flowers | `AREA01/B002.GAM` | (896, 0) | 128 x 256 | page | same | same | **differs** |
| s0 Forest of 100 Flowers | `AREA01/B003.GAM` | (128, 256) | 64 x 256 | page | same | same | **differs** |
| s0 Forest of 100 Flowers | `AREA01/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 Forest: right entrance | `AREA01/B100.GAM` | (64, 0) | 384 x 256 | page | `AREA01/B000.GAM` | `AREA01/B000.GAM` | **differs** |
| s1 Forest: right entrance | `AREA01/B101.GAM` | (704, 0) | 64 x 256 | page | `AREA01/B001.GAM` | `AREA01/B001.GAM` | `AREA01/B001.GAM` |
| s1 Forest: right entrance | `AREA01/B102.GAM` | (896, 0) | 128 x 256 | page | `AREA01/B002.GAM` | `AREA01/B002.GAM` | **differs** |
| s1 Forest: right entrance | `AREA01/B103.GAM` | (128, 256) | 64 x 256 | page | `AREA01/B003.GAM` | `AREA01/B003.GAM` | **differs** |
| s1 Forest: right entrance | `AREA01/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | `AREA01/CLUT01.GAM` | **differs** | **differs** |
| s2 Wobbly Wharf | `AREA01/B200.GAM` | (64, 0) | 384 x 256 | page | same | same | **differs** |
| s2 Wobbly Wharf | `AREA01/B201.GAM` | (704, 0) | 64 x 256 | page | same | same | same |
| s2 Wobbly Wharf | `AREA01/B202.GAM` | (896, 0) | 128 x 256 | page | same | same | **differs** |
| s2 Wobbly Wharf | `AREA01/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s3 Watch Tower | `AREA01/B300.GAM` | (64, 0) | 256 x 256 | page | same | same | **differs** |
| s3 Watch Tower | `AREA01/B301.GAM` | (384, 0) | 64 x 256 | page | `AREA01/B001.GAM` | `AREA01/B001.GAM` | `AREA01/B001.GAM` |
| s3 Watch Tower | `AREA01/B302.GAM` | (704, 0) | 64 x 256 | page | same | same | same |
| s3 Watch Tower | `AREA01/B303.GAM` | (896, 0) | 64 x 256 | page | same | same | same |
| s3 Watch Tower | `AREA01/B304.GAM` | (128, 256) | 64 x 256 | page | `AREA01/B003.GAM` | `AREA01/B003.GAM` | **differs** |
| s3 Watch Tower | `AREA01/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s4 Charity Square | `AREA01/B400.GAM` | (64, 0) | 384 x 256 | page | same | same | **differs** |
| s4 Charity Square | `AREA01/B401.GAM` | (896, 0) | 128 x 256 | page | `AREA01/B202.GAM` | `AREA01/B202.GAM` | **differs** |
| s4 Charity Square | `AREA01/B402.GAM` | (128, 256) | 64 x 256 | page | same | same | same |
| s4 Charity Square | `AREA01/CLUT05.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |

### AREA02: Dwarf Village

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA02/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| s0 Dwarf Village | `AREA02/B000.GAM` | (0, 256) | 256 x 256 | page | same | same | **differs** |
| s0 Dwarf Village | `AREA02/B001.000` | (128, 0) | 384 x 256 | page | same | same | same |
| s0 Dwarf Village | `AREA02/B002.000` | (512, 0) | 256 x 256 | page | same | same | same |
| s0 Dwarf Village | `AREA02/B003.000` | (960, 0) | 64 x 256 | page | same | same | same |
| s0 Dwarf Village | `AREA02/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | same | **differs** |
| s1 Dwarf Elder's Hut | `AREA02/B100.GAM` | (384, 0) | 256 x 256 | page | same | same | **differs** |
| s1 Dwarf Elder's Hut | `AREA02/B101.GAM` | (128, 0) | 256 x 256 | page | same | same | same |
| s1 Dwarf Elder's Hut | `AREA02/B102.GAM` | (640, 0) | 128 x 256 | page | same | same | same |
| s1 Dwarf Elder's Hut | `AREA02/B103.000` | (768, 0) | 64 x 256 | page | same | same | same |
| s1 Dwarf Elder's Hut | `AREA02/B104.GAM` | (896, 0) | 128 x 256 | page | same | same | same |
| s1 Dwarf Elder's Hut | `AREA02/B105.GAM` | (128, 256) | 128 x 256 | page | same | **differs** | **differs** |
| s1 Dwarf Elder's Hut | `AREA02/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s2 Underground Prison | `AREA02/B200.GAM` | (128, 0) | 256 x 256 | page | same | same | same |
| s2 Underground Prison | `AREA02/B201.GAM` | (896, 0) | 128 x 256 | page | `AREA02/B104.GAM` | `AREA02/B104.GAM` | `AREA02/B104.GAM` |
| s2 Underground Prison | `AREA02/B202.GAM` | (64, 256) | 192 x 256 | page | same | **differs** | **differs** |
| s2 Underground Prison | `AREA02/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s3 Underground Maze | `AREA02/B300.GAM` | (128, 0) | 192 x 256 | page | same | same | **differs** |
| s3 Underground Maze | `AREA02/B301.000` | (768, 0) | 256 x 256 | page | same | same | **differs** |
| s3 Underground Maze | `AREA02/B302.GAM` | (0, 256) | 64 x 256 | page | same | same | same |
| s3 Underground Maze | `AREA02/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | same | same | **differs** |
| s4 Million Year Old Man | `AREA02/B400.GAM` | (128, 0) | 256 x 256 | page | same | same | same |
| s4 Million Year Old Man | `AREA02/B401.GAM` | (384, 0) | 128 x 256 | page | same | same | **differs** |
| s4 Million Year Old Man | `AREA02/B402.000` | (960, 0) | 64 x 256 | page | `AREA02/B003.000` | `AREA02/B003.000` | `AREA02/B003.000` |
| s4 Million Year Old Man | `AREA02/B403.GAM` | (64, 256) | 192 x 256 | page | same | **differs** | **differs** |
| s4 Million Year Old Man | `AREA02/CLUT05.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s5 Small Strange Room | `AREA02/B500.GAM` | (128, 0) | 256 x 256 | page | same | same | same |
| s5 Small Strange Room | `AREA02/B501.GAM` | (384, 0) | 192 x 256 | page | same | **differs** | **differs** |
| s5 Small Strange Room | `AREA02/B502.GAM` | (576, 0) | 128 x 256 | page | same | same | same |
| s5 Small Strange Room | `AREA02/B503.000` | (960, 0) | 64 x 256 | page | `AREA02/B103.000` | `AREA02/B103.000` | `AREA02/B103.000` |
| s5 Small Strange Room | `AREA02/B504.GAM` | (64, 256) | 192 x 256 | page | same | **differs** | **differs** |
| s5 Small Strange Room | `AREA02/CLUT06.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |

### AREA03: Phoenix Mountain

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA03/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA03/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| whole area | `AREA03/A002.GAM` | (0, 256) | 128 x 256 | page | same | same | **differs** |
| whole area | `AREA03/A003.GAM` | (448, 0) | 64 x 256 | page | same | same | same |
| s0 Stormy Mountain | `AREA03/B000.GAM` | (64, 0) | 384 x 256 | page | same | same | **differs** |
| s0 Stormy Mountain | `AREA03/B001.GAM` | (512, 0) | 256 x 256 | page | same | same | **differs** |
| s0 Stormy Mountain | `AREA03/B002.GAM` | (832, 0) | 192 x 256 | page | same | same | same |
| s0 Stormy Mountain | `AREA03/B003.GAM` | (128, 256) | 64 x 256 | page | same | same | **differs** |
| s0 Stormy Mountain | `AREA03/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 Stormy Mountain 2 | `AREA03/B100.GAM` | (64, 0) | 128 x 256 | page | same | same | **differs** |
| s1 Stormy Mountain 2 | `AREA03/B101.GAM` | (320, 0) | 128 x 256 | page | same | same | same |
| s1 Stormy Mountain 2 | `AREA03/B102.GAM` | (512, 0) | 192 x 256 | page | same | same | **differs** |
| s1 Stormy Mountain 2 | `AREA03/B103.GAM` | (704, 0) | 320 x 256 | page | same | same | same |
| s1 Stormy Mountain 2 | `AREA03/B104.GAM` | (128, 256) | 64 x 256 | page | `AREA03/B003.GAM` | `AREA03/B003.GAM` | **differs** |
| s1 Stormy Mountain 2 | `AREA03/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s2 Lava Caves | `AREA03/B200.GAM` | (64, 0) | 256 x 256 | page | same | same | **differs** |
| s2 Lava Caves | `AREA03/B201.GAM` | (320, 0) | 128 x 256 | page | same | same | same |
| s2 Lava Caves | `AREA03/B202.GAM` | (512, 0) | 192 x 256 | page | same | same | **differs** |
| s2 Lava Caves | `AREA03/B203.GAM` | (768, 0) | 64 x 256 | page | `AREA01/B402.GAM` | `AREA01/B402.GAM` | `AREA01/B402.GAM` |
| s2 Lava Caves | `AREA03/B204.GAM` | (896, 0) | 128 x 256 | page | same | same | same |
| s2 Lava Caves | `AREA03/B205.GAM` | (128, 256) | 64 x 256 | page | same | same | **differs** |
| s2 Lava Caves | `AREA03/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s3 Phoenix Nest | `AREA03/B300.GAM` | (64, 0) | 128 x 256 | page | same | same | **differs** |
| s3 Phoenix Nest | `AREA03/B301.GAM` | (320, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s3 Phoenix Nest | `AREA03/B302.GAM` | (512, 0) | 192 x 256 | page | same | same | **differs** |
| s3 Phoenix Nest | `AREA03/B303.GAM` | (128, 256) | 64 x 256 | page | `AREA03/B003.GAM` | `AREA03/B003.GAM` | **differs** |
| s3 Phoenix Nest | `AREA03/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s4 Stormy Mtn (purified) | `AREA03/B400.GAM` | (64, 0) | 320 x 256 | page | same | same | **differs** |
| s4 Stormy Mtn (purified) | `AREA03/B401.GAM` | (512, 0) | 256 x 256 | page | `AREA03/B001.GAM` | `AREA03/B001.GAM` | **differs** |
| s4 Stormy Mtn (purified) | `AREA03/B402.GAM` | (832, 0) | 192 x 256 | page | `AREA03/B002.GAM` | `AREA03/B002.GAM` | `AREA03/B002.GAM` |
| s4 Stormy Mtn (purified) | `AREA03/B403.GAM` | (128, 256) | 64 x 256 | page | same | same | same |
| s4 Stormy Mtn (purified) | `AREA03/CLUT05.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s5 Stormy Mtn 2 (purified) | `AREA03/B500.GAM` | (64, 0) | 128 x 256 | page | `AREA03/B100.GAM` | `AREA03/B100.GAM` | **differs** |
| s5 Stormy Mtn 2 (purified) | `AREA03/B501.GAM` | (320, 0) | 128 x 256 | page | `AREA03/B101.GAM` | `AREA03/B101.GAM` | `AREA03/B101.GAM` |
| s5 Stormy Mtn 2 (purified) | `AREA03/B502.GAM` | (512, 0) | 192 x 256 | page | `AREA03/B102.GAM` | `AREA03/B102.GAM` | **differs** |
| s5 Stormy Mtn 2 (purified) | `AREA03/B503.GAM` | (704, 0) | 320 x 256 | page | `AREA03/B103.GAM` | `AREA03/B103.GAM` | `AREA03/B103.GAM` |
| s5 Stormy Mtn 2 (purified) | `AREA03/B504.GAM` | (128, 256) | 64 x 256 | page | `AREA03/B403.GAM` | `AREA03/B403.GAM` | `AREA03/B403.GAM` |
| s5 Stormy Mtn 2 (purified) | `AREA03/CLUT06.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |

### AREA04: Haunted Mansion

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA04/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA04/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| whole area | `AREA04/A002.GAM` | (448, 0) | 320 x 256 | page | same | same | **differs** |
| whole area | `AREA04/A003.GAM` | (832, 0) | 192 x 256 | page | `AREA04/A004.GAM` | `AREA04/A004.GAM` | **differs** |
| whole area | `AREA04/A004.GAM` | (0, 256) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s0 North side of Mansion | `AREA04/B000.GAM` | (64, 0) | 384 x 256 | page | same | same | **differs** |
| s0 North side of Mansion | `AREA04/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 West side of Mansion | `AREA04/B100.GAM` | (64, 0) | 384 x 256 | page | `AREA04/B000.GAM` | `AREA04/B000.GAM` | **differs** |
| s1 West side of Mansion | `AREA04/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | `AREA04/CLUT01.GAM` | **differs** | **differs** |
| s2 South side of Mansion | `AREA04/B200.GAM` | (64, 0) | 384 x 256 | page | `AREA04/B000.GAM` | `AREA04/B000.GAM` | **differs** |
| s2 South side of Mansion | `AREA04/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | `AREA04/CLUT01.GAM` | **differs** | **differs** |
| s3 East side of Mansion | `AREA04/B300.GAM` | (64, 0) | 384 x 256 | page | `AREA04/B000.GAM` | `AREA04/B000.GAM` | **differs** |
| s3 East side of Mansion | `AREA04/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | `AREA04/CLUT01.GAM` | **differs** | **differs** |
| s4 Sunny Room | `AREA04/B400.GAM` | (64, 0) | 384 x 256 | page | same | same | **differs** |
| s4 Sunny Room | `AREA04/CLUT05.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s5 Thief's Room 1 | `AREA04/B500.GAM` | (64, 0) | 384 x 256 | page | `AREA04/B400.GAM` | `AREA04/B400.GAM` | **differs** |
| s5 Thief's Room 1 | `AREA04/CLUT06.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s6 Swimming Room | `AREA04/B600.GAM` | (64, 0) | 384 x 256 | page | `AREA04/B400.GAM` | `AREA04/B400.GAM` | **differs** |
| s6 Swimming Room | `AREA04/CLUT07.GAM` | (128, 480) | 256 x 32 | palettes | `AREA04/CLUT05.GAM` | **differs** | **differs** |
| s7 Keyhole Room | `AREA04/B700.GAM` | (64, 0) | 256 x 256 | page | same | same | **differs** |
| s7 Keyhole Room | `AREA04/CLUT08.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s8 Hiding Room | `AREA04/B800.000` | (128, 0) | 192 x 256 | page | same | same | **differs** |
| s8 Hiding Room | `AREA04/CLUT09.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s9 Room of Tribulation | `AREA04/B900.GAM` | (128, 0) | 64 x 256 | page | same | same | **differs** |
| s9 Room of Tribulation | `AREA04/CLUT10.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s10 Laughing Room | `AREA04/CLUT11.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s11 Civilization Room | `AREA04/BB00.GAM` | (64, 0) | 384 x 256 | page | `AREA04/B400.GAM` | `AREA04/B400.GAM` | **differs** |
| s11 Civilization Room | `AREA04/CLUT12.GAM` | (128, 480) | 256 x 32 | palettes | `AREA04/CLUT05.GAM` | **differs** | **differs** |
| s12 Trap Room | `AREA04/BC00.GAM` | (64, 0) | 384 x 256 | page | `AREA04/B400.GAM` | `AREA04/B400.GAM` | **differs** |
| s12 Trap Room | `AREA04/BC01.GAM` | (768, 0) | 64 x 256 | page | same | same | same |
| s12 Trap Room | `AREA04/BC02.GAM` | (64, 256) | 64 x 256 | page | same | same | same |
| s12 Trap Room | `AREA04/CLUT13.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s13 Trick Room | `AREA04/CLUT14.GAM` | (128, 480) | 256 x 32 | palettes | `AREA04/CLUT11.GAM` | **differs** | **differs** |
| s14 Sun Torch Stand | `AREA04/CLUT15.GAM` | (128, 480) | 256 x 32 | palettes | `AREA04/CLUT11.GAM` | **differs** | **differs** |
| s15 1000 Year Old Man | `AREA04/BF00.GAM` | (64, 0) | 128 x 256 | page | same | same | **differs** |
| s15 1000 Year Old Man | `AREA04/CLUT16.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s16 Shadow Room | `AREA04/BG00.GAM` | (64, 0) | 384 x 256 | page | `AREA04/B400.GAM` | `AREA04/B400.GAM` | **differs** |
| s16 Shadow Room | `AREA04/CLUT17.GAM` | (128, 480) | 256 x 32 | palettes | `AREA04/CLUT05.GAM` | **differs** | **differs** |
| s17 Thief's Room 2 | `AREA04/BH00.GAM` | (64, 0) | 384 x 256 | page | `AREA04/B400.GAM` | `AREA04/B400.GAM` | **differs** |
| s17 Thief's Room 2 | `AREA04/CLUT18.GAM` | (128, 480) | 256 x 32 | palettes | `AREA04/CLUT05.GAM` | **differs** | **differs** |
| s18 Thief's Room 3 | `AREA04/BI00.GAM` | (64, 0) | 384 x 256 | page | `AREA04/B400.GAM` | `AREA04/B400.GAM` | **differs** |
| s18 Thief's Room 3 | `AREA04/CLUT19.GAM` | (128, 480) | 256 x 32 | palettes | `AREA04/CLUT05.GAM` | **differs** | **differs** |
| s19 Crying Room | `AREA04/CLUT20.GAM` | (128, 480) | 256 x 32 | palettes | `AREA04/CLUT11.GAM` | **differs** | **differs** |

### AREA05: Baccus Village

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA05/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA05/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| s0 Baccus Village | `AREA05/B000.GAM` | (64, 0) | 704 x 256 | page | same | same | **differs** |
| s0 Baccus Village | `AREA05/B001.GAM` | (0, 256) | 128 x 256 | page | same | same | **differs** |
| s0 Baccus Village | `AREA05/B002.000` | (960, 0) | 64 x 256 | page | `AREA02/B003.000` | `AREA02/B003.000` | `AREA02/B003.000` |
| s0 Baccus Village | `AREA05/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 Central Park | `AREA05/B100.GAM` | (640, 0) | 128 x 256 | page | same | same | same |
| s1 Central Park | `AREA05/B101.GAM` | (384, 0) | 128 x 256 | page | same | same | **differs** |
| s1 Central Park | `AREA05/B102.GAM` | (64, 0) | 320 x 256 | page | same | same | **differs** |
| s1 Central Park | `AREA05/B103.GAM` | (512, 0) | 64 x 256 | page | same | same | **differs** |
| s1 Central Park | `AREA05/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s2 Baccus Village 2 | `AREA05/B200.GAM` | (64, 0) | 704 x 256 | page | `AREA05/B000.GAM` | `AREA05/B000.GAM` | **differs** |
| s2 Baccus Village 2 | `AREA05/B201.GAM` | (0, 256) | 128 x 256 | page | `AREA05/B001.GAM` | `AREA05/B001.GAM` | **differs** |
| s2 Baccus Village 2 | `AREA05/B202.000` | (960, 0) | 64 x 256 | page | `AREA02/B003.000` | `AREA02/B003.000` | `AREA02/B003.000` |
| s2 Baccus Village 2 | `AREA05/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | `AREA05/CLUT01.GAM` | **differs** | **differs** |
| s3 Central Park 2 | `AREA05/B300.GAM` | (640, 0) | 128 x 256 | page | `AREA05/B100.GAM` | `AREA05/B100.GAM` | `AREA05/B100.GAM` |
| s3 Central Park 2 | `AREA05/B301.GAM` | (384, 0) | 128 x 256 | page | `AREA05/B101.GAM` | `AREA05/B101.GAM` | **differs** |
| s3 Central Park 2 | `AREA05/B302.GAM` | (64, 0) | 320 x 256 | page | `AREA05/B102.GAM` | `AREA05/B102.GAM` | **differs** |
| s3 Central Park 2 | `AREA05/B303.GAM` | (512, 0) | 64 x 256 | page | `AREA05/B103.GAM` | `AREA05/B103.GAM` | **differs** |
| s3 Central Park 2 | `AREA05/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | `AREA05/CLUT02.GAM` | **differs** | **differs** |

### AREA06: Beach

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA06/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA06/A001.GAM` | (128, 256) | 128 x 256 | page | same | **differs** | **differs** |
| s0 Beach | `AREA06/B000.GAM` | (64, 0) | 192 x 256 | page | same | same | **differs** |
| s0 Beach | `AREA06/B001.GAM` | (448, 0) | 64 x 256 | page | same | same | **differs** |
| s0 Beach | `AREA06/B002.GAM` | (896, 0) | 128 x 256 | page | same | same | same |
| s0 Beach | `AREA06/B003.GAM` | (0, 256) | 128 x 256 | page | same | same | **differs** |
| s0 Beach | `AREA06/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 Mermaid | `AREA06/B100.000` | (128, 0) | 448 x 256 | page | `AREA06/B101.000` | `AREA06/B101.000` | **differs** |
| s1 Mermaid | `AREA06/B101.000` | (576, 0) | 384 x 256 | page | `AREA06/B102.000` | `AREA06/B102.000` | `AREA06/B102.000` |
| s1 Mermaid | `AREA06/B102.GAM` | (960, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s1 Mermaid | `AREA06/B103.000` | (0, 256) | 128 x 256 | page | `AREA06/B104.000` | `AREA06/B104.000` | `AREA06/B104.000` |
| s1 Mermaid | `AREA06/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s2 section 2 | `AREA06/B200.000` | (128, 0) | 448 x 256 | page | `AREA06/B101.000` | `AREA06/B101.000` | **differs** |
| s2 section 2 | `AREA06/B201.000` | (576, 0) | 384 x 256 | page | `AREA06/B102.000` | `AREA06/B102.000` | `AREA06/B102.000` |
| s2 section 2 | `AREA06/B202.GAM` | (960, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s2 section 2 | `AREA06/B203.000` | (0, 256) | 128 x 256 | page | `AREA06/B104.000` | `AREA06/B104.000` | `AREA06/B104.000` |
| s2 section 2 | `AREA06/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | `AREA06/CLUT02.GAM` | **differs** | **differs** |

### AREA07: Dwarf Forest (purified)

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA07/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA07/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| whole area | `AREA07/A002.GAM` | (448, 0) | 256 x 256 | page | same | same | **differs** |
| whole area | `AREA07/A003.GAM` | (768, 0) | 128 x 256 | page | same | same | **differs** |
| whole area | `AREA07/A004.GAM` | (0, 256) | 128 x 256 | page | same | same | **differs** |
| s0 Forest of 100 Flowers | `AREA07/B000.GAM` | (64, 0) | 384 x 256 | page | `AREA01/B000.GAM` | `AREA01/B000.GAM` | **differs** |
| s0 Forest of 100 Flowers | `AREA07/B001.GAM` | (704, 0) | 64 x 256 | page | `AREA01/B001.GAM` | `AREA01/B001.GAM` | `AREA01/B001.GAM` |
| s0 Forest of 100 Flowers | `AREA07/B002.GAM` | (896, 0) | 128 x 256 | page | same | same | **differs** |
| s0 Forest of 100 Flowers | `AREA07/B003.GAM` | (128, 256) | 64 x 256 | page | `AREA01/B003.GAM` | `AREA01/B003.GAM` | **differs** |
| s0 Forest of 100 Flowers | `AREA07/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 Forest: right entrance | `AREA07/B100.GAM` | (64, 0) | 384 x 256 | page | `AREA01/B000.GAM` | `AREA01/B000.GAM` | **differs** |
| s1 Forest: right entrance | `AREA07/B101.GAM` | (704, 0) | 64 x 256 | page | `AREA01/B001.GAM` | `AREA01/B001.GAM` | `AREA01/B001.GAM` |
| s1 Forest: right entrance | `AREA07/B102.GAM` | (896, 0) | 128 x 256 | page | `AREA07/B002.GAM` | `AREA07/B002.GAM` | **differs** |
| s1 Forest: right entrance | `AREA07/B103.GAM` | (128, 256) | 64 x 256 | page | `AREA01/B003.GAM` | `AREA01/B003.GAM` | **differs** |
| s1 Forest: right entrance | `AREA07/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | `AREA07/CLUT01.GAM` | **differs** | **differs** |
| s2 Wobbly Wharf | `AREA07/B200.GAM` | (64, 0) | 384 x 256 | page | `AREA01/B200.GAM` | `AREA01/B200.GAM` | **differs** |
| s2 Wobbly Wharf | `AREA07/B201.GAM` | (704, 0) | 64 x 256 | page | `AREA01/B201.GAM` | `AREA01/B201.GAM` | `AREA01/B201.GAM` |
| s2 Wobbly Wharf | `AREA07/B202.GAM` | (896, 0) | 128 x 256 | page | same | same | **differs** |
| s2 Wobbly Wharf | `AREA07/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s3 Watch Tower | `AREA07/B300.GAM` | (64, 0) | 256 x 256 | page | `AREA01/B300.GAM` | `AREA01/B300.GAM` | **differs** |
| s3 Watch Tower | `AREA07/B301.GAM` | (384, 0) | 64 x 256 | page | `AREA01/B001.GAM` | `AREA01/B001.GAM` | `AREA01/B001.GAM` |
| s3 Watch Tower | `AREA07/B302.GAM` | (704, 0) | 64 x 256 | page | same | same | **differs** |
| s3 Watch Tower | `AREA07/B303.GAM` | (896, 0) | 64 x 256 | page | `AREA01/B303.GAM` | `AREA01/B303.GAM` | `AREA01/B303.GAM` |
| s3 Watch Tower | `AREA07/B304.GAM` | (128, 256) | 64 x 256 | page | `AREA01/B003.GAM` | `AREA01/B003.GAM` | **differs** |
| s3 Watch Tower | `AREA07/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s4 Charity Square | `AREA07/B400.GAM` | (64, 0) | 384 x 256 | page | `AREA01/B400.GAM` | `AREA01/B400.GAM` | **differs** |
| s4 Charity Square | `AREA07/B401.GAM` | (896, 0) | 128 x 256 | page | `AREA07/B202.GAM` | `AREA07/B202.GAM` | **differs** |
| s4 Charity Square | `AREA07/B402.GAM` | (128, 256) | 64 x 256 | page | `AREA01/B402.GAM` | `AREA01/B402.GAM` | `AREA01/B402.GAM` |
| s4 Charity Square | `AREA07/CLUT05.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |

### AREA08: Baccus Lake

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA08/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA08/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| s0 Baccus Lake | `AREA08/B000.GAM` | (64, 0) | 192 x 256 | page | same | same | **differs** |
| s0 Baccus Lake | `AREA08/B001.GAM` | (960, 0) | 64 x 256 | page | same | same | same |
| s0 Baccus Lake | `AREA08/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 Baccus Pier | `AREA08/B100.GAM` | (128, 0) | 256 x 256 | page | same | same | same |
| s1 Baccus Pier | `AREA08/B101.GAM` | (384, 0) | 128 x 256 | page | same | same | same |
| s1 Baccus Pier | `AREA08/B102.GAM` | (896, 0) | 128 x 256 | page | `AREA03/B201.GAM` | `AREA03/B201.GAM` | `AREA03/B201.GAM` |
| s1 Baccus Pier | `AREA08/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s2 Baccus Lake 2 | `AREA08/B200.GAM` | (64, 0) | 192 x 256 | page | `AREA08/B000.GAM` | `AREA08/B000.GAM` | **differs** |
| s2 Baccus Lake 2 | `AREA08/B201.GAM` | (960, 0) | 64 x 256 | page | `AREA08/B001.GAM` | `AREA08/B001.GAM` | `AREA08/B001.GAM` |
| s2 Baccus Lake 2 | `AREA08/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | `AREA08/CLUT01.GAM` | **differs** | **differs** |
| s3 Baccus Pier 2 | `AREA08/B300.GAM` | (128, 0) | 256 x 256 | page | `AREA08/B100.GAM` | `AREA08/B100.GAM` | `AREA08/B100.GAM` |
| s3 Baccus Pier 2 | `AREA08/B301.GAM` | (384, 0) | 128 x 256 | page | `AREA08/B101.GAM` | `AREA08/B101.GAM` | `AREA08/B101.GAM` |
| s3 Baccus Pier 2 | `AREA08/B302.GAM` | (896, 0) | 128 x 256 | page | `AREA03/B201.GAM` | `AREA03/B201.GAM` | `AREA03/B201.GAM` |
| s3 Baccus Pier 2 | `AREA08/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | `AREA08/CLUT02.GAM` | **differs** | **differs** |

### AREA09: Mushroom Forest and Hidden Mansion

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA09/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA09/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| s0 Mushroom Forest | `AREA09/B000.GAM` | (64, 0) | 384 x 256 | page | same | same | **differs** |
| s0 Mushroom Forest | `AREA09/B001.GAM` | (448, 0) | 320 x 256 | page | same | same | **differs** |
| s0 Mushroom Forest | `AREA09/B002.GAM` | (768, 0) | 256 x 256 | page | `AREA09/B004.GAM` | **differs** | **differs** |
| s0 Mushroom Forest | `AREA09/B003.GAM` | (0, 256) | 192 x 256 | page | `AREA09/B005.GAM` | `AREA09/B005.GAM` | **differs** |
| s0 Mushroom Forest | `AREA09/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 Lake | `AREA09/B100.GAM` | (64, 0) | 448 x 256 | page | same | same | same |
| s1 Lake | `AREA09/B101.GAM` | (512, 0) | 256 x 256 | page | same | same | same |
| s1 Lake | `AREA09/B102.GAM` | (768, 0) | 256 x 256 | page | same | same | same |
| s1 Lake | `AREA09/B103.GAM` | (832, 0) | 64 x 256 | page | same | same | **differs** |
| s1 Lake | `AREA09/B104.GAM` | (0, 256) | 128 x 256 | page | same | same | same |
| s1 Lake | `AREA09/B105.GAM` | (128, 256) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s1 Lake | `AREA09/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s2 Mansion: clock room | `AREA09/B200.GAM` | (128, 0) | 384 x 256 | page | same | same | same |
| s2 Mansion: clock room | `AREA09/B201.GAM` | (512, 0) | 64 x 256 | page | same | same | same |
| s2 Mansion: clock room | `AREA09/B202.GAM` | (64, 256) | 128 x 256 | page | same | same | same |
| s2 Mansion: clock room | `AREA09/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s3 Mansion: chandelier | `AREA09/B300.GAM` | (128, 0) | 256 x 256 | page | same | same | same |
| s3 Mansion: chandelier | `AREA09/B301.GAM` | (640, 0) | 128 x 256 | page | `AREA05/B100.GAM` | `AREA05/B100.GAM` | `AREA05/B100.GAM` |
| s3 Mansion: chandelier | `AREA09/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s4 Mansion: stairs down | `AREA09/B400.GAM` | (128, 0) | 256 x 256 | page | same | same | same |
| s4 Mansion: stairs down | `AREA09/B401.GAM` | (960, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s4 Mansion: stairs down | `AREA09/CLUT05.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s5 Mansion: stairs up | `AREA09/B500.GAM` | (128, 0) | 256 x 256 | page | same | same | same |
| s5 Mansion: stairs up | `AREA09/B501.GAM` | (960, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s5 Mansion: stairs up | `AREA09/CLUT06.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s6 Leaf Slider | `AREA09/B600.GAM` | (64, 0) | 128 x 256 | page | `AREA00/B400.GAM` | `AREA00/B400.GAM` | `AREA00/B400.GAM` |
| s6 Leaf Slider | `AREA09/B601.GAM` | (704, 0) | 64 x 256 | page | same | same | same |
| s6 Leaf Slider | `AREA09/B602.GAM` | (0, 256) | 128 x 256 | page | same | same | same |
| s6 Leaf Slider | `AREA09/CLUT07.GAM` | (128, 480) | 256 x 32 | palettes | same | same | **differs** |

### AREA10: Masakari Jungle

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA10/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA10/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| s0 Masakari Jungle | `AREA10/B000.GAM` | (64, 0) | 128 x 256 | page | same | same | **differs** |
| s0 Masakari Jungle | `AREA10/B001.GAM` | (256, 0) | 64 x 256 | page | same | same | **differs** |
| s0 Masakari Jungle | `AREA10/B002.GAM` | (384, 0) | 384 x 256 | page | same | same | **differs** |
| s0 Masakari Jungle | `AREA10/B003.GAM` | (768, 0) | 256 x 256 | page | same | **differs** | **differs** |
| s0 Masakari Jungle | `AREA10/B004.GAM` | (0, 256) | 192 x 256 | page | same | **differs** | **differs** |
| s0 Masakari Jungle | `AREA10/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 Masakari River | `AREA10/B100.GAM` | (448, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s1 Masakari River | `AREA10/B101.GAM` | (256, 0) | 64 x 256 | page | `AREA10/B001.GAM` | `AREA10/B001.GAM` | **differs** |
| s1 Masakari River | `AREA10/B102.GAM` | (704, 0) | 192 x 256 | page | same | same | **differs** |
| s1 Masakari River | `AREA10/B103.GAM` | (960, 0) | 64 x 256 | page | same | **differs** | **differs** |
| s1 Masakari River | `AREA10/B104.GAM` | (0, 256) | 192 x 256 | page | `AREA10/B004.GAM` | **differs** | **differs** |
| s1 Masakari River | `AREA10/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s2 Old Tree Hill | `AREA10/B200.GAM` | (64, 0) | 256 x 256 | page | same | same | **differs** |
| s2 Old Tree Hill | `AREA10/B201.GAM` | (448, 0) | 128 x 256 | page | same | same | same |
| s2 Old Tree Hill | `AREA10/B202.GAM` | (768, 0) | 256 x 256 | page | `AREA10/B203.GAM` | **differs** | **differs** |
| s2 Old Tree Hill | `AREA10/B203.GAM` | (0, 256) | 192 x 256 | page | `AREA10/B004.GAM` | **differs** | **differs** |
| s2 Old Tree Hill | `AREA10/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s3 Trick Village | `AREA10/B300.GAM` | (256, 0) | 320 x 256 | page | same | same | **differs** |
| s3 Trick Village | `AREA10/B301.GAM` | (768, 0) | 256 x 256 | page | `AREA10/B302.GAM` | `AREA10/B302.GAM` | **differs** |
| s3 Trick Village | `AREA10/B302.GAM` | (0, 256) | 192 x 256 | page | `AREA10/B004.GAM` | **differs** | **differs** |
| s3 Trick Village | `AREA10/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s4 Jungle (purified) | `AREA10/B400.GAM` | (64, 0) | 128 x 256 | page | `AREA10/B000.GAM` | `AREA10/B000.GAM` | **differs** |
| s4 Jungle (purified) | `AREA10/B401.GAM` | (256, 0) | 64 x 256 | page | `AREA10/B001.GAM` | `AREA10/B001.GAM` | **differs** |
| s4 Jungle (purified) | `AREA10/B402.GAM` | (384, 0) | 256 x 256 | page | same | same | `AREA10/B401.GAM` |
| s4 Jungle (purified) | `AREA10/B403.GAM` | (640, 0) | 384 x 256 | page | same | **differs** | **differs** |
| s4 Jungle (purified) | `AREA10/B404.GAM` | (0, 256) | 192 x 256 | page | `AREA10/B405.GAM` | **differs** | **differs** |
| s4 Jungle (purified) | `AREA10/CLUT05.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s5 River (purified) | `AREA10/B500.GAM` | (448, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s5 River (purified) | `AREA10/B501.GAM` | (256, 0) | 64 x 256 | page | `AREA10/B001.GAM` | `AREA10/B001.GAM` | **differs** |
| s5 River (purified) | `AREA10/B502.GAM` | (704, 0) | 192 x 256 | page | same | same | **differs** |
| s5 River (purified) | `AREA10/B503.GAM` | (960, 0) | 64 x 256 | page | same | **differs** | **differs** |
| s5 River (purified) | `AREA10/B504.GAM` | (0, 256) | 192 x 256 | page | `AREA10/B405.GAM` | **differs** | **differs** |
| s5 River (purified) | `AREA10/CLUT06.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s6 Old Tree Hill (purified) | `AREA10/B600.GAM` | (64, 0) | 256 x 256 | page | `AREA10/B200.GAM` | `AREA10/B200.GAM` | **differs** |
| s6 Old Tree Hill (purified) | `AREA10/B601.GAM` | (448, 0) | 128 x 256 | page | `AREA10/B201.GAM` | `AREA10/B201.GAM` | `AREA10/B201.GAM` |
| s6 Old Tree Hill (purified) | `AREA10/B602.GAM` | (768, 0) | 256 x 256 | page | `AREA10/B603.GAM` | **differs** | **differs** |
| s6 Old Tree Hill (purified) | `AREA10/B603.GAM` | (0, 256) | 192 x 256 | page | `AREA10/B405.GAM` | **differs** | **differs** |
| s6 Old Tree Hill (purified) | `AREA10/CLUT07.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s7 Trick Village (purified) | `AREA10/B700.GAM` | (256, 0) | 320 x 256 | page | `AREA10/B300.GAM` | `AREA10/B300.GAM` | **differs** |
| s7 Trick Village (purified) | `AREA10/B701.GAM` | (768, 0) | 256 x 256 | page | `AREA10/B302.GAM` | `AREA10/B302.GAM` | **differs** |
| s7 Trick Village (purified) | `AREA10/B702.GAM` | (0, 256) | 192 x 256 | page | `AREA10/B405.GAM` | **differs** | **differs** |
| s7 Trick Village (purified) | `AREA10/CLUT08.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s8 10000 Year Old Man | `AREA10/B800.GAM` | (448, 0) | 64 x 256 | page | same | same | **differs** |
| s8 10000 Year Old Man | `AREA10/B801.GAM` | (128, 0) | 320 x 256 | page | same | same | same |
| s8 10000 Year Old Man | `AREA10/B802.GAM` | (768, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s8 10000 Year Old Man | `AREA10/CLUT09.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |

### AREA11: Lumberjack Town

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA11/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA11/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| s1 Lumberjack Factory | `AREA11/B100.GAM` | (512, 0) | 128 x 256 | page | same | same | same |
| s1 Lumberjack Factory | `AREA11/B101.GAM` | (832, 0) | 192 x 256 | page | same | same | **differs** |
| s1 Lumberjack Factory | `AREA11/B102.000` | (128, 0) | 256 x 256 | page | same | same | same |
| s1 Lumberjack Factory | `AREA11/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s2 Dried Wishing Well | `AREA11/B200.GAM` | (128, 0) | 256 x 256 | page | same | same | same |
| s2 Dried Wishing Well | `AREA11/B201.GAM` | (832, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s2 Dried Wishing Well | `AREA11/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |

### AREA12: Haunted Mansion (purified)

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA12/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA12/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| whole area | `AREA12/A002.GAM` | (448, 0) | 320 x 256 | page | `AREA12/A003.GAM` | `AREA12/A003.GAM` | **differs** |
| whole area | `AREA12/A003.GAM` | (832, 0) | 192 x 256 | page | `AREA12/A004.GAM` | `AREA12/A004.GAM` | **differs** |
| whole area | `AREA12/A004.GAM` | (0, 256) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s0 North side of Mansion | `AREA12/B000.GAM` | (64, 0) | 256 x 256 | page | `AREA04/B700.GAM` | `AREA04/B700.GAM` | **differs** |
| s0 North side of Mansion | `AREA12/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 West side of Mansion | `AREA12/B100.GAM` | (64, 0) | 256 x 256 | page | `AREA04/B700.GAM` | `AREA04/B700.GAM` | **differs** |
| s1 West side of Mansion | `AREA12/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT01.GAM` | **differs** | **differs** |
| s2 South side of Mansion | `AREA12/B200.GAM` | (64, 0) | 256 x 256 | page | `AREA04/B700.GAM` | `AREA04/B700.GAM` | **differs** |
| s2 South side of Mansion | `AREA12/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT01.GAM` | **differs** | **differs** |
| s3 East side of Mansion | `AREA12/B300.GAM` | (64, 0) | 256 x 256 | page | `AREA04/B700.GAM` | `AREA04/B700.GAM` | **differs** |
| s3 East side of Mansion | `AREA12/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT01.GAM` | **differs** | **differs** |
| s4 Sunny Room | `AREA12/B400.GAM` | (64, 0) | 256 x 256 | page | `AREA04/B700.GAM` | `AREA04/B700.GAM` | **differs** |
| s4 Sunny Room | `AREA12/CLUT05.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT01.GAM` | **differs** | **differs** |
| s5 Thief's Room 1 | `AREA12/B500.GAM` | (64, 0) | 256 x 256 | page | `AREA04/B700.GAM` | `AREA04/B700.GAM` | **differs** |
| s5 Thief's Room 1 | `AREA12/CLUT06.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT01.GAM` | **differs** | **differs** |
| s6 Swimming Room | `AREA12/B600.GAM` | (64, 0) | 256 x 256 | page | `AREA04/B700.GAM` | `AREA04/B700.GAM` | **differs** |
| s6 Swimming Room | `AREA12/CLUT07.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT01.GAM` | **differs** | **differs** |
| s7 Keyhole Room | `AREA12/B700.GAM` | (64, 0) | 256 x 256 | page | `AREA04/B700.GAM` | `AREA04/B700.GAM` | **differs** |
| s7 Keyhole Room | `AREA12/CLUT08.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT01.GAM` | **differs** | **differs** |
| s8 Hiding Room | `AREA12/B800.000` | (128, 0) | 192 x 256 | page | `AREA04/B800.000` | `AREA04/B800.000` | **differs** |
| s8 Hiding Room | `AREA12/CLUT09.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s9 Room of Tribulation | `AREA12/B900.GAM` | (128, 0) | 64 x 256 | page | `AREA04/B900.GAM` | `AREA04/B900.GAM` | **differs** |
| s9 Room of Tribulation | `AREA12/CLUT10.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s10 Laughing Room | `AREA12/CLUT11.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s11 Civilization Room | `AREA12/BB00.GAM` | (64, 0) | 256 x 256 | page | `AREA04/B700.GAM` | `AREA04/B700.GAM` | **differs** |
| s11 Civilization Room | `AREA12/CLUT12.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT01.GAM` | **differs** | **differs** |
| s12 Trap Room | `AREA12/BC00.GAM` | (64, 0) | 256 x 256 | page | `AREA04/B700.GAM` | `AREA04/B700.GAM` | **differs** |
| s12 Trap Room | `AREA12/BC01.GAM` | (768, 0) | 64 x 256 | page | `AREA04/BC01.GAM` | `AREA04/BC01.GAM` | `AREA04/BC01.GAM` |
| s12 Trap Room | `AREA12/BC02.GAM` | (64, 256) | 64 x 256 | page | `AREA04/BC02.GAM` | `AREA04/BC02.GAM` | `AREA04/BC02.GAM` |
| s12 Trap Room | `AREA12/CLUT13.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s13 Trick Room | `AREA12/CLUT14.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT11.GAM` | **differs** | **differs** |
| s14 Sun Torch Stand | `AREA12/CLUT15.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT11.GAM` | **differs** | **differs** |
| s15 1000 Year Old Man | `AREA12/BF00.GAM` | (64, 0) | 128 x 256 | page | `AREA04/BF00.GAM` | `AREA04/BF00.GAM` | **differs** |
| s15 1000 Year Old Man | `AREA12/CLUT16.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s16 Shadow Room | `AREA12/CLUT17.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT11.GAM` | **differs** | **differs** |
| s17 Thief's Room 2 | `AREA12/BH00.GAM` | (64, 0) | 256 x 256 | page | `AREA04/B700.GAM` | `AREA04/B700.GAM` | **differs** |
| s17 Thief's Room 2 | `AREA12/CLUT18.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT01.GAM` | **differs** | **differs** |
| s18 Thief's Room 3 | `AREA12/BI00.GAM` | (64, 0) | 256 x 256 | page | `AREA04/B700.GAM` | `AREA04/B700.GAM` | **differs** |
| s18 Thief's Room 3 | `AREA12/CLUT19.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT01.GAM` | **differs** | **differs** |
| s19 Crying Room | `AREA12/CLUT20.GAM` | (128, 480) | 256 x 32 | palettes | `AREA12/CLUT11.GAM` | **differs** | **differs** |

### AREA13: Pig Island

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA13/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA13/A001.GAM` | (832, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| whole area | `AREA13/A002.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| s0 Pig Island | `AREA13/B100.GAM` | (448, 0) | 64 x 256 | page | same | same | same |
| s0 Pig Island | `AREA13/B101.GAM` | (896, 0) | 128 x 256 | page | same | same | **differs** |
| s0 Pig Island | `AREA13/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 Pig Island Cave | `AREA13/B300.GAM` | (64, 0) | 128 x 256 | page | `AREA00/B300.GAM` | `AREA00/B300.GAM` | **differs** |
| s1 Pig Island Cave | `AREA13/B301.000` | (192, 0) | 256 x 256 | page | same | same | same |
| s1 Pig Island Cave | `AREA13/B302.000` | (448, 0) | 384 x 256 | page | same | **differs** | **differs** |
| s1 Pig Island Cave | `AREA13/B303.GAM` | (896, 0) | 64 x 256 | page | **differs** | **differs** | **differs** |
| s1 Pig Island Cave | `AREA13/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |

### AREA14: Evil Pig rooms

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA14/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA14/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| whole area | `AREA14/A002.GAM` | (64, 0) | 192 x 256 | page | same | **differs** | **differs** |
| whole area | `AREA14/A003.GAM` | (512, 0) | 192 x 256 | page | same | same | same |
| s0 Evil Pig area 1 | `AREA14/B000.GAM` | (256, 0) | 192 x 256 | page | same | same | **differs** |
| s0 Evil Pig area 1 | `AREA14/B001.GAM` | (896, 0) | 128 x 256 | page | same | same | **differs** |
| s0 Evil Pig area 1 | `AREA14/B002.GAM` | (0, 256) | 64 x 256 | page | same | same | same |
| s0 Evil Pig area 1 | `AREA14/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s1 Evil Pig area 2 | `AREA14/B100.GAM` | (256, 0) | 128 x 256 | page | same | same | **differs** |
| s1 Evil Pig area 2 | `AREA14/B101.GAM` | (832, 0) | 192 x 256 | page | `AREA14/B102.GAM` | `AREA14/B102.GAM` | **differs** |
| s1 Evil Pig area 2 | `AREA14/B102.GAM` | (0, 256) | 64 x 256 | page | `AREA14/B103.GAM` | `AREA14/B103.GAM` | `AREA14/B103.GAM` |
| s1 Evil Pig area 2 | `AREA14/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s2 Evil Pig area 3 | `AREA14/B200.GAM` | (256, 0) | 256 x 256 | page | same | same | **differs** |
| s2 Evil Pig area 3 | `AREA14/B201.GAM` | (896, 0) | 128 x 256 | page | same | same | **differs** |
| s2 Evil Pig area 3 | `AREA14/B202.GAM` | (0, 256) | 64 x 256 | page | same | same | **differs** |
| s2 Evil Pig area 3 | `AREA14/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s3 Evil Pig area 4 | `AREA14/B300.GAM` | (256, 0) | 256 x 256 | page | same | same | **differs** |
| s3 Evil Pig area 4 | `AREA14/B301.GAM` | (768, 0) | 256 x 256 | page | same | same | **differs** |
| s3 Evil Pig area 4 | `AREA14/B302.GAM` | (0, 256) | 64 x 256 | page | same | same | same |
| s3 Evil Pig area 4 | `AREA14/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s4 Evil Pig area 5 | `AREA14/B400.GAM` | (256, 0) | 192 x 256 | page | same | same | **differs** |
| s4 Evil Pig area 5 | `AREA14/B401.GAM` | (832, 0) | 192 x 256 | page | same | same | **differs** |
| s4 Evil Pig area 5 | `AREA14/CLUT05.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s5 Evil Pig area 6 | `AREA14/B500.GAM` | (256, 0) | 192 x 256 | page | same | same | **differs** |
| s5 Evil Pig area 6 | `AREA14/B501.GAM` | (704, 0) | 320 x 256 | page | same | same | **differs** |
| s5 Evil Pig area 6 | `AREA14/CLUT06.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s6 Evil Pig area 7 | `AREA14/B600.GAM` | (256, 0) | 256 x 256 | page | same | same | **differs** |
| s6 Evil Pig area 7 | `AREA14/B601.GAM` | (832, 0) | 192 x 256 | page | same | same | **differs** |
| s6 Evil Pig area 7 | `AREA14/CLUT07.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s7 Evil Pig area 8 | `AREA14/B700.GAM` | (256, 0) | 256 x 256 | page | same | same | **differs** |
| s7 Evil Pig area 8 | `AREA14/B701.GAM` | (832, 0) | 192 x 256 | page | same | same | **differs** |
| s7 Evil Pig area 8 | `AREA14/B702.GAM` | (0, 256) | 128 x 256 | page | `AREA14/B.GAM` | `AREA14/B.GAM` | `AREA14/B.GAM` |
| s7 Evil Pig area 8 | `AREA14/CLUT08.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |

### AREA16: Stonetown and Clock Tower

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA16/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA16/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| s3 Clock Tower engines | `AREA16/B300.000` | (128, 0) | 256 x 256 | page | same | same | **differs** |
| s3 Clock Tower engines | `AREA16/B301.GAM` | (960, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s3 Clock Tower engines | `AREA16/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s4 Clock Tower entrance | `AREA16/B400.000` | (128, 0) | 256 x 256 | page | same | same | same |
| s4 Clock Tower entrance | `AREA16/B401.000` | (384, 0) | 256 x 256 | page | same | same | same |
| s4 Clock Tower entrance | `AREA16/B402.000` | (640, 0) | 256 x 256 | page | same | same | same |
| s4 Clock Tower entrance | `AREA16/B403.GAM` | (960, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| s4 Clock Tower entrance | `AREA16/CLUT05.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s5 Clock Tower halfway | `AREA16/B500.000` | (128, 0) | 256 x 256 | page | same | same | **differs** |
| s5 Clock Tower halfway | `AREA16/B501.000` | (832, 0) | 192 x 256 | page | same | same | **differs** |
| s5 Clock Tower halfway | `AREA16/B502.GAM` | (0, 256) | 64 x 256 | page | same | same | **differs** |
| s5 Clock Tower halfway | `AREA16/B503.GAM` | (128, 256) | 64 x 256 | page | `AREA01/B402.GAM` | `AREA01/B402.GAM` | `AREA01/B402.GAM` |
| s5 Clock Tower halfway | `AREA16/CLUT06.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s6 Engines (no exit) | `AREA16/B600.000` | (128, 0) | 256 x 256 | page | `AREA16/B300.000` | `AREA16/B300.000` | **differs** |
| s6 Engines (no exit) | `AREA16/B601.GAM` | (832, 0) | 192 x 256 | page | same | same | **differs** |
| s6 Engines (no exit) | `AREA16/B602.GAM` | (0, 256) | 64 x 256 | page | `AREA16/B502.GAM` | `AREA16/B502.GAM` | **differs** |
| s6 Engines (no exit) | `AREA16/CLUT07.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |

### AREA17: Iron Town and Iron Castle

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA17/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA17/A001.GAM` | (704, 0) | 64 x 256 | page | `AREA02/B302.GAM` | `AREA02/B302.GAM` | `AREA02/B302.GAM` |
| whole area | `AREA17/A002.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| s1 Iron Castle entrance | `AREA17/B100.GAM` | (128, 0) | 256 x 256 | page | same | same | same |
| s1 Iron Castle entrance | `AREA17/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s2 Iron Castle main room | `AREA17/B200.GAM` | (128, 0) | 512 x 256 | page | same | same | same |
| s2 Iron Castle main room | `AREA17/B201.GAM` | (832, 0) | 192 x 256 | page | same | same | **differs** |
| s2 Iron Castle main room | `AREA17/B202.GAM` | (0, 256) | 64 x 256 | page | `AREA16/B502.GAM` | `AREA16/B502.GAM` | **differs** |
| s2 Iron Castle main room | `AREA17/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s3 Iron Castle left room | `AREA17/B300.GAM` | (128, 0) | 256 x 256 | page | same | same | same |
| s3 Iron Castle left room | `AREA17/CLUT04.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s4 Iron Castle right room | `AREA17/B400.GAM` | (128, 0) | 256 x 256 | page | `AREA17/B300.GAM` | `AREA17/B300.GAM` | `AREA17/B300.GAM` |
| s4 Iron Castle right room | `AREA17/CLUT05.GAM` | (128, 480) | 256 x 32 | palettes | `AREA17/CLUT04.GAM` | **differs** | **differs** |
| s5 Iron Castle engine room | `AREA17/B500.GAM` | (128, 0) | 384 x 256 | page | same | same | same |
| s5 Iron Castle engine room | `AREA17/B501.GAM` | (832, 0) | 192 x 256 | page | `AREA17/B201.GAM` | `AREA17/B201.GAM` | **differs** |
| s5 Iron Castle engine room | `AREA17/B502.GAM` | (0, 256) | 64 x 256 | page | `AREA16/B502.GAM` | `AREA16/B502.GAM` | **differs** |
| s5 Iron Castle engine room | `AREA17/CLUT06.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |

### AREA18: Village of Civilization

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA18/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| whole area | `AREA18/A001.GAM` | (192, 256) | 64 x 256 | page | `AREA00/A001.GAM` | **differs** | **differs** |
| s1 Y Crossing | `AREA18/B100.GAM` | (640, 0) | 128 x 256 | page | `AREA18/B101.GAM` | **differs** | **differs** |
| s1 Y Crossing | `AREA18/B101.GAM` | (768, 0) | 256 x 256 | page | `AREA18/B102.GAM` | **differs** | **differs** |
| s1 Y Crossing | `AREA18/B102.GAM` | (0, 256) | 64 x 256 | page | `AREA16/B502.GAM` | `AREA16/B502.GAM` | **differs** |
| s1 Y Crossing | `AREA18/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s2 Witch's Hut | `AREA18/B200.GAM` | (128, 0) | 384 x 256 | page | same | same | **differs** |
| s2 Witch's Hut | `AREA18/B201.GAM` | (512, 0) | 128 x 256 | page | same | same | same |
| s2 Witch's Hut | `AREA18/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |

### AREA19: Hidden Village

| Loaded for | File | Place | Size | What | USA | Beta | Japan |
|---|---|---|---|---|---|---|---|
| whole area | `AREA19/A000.GAM` | (0, 128) | 64 x 128 | page | `AREA00/A000.GAM` | `AREA00/A000.GAM` | **differs** |
| s0 Dwarf Elder's Hut | `AREA19/B000.GAM` | (0, 256) | 256 x 256 | page | `AREA02/B000.GAM` | `AREA02/B000.GAM` | **differs** |
| s0 Dwarf Elder's Hut | `AREA19/B001.000` | (128, 0) | 384 x 256 | page | `AREA02/B001.000` | `AREA02/B001.000` | `AREA02/B001.000` |
| s0 Dwarf Elder's Hut | `AREA19/B002.000` | (512, 0) | 256 x 256 | page | same | **differs** | **differs** |
| s0 Dwarf Elder's Hut | `AREA19/B003.GAM` | (896, 0) | 128 x 256 | page | `AREA02/B104.GAM` | `AREA02/B104.GAM` | `AREA02/B104.GAM` |
| s0 Dwarf Elder's Hut | `AREA19/CLUT01.GAM` | (128, 480) | 256 x 32 | palettes | `AREA02/CLUT01.GAM` | `AREA02/CLUT01.GAM` | **differs** |
| s1 Dwarf Elder's Hut 2 | `AREA19/B100.GAM` | (384, 0) | 256 x 256 | page | `AREA02/B100.GAM` | `AREA02/B100.GAM` | **differs** |
| s1 Dwarf Elder's Hut 2 | `AREA19/B101.000` | (128, 0) | 256 x 256 | page | same | same | same |
| s1 Dwarf Elder's Hut 2 | `AREA19/B102.GAM` | (640, 0) | 128 x 256 | page | same | same | same |
| s1 Dwarf Elder's Hut 2 | `AREA19/B103.000` | (768, 0) | 64 x 256 | page | `AREA02/B103.000` | `AREA02/B103.000` | `AREA02/B103.000` |
| s1 Dwarf Elder's Hut 2 | `AREA19/B104.GAM` | (896, 0) | 128 x 256 | page | `AREA02/B104.GAM` | `AREA02/B104.GAM` | `AREA02/B104.GAM` |
| s1 Dwarf Elder's Hut 2 | `AREA19/B105.GAM` | (128, 256) | 128 x 256 | page | `AREA02/B105.GAM` | **differs** | **differs** |
| s1 Dwarf Elder's Hut 2 | `AREA19/CLUT02.GAM` | (128, 480) | 256 x 32 | palettes | same | **differs** | **differs** |
| s2 Hidden Village | `AREA19/B200.000` | (128, 0) | 384 x 256 | page | `AREA19/B201.000` | `AREA19/B201.000` | `AREA19/B201.000` |
| s2 Hidden Village | `AREA19/B201.000` | (512, 0) | 256 x 256 | page | `AREA19/B202.000` | `AREA19/B202.000` | **differs** |
| s2 Hidden Village | `AREA19/B202.000` | (0, 256) | 192 x 256 | page | `AREA19/B203.000` | `AREA19/B203.000` | **differs** |
| s2 Hidden Village | `AREA19/B203.000` | (960, 0) | 64 x 256 | page | `AREA19/B204.000` | `AREA19/B204.000` | `AREA19/B204.000` |
| s2 Hidden Village | `AREA19/CLUT03.GAM` | (128, 480) | 256 x 32 | palettes | same | same | **differs** |

## Differences between the discs

| Disc | Files of the European game with the same contents | Files that differ |
|---|---|---|
| USA | 639 | 21 |
| Beta | 468 | 192 |
| Japan | 206 | 454 |

What those differences are, from comparing the drawings with `tools/vram_diff.py` (it lists what a disc's pages have and the reference discs have nowhere):

- **USA**: the Tomba! title logo, the "TM" and some letters of the options page. No other drawing changes.
- **French, German, Italian and Dutch disc (SCES-01330)**: all 660 files are the same as on the European English and Spanish disc.
- **First European revision, as sold on Steam**: the button letters of five font pages, and one colour in the palettes that draw buttons. Those are changes of the Steam edition.
- **Beta of 1998-02-03**: older sparks and puffs, grass bushes of the jungle and of Phoenix Mountain, the skirt of a statue (AREA02/B501), a rock (AREA19/B002) and the title. All of them are earlier versions of drawings in use.
- **Japan**: the West redrew or retouched many drawings: darker outlines on characters (Evil Pigs, villagers, cherubs), palms, trees, grass, caterpillars, fires, the fish page. The poses are the same. The menu pages have Japanese
  words, and the fat and thin body icons that the Western page lost.

The demo discs have fewer files and other names, so they were compared drawing by drawing:

| Disc | What its pages have that no finished game has |
|---|---|
| PrePre Vol. 8 (PCPX-96084) | monkey with an umbrella, Yan, big man with a bundle, early old man, the first Kokka bird (purple), first vitality meter (dial from 8 to 1), first title landscape, earliest event icons |
| PrePre Vol. 9 (PCPX-96093) | dwarf sheet, axes, "AP" door, carved symbols, 84 drawings of Tomba |
| Japanese demo (SLPM-80165) and Dengeki PlayStation D5 (SLPM-80186) | start-up notice, earlier "you are here" marker of the map, older item and event icons. Both discs have the same drawings |
| Yoi Ko to Yoi Otona no PlayStation Taikenban Vol. 2 (PAPX-90023) | nearly the same as the Japanese demo |
| Hyper PlayStation Re-mix No. 12 (SLPM-80167) | first vitality meter and early icons, 96 % the same page as PrePre 8; older pieces of scenery |

## Unused drawings in the files above

| File | What |
|---|---|
| `SYSTEM/A10003.GAM` | umbrella; GET!! label; frames 160-168 of the feather |
| `SYSTEM/A00000.GAM` | signboard with writing; letters of the debug font |
| `SYSTEM/A10301.000` | seven status words; body icon |
| `SYSTEM/A01800.000` | older dwarf sheet |
| `SYSTEM/A01900.000` | older dwarf sheet (first 256 columns) |
| SYSTEM/A00014.000 (Japan) | fat and thin body icons, tornado |

Those in the room pages (bulbs, staffs, mask, pitchfork, gloves and others) are in the table of [CUT_CONTENT.md](CUT_CONTENT.md).
