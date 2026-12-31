/* --widescreen: scripted entrances of actors the game parks just past a 4:3 edge (docs/PORT.md "Widescreen",
 * "Parked actors").  On a PS1 such an actor is hidden only by standing a few columns outside the 320-column picture;
 * the wide frame showed it waiting there.  It is parked as far past the wide edge instead (port_ws_park_dx), and its
 * scripted walk-in covers the extra distance (port_ws_walkin_frames / port_ws_walkin_step) so it still arrives on the
 * same frame: the walk is spread over the retail number of frames (faster: about 1.6x at 16:9 for Baron, 2.3x at
 * 21:9, 4x at 32:9; the walk animation advances once more on each frame that moves 2+ units), so the script, its
 * timers, events and flags run exactly as at 4:3.  Identity without --widescreen: dx 0, the retail frame count, one
 * unit per frame.
 *
 * Users (port/fixes.txt): AREA02 s5 "Small Strange Room", Baron (SCRIPT_OBJECTS[1], spawned at x 340, z 0: 1 unit =
 * 1 column in that single-screen room) waits right of the picture until pigGateDiscoveryScene state 22/23 walks him
 * to Tomba. */
extern int port_ws_cull;

/* the walk-in in progress: the parking offset, the measured distance, the retail frame count, the frames walked so
   far */
static int wi_dx, wi_total, wi_frames, wi_step;

/* the X offset to park an actor at world/screen x: past the right edge by pad, past the left one by -pad */
int port_ws_park_dx(int x)
{
    if (!port_ws_cull) return 0;
    if (x >= 0x140) return wi_dx = port_ws_cull;
    if (x < 0) return wi_dx = -port_ws_cull;
    return 0;
}

/* dist: the distance the script measured (it includes the parking offset); returns the walk's frame count */
int port_ws_walkin_frames(int dist)
{
    int park = wi_dx < 0 ? -wi_dx : wi_dx;
    wi_step = 0;
    wi_total = dist;
    if (!park) {                                                    /* retail */
        wi_frames = 0;
        return dist;
    }
    wi_frames = dist - park < 1 ? 1 : dist - park;   /* the retail count (the script runs one frame when it is <= 0) */
    return dist - park;
}

/* units to move this frame (1 when off); the sum over the walk is the measured distance */
int port_ws_walkin_step(void)
{
    int k = wi_step++;
    if (!wi_frames || k >= wi_frames) return 1;
    return (int)((long long)wi_total * (k + 1) / wi_frames - (long long)wi_total * k / wi_frames);
}

/* --zoom-out: an actor the game parks over the frame's top for a scripted descent (docs/PORT.md "Zoom out", "Parked
 * actors").  The rows shown over a picture room uncover it waiting there (the user, 2026-12-16: "the Small Strange
 * Room has an NPC up there"), so it is parked that many rows higher (port_zoom_park_dy) and its descent, one row a
 * frame in the game, covers the extra rows in the retail number of frames (port_zoom_drop_step): it lands on the
 * same frame, and the script, its timers and events run as without the option.  Identity when off: dy 0, one row a
 * frame.
 *
 * Users (port/fixes.txt): AREA02 s5 "Small Strange Room": the pig with the halo (SCRIPT_OBJECTS[8], spawned at
 * x 232, y -256), which pigGateDiscoveryScene state 2 lowers until it is 32 rows over Tomba; and the first of the
 * seven grey pig figures (D_8009F378[0], x 210), which the game hides 240 rows over its place while its flag
 * (GV2.bc3 bit 0) is not set - nothing lowers it (it is in place the next time the room is entered), so it is
 * just parked port_zoom_rows_over() higher.  The other six, hidden 300 rows up, showed their feet from 48 rows on:
 * the same for them. */
extern int port_zoom_rows_over(void);
static int zd_dy, zd_k, zd_frames, zd_total;

/* Works out how far up to park the entrance's objects, so the zoomed out view does not show them. */
int port_zoom_park_dy(void)
{
    zd_k = 0;
    return zd_dy = -port_zoom_rows_over();
}

/* y: the actor's row now; target: the row the script lowers it past (it stops when y > target); returns the rows to
   lower it this frame */
int port_zoom_drop_step(int y, int target)
{
    int k = zd_k++;
    if (!zd_dy) return 1;
    if (!k) {
        zd_total = target + 1 - y;                       /* (with the parking rows) */
        zd_frames = zd_total + zd_dy;                    /* the retail count */
        if (zd_frames < 1 || zd_total < 1) zd_frames = 0;
    }
    if (!zd_frames || k >= zd_frames) return 1;
    return (int)((long long)zd_total * (k + 1) / zd_frames - (long long)zd_total * k / zd_frames);
}
