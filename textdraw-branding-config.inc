#if defined _tdb_config_included
    #endinput
#endif
#define _tdb_config_included

/**
 * Geometry and palette for the badge. Values here are the calibrated defaults;
 * at runtime /textdraws can change scale, top offset and accent colour, and the
 * result is persisted to BRAND_SCALE_FILE so a restart keeps it.
 *
 * The client cannot blit a PNG inside a TextDraw, so the artwork is rebuilt from
 * axis-aligned boxes: textdraw-branding-pixels.inc carries the merged rectangles
 * produced from assets/logo_source.png by tools/branding_badge.py. Nothing is
 * hand placed -- to change the artwork or its size, edit TARGET_W / CELL in the
 * generator and re-run it.
 */

// Palette: index matches the class column in BrandPixelRun.
//   1 shadow (maroon black, translucent so it reads as a drop shadow over the
//     world instead of a black slab)
//   2 white rim
//   3 bright crimson   4 mid crimson   5 dark maroon
#define BRAND_PIXEL_COLOURS     { 0x00000000, 0x281515CC, 0xFEFDFDFF, 0xD41113FF, 0xA21517FF, 0x772D2FFF }
#define BRAND_PIXEL_CLASSES     (6)

// Cells are drawn slightly wider/taller than their slot so neighbours overlap
// instead of leaving a seam of background between them.
#define BRAND_BLEED             (0.80)

// ------------------------------------------------------------- wordmark ---
// The mosaic cannot be made crisp at HUD scale (axis-aligned boxes, no AA, ~2.8 px
// per cell), and text placed under it is judged against that ragged edge. What
// reads as deliberate instead is a typographic lockup: the identity set in type,
// quiet and obvious. The mosaic mark stays available behind BRAND_HUD_MARK (1 =
// draw it) for surfaces where it can be drawn large.
#define BRAND_HUD_MARK          (1)

// (2340/640) / (1080/480) = 1.625 on a 2340x1080 phone: one x unit is that much
// wider than one y unit, so a square cell draws a squashed badge without this
// term. Measure your own target the same way if the mark looks stretched.
#define BRAND_ASPECT_FIX        (1.625)

#define BRAND_TITLE_TEXT        "ALTERSIFE"
#define BRAND_TITLE_Y           (58.6)
#define BRAND_TITLE_COLOUR      (0xFFFFFFFF)
#define BRAND_TITLE_LETTER_X    (0.32)
#define BRAND_TITLE_LETTER_Y    (1.70)

#define BRAND_SUB_TEXT          "UNIVERSE"
#define BRAND_SUB_Y             (73.6)
// The subtitle colour is not set here: it is BRAND_ACCENT_COLOURS[accent], so the
// accent picked at runtime always applies. Index 0 is the calibrated crimson.
#define BRAND_SUB_LETTER_X      (0.24)
#define BRAND_SUB_LETTER_Y      (1.20)

// Hairline rule under the lockup: one sprite, alpha crimson. Gives the block a
// deliberate bottom edge without a plate behind it. Width 0 = no rule.
#define BRAND_RULE_Y            (28.5)
#define BRAND_RULE_W            (0.0)
#define BRAND_RULE_H            (0.7)
#define BRAND_RULE_COLOUR       (0xD41113B4)

#define BRAND_TEXT_WRAP_W       (640.0)
#define BRAND_CENTER_X          (320.0)

// -------------------------------------------------------------- scale store ---
// The HUD block is a single global setting (all players share the same TextDraws),
// so the scale is a server value persisted between restarts, not a per-player
// preference. 100 = the calibrated size; the number is a percentage of baseline.
#define BRAND_SCALE_DEFAULT     (100)
#define BRAND_SCALE_MIN         (50)
#define BRAND_SCALE_MAX         (180)
#define BRAND_SCALE_FILE        "branding.cfg"

// Other knobs the /textdraws panel exposes. Kept next to the baseline so the whole
// HUD geometry is described in one place instead of scattered through the module.
#define BRAND_TOP_MIN           (0.0)
#define BRAND_TOP_MAX           (40.0)
#define BRAND_TOP_STEP          (2.0)

// Accent palette applied to the subtitle (the second line of the lockup).
#define BRAND_ACCENT_COUNT      (4)
#define BRAND_ACCENT_COLOURS    { 0xD41113FF, 0xFFFFFFFF, 0xE8B54BFF, 0x4BD5FFFF }
#define BRAND_ACCENT_NAMES      { "Crimson", "Putih", "Gold", "Cyan" }

// ------------------------------------------------------------------- timing ---
#define BRAND_CONNECT_DELAY     (900)   // a TextDraw sent from OnPlayerConnect is dropped
