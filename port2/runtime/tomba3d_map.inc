/* script of the first game, animation of the second (its face and hands), FREE / SLOW / PHASE / PINGPONG, FEET / TOP / MID, first and
   last pose, yaw, yaw at the end (tools/anim.py list names the scripts) */
{ 0, 0x02, FREE, FEET, 0, 0, 420, SAME },          /* idle */
{ 1, 0x04, PHASE, FEET, 20, 23, 0, SAME },         /* walk */
{ 2, 0x08, PHASE, FEET, 24, 27, 0, SAME },         /* jog */
{ 3, 0x0C, PHASE, FEET, 28, 31, 0, SAME },         /* run */
{ 4, 0x14, PHASE, MID, 60, 65, 0, SAME },          /* jump, fall */
{ 5, 0xB0, FREE, FEET, 0, 0, 0, SAME },            /* sitting */
{ 6, 0x1A, PHASE, TOP, 86, 97, 0, SAME },          /* hand over hand under a ceiling */
{ 7, 0x18, FREE, TOP, 0, 0, 0, SAME },
{ 8, 0x5B, PHASE, TOP, 424, 430, 0, SAME },
{ 9, 0x19, PHASE, MID, 81, 85, 0, SAME },          /* hurt: he tumbles */
{ 10, 0x40, PHASE, MID, 289, 289, 0, SAME },       /* on a wall */
{ 11, 0x41, PHASE, MID, 290, 295, 0, SAME },
{ 12, 0x43, PHASE, MID, 296, 297, 0, SAME },
{ 13, 0x1D, PHASE, FEET, 113, 113, 0, SAME },
{ 14, 0x19, PHASE, MID, 81, 85, 0, SAME },         /* the flip */
{ 15, 0x19, PHASE, MID, 81, 85, 0, SAME },
{ 16, 0x13, PHASE, MID, 58, 58, 0, SAME },
{ 17, 0x5A, PHASE, FEET, 423, 423, 0, SAME },
{ 18, 0x17, PHASE, FEET, 67, 76, 0, SAME },        /* landing */
{ 20, 0x02, FREE, FEET, 0, 0, -1024, SAME },
{ 21, 0x02, FREE, FEET, 0, 0, -1024, SAME },
{ 22, 0x41, PHASE, MID, 290, 290, -1024, SAME },
{ 23, 0x41, PHASE, MID, 290, 295, -1024, SAME },   /* climbing, seen from behind */
{ 24, 0x6E, PHASE, FEET, 464, 465, 0, SAME },
{ 25, 0x6E, PHASE, FEET, 462, 465, 0, SAME },
{ 26, 0xE3, PHASE, FEET, 1121, 1124, 0, SAME },    /* a throw */
{ 29, 0x13, PHASE, MID, 58, 58, 0, SAME },
{ 30, 0x56, SLOW, FEET, 0, 0, 800, SAME },    /* on an edge */
{ 31, 0x59, PHASE, MID, 419, 422, -1024, SAME },
{ 32, 0xC6, PHASE, FEET, 977, 988, 0, SAME },      /* pushing */
{ 33, 0x10, PHASE, FEET, 32, 39, 0, SAME },        /* the dash on all fours */
{ 34, 0x02, FREE, FEET, 0, 0, 1024, SAME },
{ 35, 0x5A, PHASE, MID, 423, 423, 0, SAME },
{ 36, 0x02, FREE, FEET, 0, 0, 1024, -1024 },       /* turning round */
{ 37, 0x34, PHASE, MID, 217, 222, 0, SAME },
{ 38, 0xA5, PHASE, TOP, 664, 669, 0, SAME },
{ 39, 0x40, PHASE, MID, 289, 289, 0, 4096 },
{ 40, 0xE1, FREE, FEET, 0, 0, 1024, SAME },
{ 41, 0xAC, PHASE, FEET, 714, 732, 0, SAME },
{ 42, 0xE3, PHASE, FEET, 1121, 1124, 0, SAME },
{ 43, 0x04, PHASE, FEET, 20, 23, -1024, SAME },
{ 44, 0x04, PHASE, FEET, 20, 23, 1024, SAME },
{ 45, 0x41, PHASE, MID, 290, 295, 0, SAME },
{ 46, 0x69, PHASE, MID, 445, 451, 0, SAME },
{ 47, 0xD2, PHASE, FEET, 1043, 1049, 0, SAME },    /* on his back */
{ 48, 0x59, PHASE, FEET, 419, 422, 0, SAME },      /* getting up */
{ 49, 0xD3, PHASE, TOP, 1050, 1056, 0, SAME },     /* by one hand */
{ 50, 0x44, PHASE, FEET, 298, 303, 0, SAME },
{ 51, 0xD4, PHASE, TOP, 1051, 1053, 0, SAME },
{ 52, 0xD6, PINGPONG, TOP, 1053, 1056, 0, SAME },
{ 53, 0xCA, PINGPONG, MID, 1011, 1013, 0, SAME },
{ 54, 0x51, PHASE, FEET, 375, 378, 0, SAME },      /* the weapon's swing */
{ 55, 0x58, PHASE, FEET, 413, 418, 0, SAME },
{ 56, 0x40, PHASE, MID, 289, 289, 0, 4096 },
{ 57, 0x69, PHASE, MID, 445, 447, 0, SAME },       /* knocked back, over and down */
{ 58, 0x19, PHASE, MID, 85, 84, 0, SAME },
{ 59, 0x19, PHASE, MID, 84, 84, 0, SAME },
{ 60, 0xD2, PHASE, FEET, 1047, 1049, 0, SAME },
{ 61, 0x59, PHASE, MID, 419, 422, 0, SAME },
{ 65, 0xAC, PHASE, FEET, 714, 732, -1024, SAME },
{ 66, 0xC8, SLOW, FEET, 0, 0, -1024, SAME },
{ 67, 0xDB, PHASE, MID, 1067, 1074, 0, SAME },     /* swimming */
{ 68, 0xE8, FREE, MID, 0, 0, 0, SAME },
{ 69, 0xE8, PHASE, MID, 1129, 1132, 0, SAME },
{ 71, 0xDB, PHASE, MID, 1067, 1074, 0, SAME },
{ 72, 0x02, FREE, FEET, 0, 0, 1024, SAME },
{ 73, 0x02, FREE, FEET, 0, 0, -1024, SAME },
{ 74, 0xB0, FREE, FEET, 0, 0, 0, SAME },
{ 75, 0x02, FREE, FEET, 0, 0, 700, SAME },
{ 76, 0x02, FREE, FEET, 0, 0, 700, SAME },
{ 77, 0x56, PHASE, FEET, 396, 403, 700, SAME },    /* a fright */
{ 78, 0xBE, PINGPONG, MID, 922, 926, 1024, SAME },    /* joy: arms up */
{ 79, 0x6E, PHASE, FEET, 462, 465, 0, SAME },
{ 80, 0x56, SLOW, MID, 0, 0, 0, SAME },
{ 81, 0xAD, PHASE, FEET, 733, 743, 420, SAME },      /* cold */
{ 82, 0xAD, PHASE, FEET, 733, 743, 420, SAME },
{ 83, 0x69, PHASE, MID, 445, 447, 0, SAME },       /* the same three, burnt */
{ 84, 0x19, PHASE, MID, 85, 84, 0, SAME },
{ 85, 0x19, PHASE, MID, 84, 84, 0, SAME },
{ 86, 0xD2, PHASE, FEET, 1047, 1049, 0, SAME },
{ 87, 0x13, PHASE, MID, 58, 58, 0, SAME },
{ 88, 0xD2, PHASE, FEET, 1047, 1049, 0, SAME },
