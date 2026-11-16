// OnScreenKeyboard.qml: Touch keyboard for text fields.
import QtQuick

// On-screen keyboard for the touch kiosk. EGLFS has no input method, so on
// the Pi a physical/USB keyboard is optional and text fields need this OSK.
//
// Pure input device - separation of concerns: it only EMITS signals, the
// consumer wires them to a TextInput (see AlarmConfigureWidget.qml):
//
//   OnScreenKeyboard {
//       onKeyPressed: function (t) { input.insert(input.cursorPosition, t) }
//       onBackspacePressed: {
//           if (input.cursorPosition > 0)
//               input.remove(input.cursorPosition - 1, input.cursorPosition)
//       }
//       onReturnPressed: osk.close()
//   }
//
// German QWERTZ layout, two layers (letters / symbols incl. umlauts ä ö ü ß),
// one-shot shift (auto-releases after one letter). All keys are equal width
// per row, height = Theme.touchMin (64 px touch target).
//
// Tests / remote inspection: root objectName "onScreenKeyboard", every key
// "osk-key-<row>-<col>" with an invokable tap(), the public functions
// pressKey/pressBackspace/pressReturn/toggleLayer/toggleShift/open/close/toggle
// are invokable too.
Rectangle {
    id: root
    objectName: "onScreenKeyboard"


    visible: false
    color: Theme.surface
    // 4 rows x touchMin + 3 x s8 spacing + 2 x s12 padding
    height: 4 * Theme.touchMin + 3 * Theme.s8 + 2 * Theme.s12

    /// "letters" | "symbols"
    property string keyLayer: "letters"
    /// One-shot shift (letters keyLayer only), auto-resets after one letter.
    property bool shift: false

    signal keyPressed(string text)
    signal backspacePressed()
    signal returnPressed()

    //--- layout data (tokens, special: shift, backspace, layerToggle, space, return) ---
    readonly property var rowsLetters: [
        ["q", "w", "e", "r", "t", "z", "u", "i", "o", "p"],
        ["a", "s", "d", "f", "g", "h", "j", "k", "l"],
        ["shift", "y", "x", "c", "v", "b", "n", "m", "backspace"],
        ["layerToggle", "space", "return"]
    ]
    readonly property var rowsSymbols: [
        ["1", "2", "3", "4", "5", "6", "7", "8", "9", "0"],
        ["ä", "ö", "ü", "ß", ",", ".", "-", "/", "@", ":"],
        ["layerToggle", "[", "]", "{", "}", "#", "%", "^", "*", "backspace"],
        ["layerToggle", "space", "return"]
    ]
    readonly property var currentRows: keyLayer === "letters" ? rowsLetters : rowsSymbols

    //--- public API (also used by the tests) ---------------------------------
    function pressKey(token) {
        if (token === "shift") { toggleShift(); return }
        if (token === "backspace") { pressBackspace(); return }
        if (token === "layerToggle") { toggleLayer(); return }
        if (token === "return") { pressReturn(); return }
        if (token === "space") { keyPressed(" "); return }
        if (keyLayer === "letters" && shift) {
            keyPressed(token.toUpperCase())
            shift = false // one-shot
        } else {
            keyPressed(token)
        }
    }
    function pressBackspace() { backspacePressed() }
    function pressReturn() { returnPressed() }
    function toggleShift() { if (keyLayer === "letters") shift = !shift }
    function toggleLayer() {
        keyLayer = keyLayer === "letters" ? "symbols" : "letters"
        shift = false
    }
    function open() { visible = true }
    function close() { visible = false }
    function toggle() { visible = !visible }

    //--- top hairline ---------------------------------------------------------
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: Theme.hairline
    }

    //--- keys -------------------------------------------------------------------
    Column {
        id: kbGrid
        anchors.top: parent.top
        anchors.topMargin: Theme.s12
        anchors.left: parent.left
        anchors.leftMargin: Theme.s8
        anchors.right: parent.right
        anchors.rightMargin: Theme.s8
        spacing: Theme.s8

        Repeater {
            model: root.currentRows
            delegate: Row {
                id: keyRow
                required property var modelData
                required property int index
                spacing: Theme.s8

                Repeater {
                    model: keyRow.modelData
                    delegate: Rectangle {
                        id: key
                        required property string modelData // the token
                        required property int index

                        readonly property string token: modelData
                        readonly property bool isChar: token !== "shift" && token !== "backspace"
                                                     && token !== "layerToggle" && token !== "space"
                                                     && token !== "return"
                        readonly property string label: {
                            if (token === "layerToggle")
                                return root.keyLayer === "letters" ? "123" : "ABC"
                            if (token === "space")
                                return qsTr("space")
                            if (root.keyLayer === "letters" && root.shift)
                                return token.toUpperCase()
                            return token
                        }

                        width: (kbGrid.width - (keyRow.modelData.length - 1) * Theme.s8)
                               / keyRow.modelData.length
                        height: Theme.touchMin
                        radius: Theme.radiusControl
                        // The return key is the one accent on the keyboard.
                        color: keyMa.pressed ? Theme.bgDeepest
                                              : (token === "return" ? Theme.accent : Theme.surfaceRaised)
                        border.color: Theme.hairline
                        border.width: 1
                        objectName: "osk-key-" + keyRow.index + "-" + index // for tests

                        function tap() { root.pressKey(token) }

                        // One glyph for the three icon keys, text keys show a label instead.
                        Icon {
                            readonly property var glyphs: ({
                                shift: Theme.iShift, backspace: Theme.iBackspace, "return": Theme.iEnter
                            })
                            visible: glyphs[token] !== undefined
                            anchors.centerIn: parent
                            glyph: glyphs[token] || ""
                            color: token === "return" ? Theme.accentInk
                                   : (token === "shift" && root.shift ? Theme.accent : Theme.textSecondary)
                            font.pixelSize: Theme.iconSize
                            width: Theme.iconSize
                            height: Theme.iconSize
                        }
                        Text {
                            visible: key.isChar || token === "layerToggle" || token === "space"
                            anchors.centerIn: parent
                            text: key.label
                            color: Theme.textPrimary
                            font.pixelSize: key.isChar ? Theme.typeBody : Theme.typeMeta
                            font.bold: token === "layerToggle"
                        }
                        MouseArea {
                            id: keyMa
                            anchors.fill: parent
                            onClicked: key.tap()
                        }
                    }
                }
            }
        }
    }
}
