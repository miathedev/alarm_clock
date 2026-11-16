// Theme.qml: Design tokens of the UI.
pragma Singleton
import QtQuick

// Design tokens for the whole kiosk UI (one place to change the look).
// Direction: "ink" dark ramp (night / technical - a bedside alarm clock)
// with ONE amber accent, per the unslop principles: quiet chrome, hairlines
// instead of glows/gradients, spacing on a 4 px scale, few type sizes,
// sentence-case copy, no emojis - icons are Font Awesome glyphs (Icon.qml).
//
// Usage in any screen:  Theme.accent, Theme.s8, ...  (QML singleton of the
// AlarmClock module).
QtObject {
    //--- surfaces (ink ramp) ---------------------------------------------
    readonly property color bgDeepest: "#07080d" // window / sidebar-level
    readonly property color bgPage: "#0b0d14" // screen background
    readonly property color surface: "#11141c" // cards, bar
    readonly property color surfaceRaised: "#1a1e28" // inputs, active rows, buttons
    readonly property color hairline: "#14ffffff" // 8 % white line
    readonly property color scrim: "#e6000000" // dimmed background behind overlays

    //--- text roles (one neutral ramp, three roles) ------------------------
    readonly property color textPrimary: "#eef0f5"
    readonly property color textSecondary: "#a3a9b8"
    readonly property color textMuted: "#7a8296"

    //--- semantic / accent -------------------------------------------------
    readonly property color accent: "#e8a33d" // amber - an alarm clock at night
    readonly property color onDanger: "#ffffff" // text/icons on the red banners and the STOP button
    readonly property color accentInk: "#201503" // text ON the accent (contrast)
    readonly property color positive: "#4cc38a"
    readonly property color negative: "#e5484d"

    //--- spacing scale (4 px steps only) -----------------------------------
    readonly property int s4: 4
    readonly property int s8: 8
    readonly property int s12: 12
    readonly property int s16: 16
    readonly property int s24: 24
    readonly property int s32: 32
    readonly property int s48: 48

    /// Gutter between the panel edge and every start-page card / bar button.
    readonly property int pageMargin: 16

    //--- radius -------------------------------------------------------------
    readonly property int radiusControl: 10
    readonly property int radiusCard: 16

    //--- type scale (weights 400/700 only, the clock face keeps its display size) ---
    readonly property int typeMeta: 20 // captions, labels
    readonly property int typeBody: 24 // default text
    readonly property int typeTitle: 28 // screen titles
    readonly property int typeTime: 32 // list times
    readonly property int typeTemp: 96 // weather temperature display
    readonly property int iconSize: 24 // one icon size everywhere
    readonly property int iconSizeLg: 40 // hero icon (alarm bell)
    readonly property int iconSizeXl: 72 // weather condition icon

    //--- layout -------------------------------------------------------------
    readonly property int barHeight: 96
    readonly property int headerHeight: 96
    readonly property int rowHeight: 96 // alarm list rows (touch)
    readonly property int touchMin: 64 // min touch target height
    readonly property int iconRowHeight: 28 // header line of a media card
    readonly property int mediaButtonHeight: 80 // prev/play/stop/next buttons

    //--- Font Awesome 6 solid glyphs (codepoints, rendered via Icon.qml) ---
    readonly property string iBell: "\uf0f3"
    readonly property string iBellSlash: "\uf1f6"
    readonly property string iClock: "\uf017"
    readonly property string iFolder: "\uf07b"
    readonly property string iFolderOpen: "\uf07c"
    readonly property string iMusic: "\uf001"
    readonly property string iVolumeHigh: "\uf028"
    readonly property string iVolumeX: "\uf6a9"
    readonly property string iTrash: "\uf2ed"
    readonly property string iPen: "\uf304"
    readonly property string iXmark: "\uf00d"
    readonly property string iChevronUp: "\uf077"
    readonly property string iChevronDown: "\uf078"
    readonly property string iPlus: "\uf067"
    readonly property string iMinus: "\uf068"
    readonly property string iCheck: "\uf00c"
    readonly property string iStop: "\uf04d"
    readonly property string iWarning: "\uf071"
    readonly property string iArrowUp: "\uf062"
    // on-screen keyboard (OnScreenKeyboard.qml / label field toggle)
    readonly property string iKeyboard: "\uf11c"
    readonly property string iBackspace: "\uf55a" // delete-left
    readonly property string iEnter: "\uf090" // arrow-right-to-bracket
    readonly property string iShift: "\uf062" // arrow-up as shift glyph
    // weather (WeatherWidget.qml - codepoints verified present in the TTF)
    readonly property string iSun: "\uf185"
    readonly property string iMoon: "\uf186"
    readonly property string iCloudSun: "\uf6c4"
    readonly property string iCloudRain: "\uf73d"
    readonly property string iCloudMoon: "\uf6c3"
    readonly property string iCloud: "\uf0c2"
    readonly property string iShowers: "\uf740" // cloud-showers-heavy
    readonly property string iBolt: "\uf76c" // cloud-bolt (thunderstorm)
    readonly property string iSnow: "\uf2dc" // snowflake (cloud-snow is not in the TTF)
    readonly property string iSmog: "\uf75f" // fog
    readonly property string iGrid: "\uf00a" // table-cells-large
    readonly property string iRadio: "\uf8d7"
    readonly property string iPlay: "\uf04b"
    readonly property string iBackward: "\uf048" // backward-step (previous)
    readonly property string iForward: "\uf051" // forward-step (next)
    readonly property string iGear: "\uf013"
    readonly property string iRss: "\uf09e"
    readonly property string iWind: "\uf72e"
    readonly property string iDroplet: "\uf043"
    readonly property string iThermo: "\uf2c9" // thermometer-half
    readonly property string iLocationDot: "\uf3c5"
}
