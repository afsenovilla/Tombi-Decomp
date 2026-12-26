/* Which poses of the second game's pig (group 23 of its area A00, 407 of them) stand for the frames of the first game's
   pig sprites.  family (a sprite bank's layout), first and last frame, LOOP / ONCE / FREE, first and last pose, for LOOP
   the turns of the poses in one turn of the frames and for FREE the ticks of each pose, yaw (0 = side on, 1024 = to the
   screen), face, what is held, FEET / LOW / TOP / MID; the lean forward; the fork: degrees back from upright, less than 0 forward, UP = upright on the ground,
   0 = as the pose holds it */
/* ---- the villages, the Phoenix Mountain, the masked town... (areas 0, 1, 4, 7) */
{ KOMA, 2, 9, LOOP, 299, 312, 1, 0, EYES, FORK, FEET, 0, 55 },        /* walking */
{ KOMA, 10, 17, LOOP, 0, 7, 1, 0, EYES, FORK, FEET, 0, 75 },          /* running */
{ KOMA, 18, 25, LOOP, 24, 31, 1, 0, EYES, FORK, FEET, 0, -90 },        /* charging, fork first */
{ KOMA, 26, 28, FREE, 126, 135, 5, 250, EYES, FORK, FEET, 0, UP },      /* bracing */
{ KOMA, 32, 34, FREE, 126, 135, 5, 300, EYES, FORK, FEET, 0, UP },
{ KOMA, 35, 37, FREE, 137, 151, 5, 500, EYES, FORK, FEET, 0, UP },    /* looking about */
{ KOMA, 38, 41, FREE, 137, 151, 5, 800, EYES, FORK, FEET, 0, UP },
{ KOMA, 42, 44, FREE, 213, 219, 4, 200, EYES, FORK, FEET, 0, -90 },      /* ready to charge */
{ KOMA, 45, 45, ONCE, 209, 210, 1, 200, EYES, FORK, FEET, 0, -90 },
{ KOMA, 46, 47, ONCE, 353, 354, 1, 0, PAIN, NONE, FEET },      /* bitten */
{ KOMA, 50, 52, FREE, 8, 15, 6, 400, SHUT, FORK, FEET, 0, UP },       /* nodding off */
{ KOMA, 53, 57, FREE, 137, 151, 4, 500, EYES, FORK, FEET, 0, UP },
{ KOMA, 58, 59, FREE, 281, 288, 9, 200, EYES, FORK, FEET, 0, 40 },      /* crouching: along the ground, back, to the screen */
{ KOMA, 60, 61, FREE, 281, 288, 9, 1500, EYES, FORK, FEET, 0, UP },
{ KOMA, 62, 63, FREE, 281, 288, 9, 1024, EYES, FORK, FEET, 0, UP },
{ KOMA, 64, 65, FREE, 8, 15, 5, 0, EYES, FORK, FEET, 0, 45 },         /* up on tiptoe */
{ KOMA, 66, 67, FREE, 8, 15, 5, 1000, EYES, FORK, FEET, 0, 15 },
{ KOMA, 68, 69, FREE, 8, 15, 5, 200, EYES, FORK, FEET, 0, 45 },
{ KOMA, 70, 81, LOOP, 281, 288, 2, 0, EYES, FORK, FEET, 0, 50 },      /* creeping */
{ KOMA, 82, 82, ONCE, 345, 345, 1, 0, PAIN, NONE, LOW },       /* thrown down */
{ KOMA, 83, 84, FREE, 239, 248, 8, 0, PAIN, NONE, LOW, 340 },
{ KOMA, 87, 88, FREE, 126, 135, 5, 400, EYES, NONE, FEET },
{ KOMA, 89, 92, FREE, 239, 248, 8, 0, PAIN, NONE, LOW, 620 },       /* landing on the snout */
{ KOMA, 93, 94, FREE, 239, 248, 8, 0, PAIN, NONE, TOP, 340 },       /* Tomba on its back */
{ KOMA, 95, 96, FREE, 239, 248, 8, 0, PAIN, NONE, TOP, 340 },
{ KOMA, 97, 98, FREE, 239, 248, 8, 100, SHUT, NONE, LOW, 340 },       /* asleep */
{ KOMA, 99, 105, FREE, 239, 248, 8, 100, SHUT, NONE, LOW, 340 },
{ KOMA, 106, 108, FREE, 239, 248, 8, 500, EYES, NONE, LOW, 340 },
{ KOMA, 109, 112, FREE, 268, 280, 5, 300, EYES, NONE, LOW },   /* waking up */
{ KOMA, 116, 118, ONCE, 349, 349, 1, 0, SHUT, FORK, LOW, 0, UP },    /* sitting asleep */
{ KOMA, 124, 126, ONCE, 255, 265, 1, 100, EYES, NONE, LOW },       /* getting up */
{ KOMA, 127, 131, FREE, 313, 328, 3, 500, EYES, NONE, FEET },  /* dizzy */
{ KOMA, 132, 134, ONCE, 380, 382, 1, 0, PAIN, NONE, MID },     /* in the air */
{ KOMA, 135, 137, ONCE, 255, 265, 1, 100, EYES, NONE, LOW },
{ KOMA, 138, 141, FREE, 313, 328, 3, 600, EYES, NONE, FEET },
{ KOMA, 142, 142, FREE, 152, 166, 3, 0, EYES, NONE, FEET },    /* looking for the fork */
{ KOMA, 143, 144, FREE, 313, 328, 3, 600, EYES, NONE, FEET },
{ KOMA, 145, 148, FREE, 137, 151, 4, 700, EYES, NONE, FEET },
{ KOMA, 156, 159, ONCE, 8, 15, 1, 0, EYES, NONE, FEET },
{ KOMA, 160, 162, ONCE, 108, 112, 1, 0, EYES, NONE, FEET },    /* a jump */
{ KOMA, 163, 165, ONCE, 108, 112, 1, 0, EYES, NONE, FEET },
{ KOMA, 166, 168, ONCE, 367, 374, 1, 1024, EYES, NONE, FEET }, /* angry, arms out */
{ KOMA, 169, 170, FREE, 367, 374, 4, 1024, EYES, NONE, FEET },
{ KOMA, 171, 172, ONCE, 382, 380, 1, 0, PAIN, NONE, LOW },     /* on its back */
{ KOMA, 177, 179, FREE, 313, 328, 4, 700, EYES, NONE, FEET },
{ KOMA, 181, 181, FREE, 239, 248, 8, 0, PAIN, NONE, LOW, 340 },
/* ---- area 3: the same drawings in another order, and a few more */
{ MOUNT, 48, 50, ONCE, 255, 265, 1, 100, EYES, NONE, LOW },
{ MOUNT, 51, 53, FREE, 313, 328, 3, 500, EYES, NONE, FEET },
{ MOUNT, 54, 54, FREE, 152, 166, 3, 0, EYES, NONE, FEET },
{ MOUNT, 55, 56, FREE, 313, 328, 3, 600, EYES, NONE, FEET },
{ MOUNT, 57, 57, ONCE, 353, 354, 1, 0, PAIN, NONE, FEET },
{ MOUNT, 58, 59, FREE, 239, 248, 8, 0, PAIN, NONE, TOP, 340 },
{ MOUNT, 60, 61, FREE, 239, 248, 8, 0, PAIN, NONE, TOP, 340 },
{ MOUNT, 62, 63, ONCE, 239, 248, 1, 1024, EYES, NONE, LOW },
{ MOUNT, 64, 66, ONCE, 367, 374, 1, 1024, EYES, NONE, FEET },
{ MOUNT, 67, 67, ONCE, 382, 382, 1, 0, PAIN, NONE, LOW },
{ MOUNT, 68, 71, ONCE, 108, 112, 1, 0, EYES, NONE, FEET },
{ MOUNT, 72, 74, FREE, 126, 135, 5, 250, EYES, FORK, FEET, 0, UP },
{ MOUNT, 75, 77, FREE, 137, 151, 5, 500, EYES, FORK, FEET, 0, UP },
{ MOUNT, 78, 80, FREE, 126, 135, 5, -1024, EYES, FORK, FEET, 0, UP }, /* seen from behind */
{ MOUNT, 81, 83, FREE, 126, 135, 5, 1024, EYES, FORK, FEET, 0, UP },
{ MOUNT, 84, 85, FREE, 239, 248, 8, 100, SHUT, NONE, LOW, 340 },
{ MOUNT, 86, 88, ONCE, 380, 382, 1, 0, PAIN, NONE, MID },
{ MOUNT, 89, 91, FREE, 313, 328, 4, 700, EYES, NONE, FEET },
{ MOUNT, 92, 94, FREE, 213, 219, 4, 200, EYES, FORK, FEET, 0, -90 },
{ MOUNT, 95, 95, ONCE, 209, 210, 1, 200, EYES, FORK, FEET, 0, -90 },
{ MOUNT, 96, 103, LOOP, 24, 31, 1, 0, EYES, FORK, FEET, 0, -90 },
{ MOUNT, 104, 105, FREE, 281, 288, 9, 200, EYES, FORK, FEET, 0, 40 },
{ MOUNT, 106, 107, FREE, 281, 288, 9, 1500, EYES, FORK, FEET, 0, UP },
{ MOUNT, 108, 109, FREE, 281, 288, 9, 1024, EYES, FORK, FEET, 0, UP },
{ MOUNT, 110, 111, FREE, 8, 15, 5, 0, EYES, FORK, FEET, 0, 45 },
{ MOUNT, 112, 113, FREE, 8, 15, 5, 1000, EYES, FORK, FEET, 0, 15 },
{ MOUNT, 114, 115, FREE, 8, 15, 5, 200, EYES, FORK, FEET, 0, 45 },
{ MOUNT, 116, 127, LOOP, 281, 288, 2, 0, EYES, FORK, FEET, 0, 50 },
{ MOUNT, 128, 128, ONCE, 345, 345, 1, 0, PAIN, NONE, LOW },
{ MOUNT, 129, 130, FREE, 239, 248, 8, 0, PAIN, NONE, LOW, 340 },
{ MOUNT, 136, 143, LOOP, 0, 7, 1, 0, EYES, FORK, FEET, 0, 75 },
{ MOUNT, 144, 146, ONCE, 108, 112, 1, 0, EYES, NONE, FEET },
{ MOUNT, 147, 149, ONCE, 108, 112, 1, 0, EYES, NONE, FEET },
{ MOUNT, 150, 152, ONCE, 367, 374, 1, 1024, EYES, NONE, FEET },
{ MOUNT, 153, 153, FREE, 367, 374, 4, 1024, EYES, NONE, FEET },
{ MOUNT, 154, 156, FREE, 239, 248, 8, 500, EYES, NONE, LOW, 340 },
{ MOUNT, 157, 159, ONCE, 255, 265, 1, 100, EYES, NONE, LOW },
{ MOUNT, 160, 160, FREE, 313, 328, 3, 500, EYES, NONE, FEET },
{ MOUNT, 161, 162, FREE, 137, 151, 5, 600, EYES, FORK, FEET, 0, UP },
{ MOUNT, 170, 173, FREE, 137, 151, 5, 800, EYES, FORK, LOW, 0, UP },
/* ---- area 6, the room with the camera */
{ TOWN, 0, 1, ONCE, 353, 354, 1, 0, PAIN, NONE, FEET },
{ TOWN, 2, 2, ONCE, 382, 382, 1, 0, PAIN, NONE, MID },
{ TOWN, 3, 3, FREE, 239, 248, 8, 0, PAIN, NONE, TOP, 340 },
{ TOWN, 4, 5, FREE, 239, 248, 8, 100, SHUT, NONE, LOW, 340 },
{ TOWN, 6, 8, FREE, 137, 151, 5, 400, EYES, FORK, FEET, 0, UP },
{ TOWN, 9, 11, FREE, 126, 135, 5, 900, EYES, FORK, FEET, 0, UP },
{ TOWN, 12, 14, FREE, 126, 135, 5, -1024, EYES, FORK, FEET, 0, UP },
{ TOWN, 15, 17, ONCE, 349, 349, 1, 0, SHUT, FORK, LOW, 0, UP },
{ TOWN, 18, 19, FREE, 137, 151, 5, 600, EYES, FORK, FEET, 0, UP },
{ TOWN, 20, 22, FREE, 239, 248, 8, 0, PAIN, NONE, LOW, 620 },
{ TOWN, 23, 23, FREE, 239, 248, 8, 100, SHUT, NONE, LOW, 340 },
/* ---- area 3, section 2: the winged pigs */
{ WINGS, 0, 3, FREE, 200, 203, 4, 0, EYES, FORK, MID, 650 },
{ WINGS, 4, 5, FREE, 57, 64, 3, 0, EYES, FORK, MID, 700 },
{ WINGS, 6, 16, FREE, 200, 203, 4, 200, EYES, FORK, MID, 650 },
{ WINGS, 17, 17, FREE, 200, 203, 4, 600, EYES, FORK, MID, 500 },
{ WINGS, 18, 18, FREE, 200, 203, 4, 1024, EYES, FORK, MID, 350 },
{ WINGS, 19, 19, FREE, 200, 203, 4, 1448, EYES, FORK, MID, 500 },
{ WINGS, 20, 20, ONCE, 121, 121, 1, 0, PAIN, FORK, MID, -300 },
{ WINGS, 21, 22, FREE, 239, 240, 6, 0, PAIN, NONE, LOW },
{ WINGS, 23, 25, ONCE, 119, 121, 1, 0, PAIN, FORK, MID },
{ WINGS, 26, 29, FREE, 239, 248, 5, 0, PAIN, NONE, MID },
{ WINGS, 30, 31, ONCE, 330, 331, 1, 0, EYES, FORK, MID },
{ WINGS, 32, 33, ONCE, 332, 331, 1, 0, EYES, FORK, MID },
{ WINGS, 34, 37, FREE, 200, 203, 4, 0, EYES, FORK, MID, 650 },
{ WINGS, 38, 39, FREE, 200, 203, 4, 1024, PAIN, FORK, MID, 650 },
{ WINGS, 40, 41, FREE, 126, 135, 5, 1024, EYES, FORK, MID },
{ WINGS, 71, 72, FREE, 126, 135, 5, 1024, EYES, FORK, MID },
{ WINGS, 73, 74, FREE, 126, 135, 5, 1024, SHUT, FORK, MID },
