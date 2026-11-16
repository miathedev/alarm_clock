// Icon.qml: One Font Awesome glyph.
import QtQuick

// One Font Awesome glyph. The font ships inside the binary
// (qrc:/fonts/fa-solid-900.ttf, Font Awesome Free - see app/fonts/OFL.txt).
//
// Usage:  Icon { glyph: Theme.iBell, color: Theme.textMuted, font.pixelSize: Theme.iconSize }
Text {
    id: root

    /// Codepoint from Theme (e.g. Theme.iBell).
    property string glyph: ""

    FontLoader {
        id: fa
        source: "qrc:/fonts/fa-solid-900.ttf"
    }

    text: glyph
    font.family: fa.status === FontLoader.Ready ? fa.name : root.font.family
    horizontalAlignment: Text.AlignHCenter
    verticalAlignment: Text.AlignVCenter
}
