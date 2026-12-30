/* Exact supplied OFF build. Non-matching binaries are not modified. */
#ifndef FORCE_WIDE
#define FORCE_WIDE 1
#endif
#ifndef EXPERIMENT
#define EXPERIMENT 0
#endif
#ifndef WORLD_REFINEMENT
#define WORLD_REFINEMENT 0
#endif
#ifndef WORLD_LABELS
#define WORLD_LABELS 0
#endif
#ifndef WORLD_DIALOGUE
#define WORLD_DIALOGUE 0
#endif
#ifndef RADAR_REFINEMENT
#define RADAR_REFINEMENT 0
#endif
#if RADAR_REFINEMENT
#define FORCE_PROFILE "unified"
#elif EXPERIMENT == 13 && WORLD_DIALOGUE
#define FORCE_PROFILE "dialogue-refinement"
#elif EXPERIMENT == 13 && WORLD_REFINEMENT
#define FORCE_PROFILE "world-refinement"
#elif EXPERIMENT == 13 && WORLD_LABELS
#define FORCE_PROFILE "world-labels"
#elif EXPERIMENT == 13
#define FORCE_PROFILE "window-components"
#elif EXPERIMENT == 12
#define FORCE_PROFILE "expanded-menu"
#elif EXPERIMENT == 10
#define FORCE_PROFILE "coherent-menu"
#elif EXPERIMENT == 11
#define FORCE_PROFILE "panel-font"
#elif EXPERIMENT == 8
#define FORCE_PROFILE "hud-font"
#elif EXPERIMENT == 9
#define FORCE_PROFILE "font-trace"
#elif EXPERIMENT == 7
#define FORCE_PROFILE "reference-hud"
#elif EXPERIMENT == 6
#define FORCE_PROFILE "anchor-vertices"
#elif EXPERIMENT == 4
#define FORCE_PROFILE "logical-vertices"
#elif EXPERIMENT == 5
#define FORCE_PROFILE "native-control"
#elif EXPERIMENT == 3
#define FORCE_PROFILE "draw-trace"
#elif EXPERIMENT == 1
#define FORCE_PROFILE "tables"
#elif EXPERIMENT == 2
#define FORCE_PROFILE "logical-csd"
#else
#define FORCE_PROFILE "widescreen"
#endif
/* MSVC-target C emits a floating-point marker, supplied by MSVC CRT in
   native builds but not by the GNU CRT used in the hybrid Zig build. */
#if !defined(PSU_WITH_IMGUI) || defined(PSU_ZIG_CROSS)
int _fltused = 0;
#endif
