#define NSPACE     9
#define NCLIENT    64             /* kept for compatibility; BSP has no hard cap */
#define MAXMONITOR 8              /* hard cap on detected outputs */
#define BAR_MONITOR 0             /* which monitor reserves space for the bar: an index, or -1 for every monitor */
#define BARH       24
#define BAR_POS    0              /* 0 for top, 1 for bottom */
#define GAP_OUTER  8 /*8*/        /* px gap between windows and screen edges */
#define GAP_INNER  4 /*4*/        /* px gap between adjacent tiled windows (per side) */
#define ROOT_BG    0x1E1E2E       /* root/window background color (RGB hex) */
#define STAGE_MARGIN_Y     64     /* vertical padding (top and bottom) for the master window */
#define STAGE_MARGIN_X     64     /* right-side padding for the master window */
#define STAGE_GAP_MASTER   32     /* horizontal gap between the left stack and the master window */
#define STAGE_STACK_W_PCT  0.15f  /* stack width as a percentage of total screen width */

/* canvas panning while dragging something out of a client (a file from a
   file manager, a selection from a browser): hold the drag near a monitor
   edge and the canvas scrolls that way, so the window being aimed at can be
   brought under the cursor without dropping what is being carried. */
#define DRAGPAN_MARGIN     48     /* px from a monitor edge that starts panning */
#define DRAGPAN_SPEED      24     /* px per tick right at the edge, ramped down across the margin */
#define DRAGPAN_TICK_MS    16     /* how often the camera steps while the pointer dwells */
#define DRAGPAN_NEEDS_MOD  1      /* 1 = also hold MODKEY to pan, 0 = pan on any drag near an edge */

/* MODKEY + wheel cycles focus, MODKEY + CTRL + wheel switches workspace */
#define SCROLL_CYCLE       1      /* 0 disables both wheel bindings */

/* window rules */
typedef struct {
    const char *class;
    int isfloat;
} Rule;

static Rule rules[] = {
    /* class name       isfloat */
    { "pavucontrol",    1 },
    { "rofi",           1 },
    { "jotalnchr",      1 },
    { "steamwebhelper", 1 },
    { "steam",          1 },
    { "steam_app_",     1 },
};

enum { EXEC, VIEW, CYCLE, SWAP, SEND, RESIZE, FULLSCR, CLOSE, QUIT, FLOAT, SPLITDIR, VIEW_ADJ, TOGGLE_STAGE, FIXTREE, TOGGLE_CANVAS, CENTER_CANVAS, CANVAS_HOME, FOCUSMON, SENDMON, RESCAN };

typedef union  { int i; float f; const char **v; } Arg;
typedef struct { unsigned int mod; KeySym sym; int act; Arg arg; } Key;

/* modifier keys */
#define ALTKEY  Mod1Mask
#define MODKEY  Mod4Mask
#define SHTKEY  ShiftMask

/* shell commands */
static const char *termcmd[] = { "kitty",   NULL };
static const char *menucmd[] = { "rofi", "-show", "drun", NULL };
static const char *scrscmd[] = { "/bin/sh", "-c",
    "maim ~/Pictures/$(date +%s).png", NULL };
static const char *scrseln[] = { "/bin/sh", "-c",
    "f=$(mktemp --suffix=.png) && maim --hidecursor --select \"$f\" && "
    "xclip -selection clipboard -t image/png -i \"$f\"; rm -f \"$f\"", NULL };
static const char *scrcpyd[] = { "/bin/sh", "-c",
    "f=$(mktemp --suffix=.png) && maim \"$f\" && "
    "xclip -selection clipboard -t image/png -i \"$f\"; rm -f \"$f\"", NULL };
static const char *browcmd[] = { "firefox", NULL };
static const char *filecmd[] = { "dolphin", NULL };
static const char *keyscmd[] = { "jotawm-keybinds", NULL };
/* the wallpaper picker is a rofi custom mode, so it needs a shell to expand
 * $HOME -- exec'ing rofi directly would pass the path through unexpanded. */
static const char *wallcmd[] = { "/bin/sh", "-c",
    "rofi -show wall -modi \"wall:$HOME/.jotalea/scripts/wallpaper.sh\"", NULL };

#define WS(n)                                           \
        { MODKEY,         XK_##n, VIEW, {.i = n-1} },  \
        { MODKEY|SHTKEY,  XK_##n, SEND, {.i = n-1} }

#define VL(k, a) \
        { 0, k, EXEC, {.v = (const char*[]){ "pactl", "set-sink-volume", \
                "@DEFAULT_SINK@", a, NULL }} }

#define BR(k, a) \
        { 0, k, EXEC, {.v = (const char*[]){ "brightnessctl", "set", a, NULL }} }

/* toggle mute on the default sink / source */
#define MUTE(k, kind, dflt) \
        { 0, k, EXEC, {.v = (const char*[]){ "pactl", "set-" kind "-mute", \
                dflt, "toggle", NULL }} }

/* mpris player control (spotify, firefox, mpv, ...) */
#define PL(k, a) \
        { 0, k, EXEC, {.v = (const char*[]){ "playerctl", a, NULL }} }

static Key keys[] = {
        /* launch */
        { MODKEY,           XK_t,      EXEC,     {.v = termcmd}  },
        { MODKEY,           XK_b,      EXEC,     {.v = browcmd}  },
        { MODKEY,           XK_e,      EXEC,     {.v = filecmd}  },
        { MODKEY,           XK_space,  EXEC,     {.v = menucmd}  },
        { 0,                XK_Print,  EXEC,     {.v = scrscmd}  },
        { MODKEY|SHTKEY,    XK_s,      EXEC,     {.v = scrseln}  },
        { MODKEY,           XK_s,      EXEC,     {.v = scrcpyd}  },
        { MODKEY,           XK_comma,  EXEC,     {.v = keyscmd}  },
        { MODKEY|SHTKEY,    XK_w,      EXEC,     {.v = wallcmd}  },

        /* focus cycling */
        { MODKEY,           XK_Left,   CYCLE,    {.i = +1}       },
        { MODKEY,           XK_Right,  CYCLE,    {.i = -1}       },

        /* swap windows in tree */
        { MODKEY|SHTKEY,    XK_Left,   SWAP,     {.i = +1}       },
        { MODKEY|SHTKEY,    XK_Right,  SWAP,     {.i = -1}       },

        /* resize (adjust parent split ratio) */
        { MODKEY|ALTKEY,    XK_Left,   RESIZE,   {.f = -0.05f}   },
        { MODKEY|ALTKEY,    XK_Right,  RESIZE,   {.f = +0.05f}   },

        /* toggle split direction of parent node */
        { MODKEY,           XK_v,      SPLITDIR, {0}             },

        /* window state */
        { MODKEY,           XK_f,      FULLSCR,  {0}             },
        { MODKEY,           XK_w,      FLOAT,    {0}             },

        /* wm control */
        { MODKEY,           XK_q,      CLOSE,    {0}             },
        { MODKEY|SHTKEY,    XK_q,      QUIT,     {0}             },

        /* repair: drop any dead/stuck "fake window" leaves and retile */
        { MODKEY|SHTKEY,    XK_r,      FIXTREE,  {0}             },

        /* re-read the monitor layout. physical hotplug is picked up on its
         * own via RandR, but virtual monitors (xrandr --setmonitor) emit no
         * event, so this -- or the _JOTAWM_RESCAN root property -- is the
         * way to tell jotawm about them. */
        { MODKEY|SHTKEY,    XK_m,      RESCAN,   {0}             },

        /* macOS stage manager */
        { MODKEY,           XK_m,      TOGGLE_STAGE, {0}         },

        /* infinite 2D canvas */
        { MODKEY,           XK_g,      TOGGLE_CANVAS, {0}         },
        { MODKEY,           XK_c,      CENTER_CANVAS, {0}         },
        { MODKEY,           XK_Home,   CANVAS_HOME,   {0}         },

        /* move focus / windows across monitors
         * focus moved to MODKEY|ALTKEY because MODKEY + comma now opens the
         * keybind cheat-sheet; the pair is kept together so comma/period stay
         * symmetric. */
        { MODKEY|ALTKEY,    XK_comma,  FOCUSMON, {.i = -1}        },
        { MODKEY|ALTKEY,    XK_period, FOCUSMON, {.i = +1}        },
        { MODKEY|SHTKEY,    XK_comma,  SENDMON,  {.i = -1}        },
        { MODKEY|SHTKEY,    XK_period, SENDMON,  {.i = +1}        },

        /* media / brightness */
        VL(XF86XK_AudioRaiseVolume,  "+5%"),
        VL(XF86XK_AudioLowerVolume,  "-5%"),
        BR(XF86XK_MonBrightnessUp,   "+5%"),
        BR(XF86XK_MonBrightnessDown, "5%-"),
        MUTE(XF86XK_AudioMute,       "sink",   "@DEFAULT_SINK@"),
        MUTE(XF86XK_AudioMicMute,    "source", "@DEFAULT_SOURCE@"),
        PL(XF86XK_AudioPlay,         "play-pause"),
        PL(XF86XK_AudioPause,        "pause"),
        PL(XF86XK_AudioStop,         "stop"),
        PL(XF86XK_AudioNext,         "next"),
        PL(XF86XK_AudioPrev,         "previous"),

        /* workspaces */
        { MODKEY,        XK_Page_Down, VIEW_ADJ, {.i = +1}       },
        { MODKEY,        XK_Page_Up,   VIEW_ADJ, {.i = -1}       },
        WS(1), WS(2), WS(3), WS(4), WS(5), WS(6), WS(7), WS(8), WS(9),
};
