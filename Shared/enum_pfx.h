// declare post effects here: setup its types, names, shaders, parameters
#pragma once


//---------------------------------------------------------
// post effects parameters
//---------------------------------------------------------

enum ePostFxParam
{
    // common
    PFX_PARAM_SCREEN_WIDTH,                     // viewport dimensions
    PFX_PARAM_SCREEN_HEIGHT,
    PFX_PARAM_TEXEL_SIZE_X,                     // (1.0 / screen_width, 1.0 / screen_height)
    PFX_PARAM_TEXEL_SIZE_Y,

    // shockwave distortion
    PFX_PARAM_SHOCKWAVE_DISTORT_CX,             // shockwave origin in UV (0..1)
    PFX_PARAM_SHOCKWAVE_DISTORT_CY,             // shockwave origin in UV (0..1)
    PFX_PARAM_SHOCKWAVE_DISTORT_SPEED,          // speed of wave expansion (e.g. 1.0)
    PFX_PARAM_SHOCKWAVE_DISTORT_THICKNESS,      // ring thickness in UV units (e.g. 0.1)
    PFX_PARAM_SHOCKWAVE_DISTORT_AMPLITUDE,      // distortion strength (e.g. 0.05)
    PFX_PARAM_SHOCKWAVE_DISTORT_SHARPNESS,      // how sharp the ring edge is (e.g. 4-8)

    // glitch
    PFX_PARAM_GLITCH_INTENSITY,                 // 0-1, global glitch strength
    PFX_PARAM_GLITCH_COLOR_SPLIT,               // RGB channel split strength (e.g. 1.5-4.0)
    PFX_PARAM_GLITCH_BLOCK_SIZE,                // pixel block size for displacement (e.g. 0.05)
    PFX_PARAM_GLITCH_SPEED,                     // glitch speed
    PFX_PARAM_GLITCH_SCANLINE,                  // scanline intensity (0-1)
    PFX_PARAM_GLITCH_NOISE_AMOUNT,              // random flicker intensity (0-1)

    // posterization
    PFX_PARAM_POSTERIZATION_LEVELS,

    // bloom extract
    PFX_PARAM_BLOOM_THRESHOLD,

    // brightness/contrast adjust
    PFX_PARAM_BRIGHTNESS,                       // increases brightness
    PFX_PARAM_CONTRAST,                         // increases contrast

    // chromatic aberration - simple
    PFX_PARAM_CHROMATIC_ABERRATION_STRENGTH,

    PFX_PARAM_COLOR_SHIFT_HUE,                  // in radians

    // color split (chromatic aberration - strong)
    PFX_PARAM_COLOR_SPLIT_CX,                   // center of aberration in UV (0..1) - default (0.5, 0.5)
    PFX_PARAM_COLOR_SPLIT_CY,
    PFX_PARAM_COLOR_SPLIT_INTENSITY,            // base strength (0..1). Strong default ~0.03-0.08
    PFX_PARAM_COLOR_SPLIT_RADIAL_POWER,         // how dispersion grows with radius (>=0). 1 = linear
    PFX_PARAM_COLOR_SPLIT_CHROMA_MUL_R,         // per-channel multiplier for displacement (RGB)
    PFX_PARAM_COLOR_SPLIT_CHROMA_MUL_G,
    PFX_PARAM_COLOR_SPLIT_CHROMA_MUL_B,
    PFX_PARAM_COLOR_SPLIT_SAMPLES,              // smoothing samples (1..8). 1 = no smoothing

    // color tint
    PFX_PARAM_COLOR_TINT_R,                     // e.g. float3(1.0, 0.5, 0.5) for red tint
    PFX_PARAM_COLOR_TINT_G,
    PFX_PARAM_COLOR_TINT_B,
    PFX_PARAM_COLOR_TINT_INTENSITY,             // 0 = no tint, 1 = full tint

    // CRT curvature + scanlines
    PFX_PARAM_CRT_CURVATURE,                    // e.g. 0.2

    // film grain
    PFX_PARAM_FILM_GRAIN_STRENGTH,              // e.g. 0.3

    // frosten glass blur
    PFX_PARAM_FROST_GLASS_BLUR_STRENGTH,        // e.g. 5.0

    // heat distortion
    PFX_PARAM_HEAT_DISTORT_STRENGTH,            // e.g. 0.01

    // negative glow
    PFX_PARAM_NEGATIVE_GLOW_STRENGTH,   // e.g. 0.5
    PFX_PARAM_NEGATIVE_GLOW_THRESHOLD,  // e.g. 0.7

    // pixelation
    PFX_PARAM_PIXELATION_PIXEL_SIZE,    // e.g. 4.0

    // radial blur
    PFX_PARAM_RADIAL_BLUR_CX,           // horizon center in UV (0..1)
    PFX_PARAM_RADIAL_BLUR_CY,           // vertical center in UV (0..1)
    PFX_PARAM_RADIAL_BLUR_SAMPLES,      // e.g. 10
    PFX_PARAM_RADIAL_BLUR_STRENGTH,     // e.g. 0.02

    // swirl distortion
    PFX_PARAM_SWIRL_DISTORT_CX,
    PFX_PARAM_SWIRL_DISTORT_CY,
    PFX_PARAM_SWIRL_DISTORT_RADIUS,
    PFX_PARAM_SWIRL_DISTORT_ANGLE,      // in radians

    // old TV distortion
    PFX_PARAM_OLD_TV_DISTORT_STRENGTH,        // e.g. 0.003

    // vignette effect
    PFX_PARAM_VIGNETTE_STRENGTH,        // e.g. 0.75

    // grayscale pfx
    PFX_PARAMS_GRAYSCALE_INTENSITY,     // [0, 1]

    // radiation
    PFX_RADIATION_STRENGTH,             // 0-1 overall effect blend
    PFX_RADIATION_EXPOSURE,             // scene brightness control
    PFX_RADIATION_CONTRAST,             // 0.8 - 1.3
    PFX_RADIATION_SATURATION,           // usually 0.0 - 0.6 (very desaturated)
    PFX_RADIATION_FOG_AMOUNT,           // 0-1
    PFX_RADIATION_GRAIN_STRENGTH,       // film grain (e.g. 0.1)
    PFX_RADIATION_COLOR_TINT_R,
    PFX_RADIATION_COLOR_TINT_G,
    PFX_RADIATION_COLOR_TINT_B,
    PFX_RADIATION_GRAIN_SCALE,

    NUM_POST_FX_PARAMS
};


//---------------------------------------------------------
// post effects names
//---------------------------------------------------------
static const char* g_PostFxsNames[] =
{
    "Bloom bright extract",
    "Brightnes/contrast adj",
    "Chromatic aberration",
    "Color shift",
    "Color split",

    "Color tint",
    "CRT curve + scanlines",
    "Dithering: ordered",
    "Edge detection",
    "Film grain",
    "Frosted glass blur",

    "Gaussian blur",
    "Glitch",
    "Grayscale",
    "Heat distortion",
    "Invert colors",

    "Negative glow",
    "Night vision",
    "Old TV distortion",
    "Pixelation",
    "Posterization",

    "Radial blur",
    "Radiation",
    "Sepia Tone",
    "Shockwave distortion",
    "Swirl distortion",
    "Thermal vision",

    "Vignette effect",
    "Visualize depth",
};

//---------------------------------------------------------
// post effects types
//---------------------------------------------------------
enum ePostFx
{
    PFX_BLOOM_BRIGHT_EXTRACT,
    PFX_BRIGHT_CONTRAST_ADJ,

    PFX_CHROMATIC_ABERRATION,
    PFX_COLOR_SHIFT,           // hue rotation
    PFX_COLOR_SPLIT,           // chromatic aberration - strong
    PFX_COLOR_TINT,
    PFX_CRT_SCANLINES,         // CRT curvature + Scanlines: retro CRT display simulation.

    PFX_DITHERING_ORDERED,
    PFX_EDGE_DETECTION,        // sobel filter
    PFX_FILM_GRAIN,            // Adds subtle noise for a cinematic feel
    PFX_FROST_GLASS_BLUR,
    PFX_GAUSSIAN_BLUR,
    PFX_GLITCH,

    PFX_GRAYSCALE,
    PFX_HEAT_DISTORTION,       // mirage
    PFX_INVERT_COLORS,
    PFX_NEGATIVE_GLOW,         // inverted bloom

    PFX_NIGHT_VISION,          // green filter + noise
    PFX_OLD_TV_DISTORTION,     // wobble + noise
    PFX_PIXELATION,            // low-resolution look
    PFX_POSTERIZATION,         // Reduces the number of color levels to create a stylized “cartoon” look

    PFX_RADIAL_BLUR,
    PFX_RADIATION,
    PFX_SEPIA,
    PFX_SHOCKWAVE_DISTORTION,
    PFX_SWIRL_DISTORTION,
    PFX_THERMAL_VISION,
    PFX_VIGNETTE_EFFECT,
    PFX_VISUALIZE_DEPTH,

    NUM_POST_EFFECTS
};

//---------------------------------------------------------
// post fx to shader:
// enum value from ePostFxType serves as index to responsible shader name
//---------------------------------------------------------
static const char* g_PostFxShaderName[] =
{
    "pfx_BloomBrightExtract",
    "pfx_BrightContrastAdjust",
    "pfx_ChromaticAberration",
    "pfx_ColorShift",
    "pfx_ColorSplit",

    "pfx_ColorTint",
    "pfx_CRT_and_Scanlines",
    "pfx_DitheringOrdered",
    "pfx_EdgeDetection",
    "pfx_FilmGrain",
    "pfx_FrostGlassBlur",

    "pfx_GaussianBlur",
    "pfx_Glitch",
    "pfx_Grayscale",
    "pfx_HeatDistortion",
    "pfx_InvertColors",

    "pfx_NegativeGlow",
    "pfx_NightVision",
    "pfx_old_TV_distortion",
    "pfx_Pixelation",
    "pfx_Posterization",

    "pfx_RadialBlur",
    "pfx_Radiation",
    "pfx_Sepia",
    "pfx_ShockwaveDistortion",
    "pfx_SwirlDistortion",
    "pfx_ThermalVision",

    "pfx_VignetteEffect",
    "VisualizeDepthShader",
};
