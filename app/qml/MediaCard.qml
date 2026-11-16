// MediaCard.qml: card with a status line and prev/play/stop/next buttons (radio, rain).
import QtQuick

// Shared look and button row of RadioWidget and RainWidget. The owner decides
// what the buttons do (signals) and what the status line says.
//
// The buttons get objectName "<prefix>Button-<kind>" with kind prev, <playKind>,
// stop and next (the tests click them by name).
Card {
    id: root

    /// Glyph (Theme.i...) in front of the status line.
    property string icon: ""
    property string statusText: ""
    property bool statusIsError: false
    /// Playing: icon and play button are lit.
    property bool active: false
    property string objectNamePrefix: "media"
    /// objectName kind of the play button ("play" or "start").
    property string playKind: "play"

    signal playRequested()
    signal stopRequested()
    signal previousRequested()
    signal nextRequested()

    implicitHeight: 200

    Column {
        anchors.fill: parent
        anchors.margins: Theme.s24
        spacing: Theme.s12

        Row {
            width: parent.width
            height: Theme.iconRowHeight
            spacing: Theme.s8
            Icon {
                glyph: root.icon
                color: root.active ? Theme.accent : Theme.textMuted
                font.pixelSize: Theme.iconSize
                width: Theme.iconSize
                height: Theme.iconRowHeight
            }
            Text {
                objectName: root.objectNamePrefix + "Status"
                width: parent.width - Theme.iconSize - Theme.s8
                height: Theme.iconRowHeight
                text: root.statusText
                color: root.statusIsError ? Theme.negative : Theme.textSecondary
                font.pixelSize: Theme.typeMeta
                fontSizeMode: Text.Fit
                minimumPixelSize: 12
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
            }
        }

        Row {
            id: buttons
            width: parent.width
            height: Theme.mediaButtonHeight
            spacing: Theme.s12

            Repeater {
                model: [
                    { kind: "prev", glyph: Theme.iBackward },
                    { kind: root.playKind, glyph: Theme.iPlay },
                    { kind: "stop", glyph: Theme.iStop },
                    { kind: "next", glyph: Theme.iForward }
                ]
                delegate: Rectangle {
                    required property var modelData
                    // Only the play button is lit (while playing), stop stays neutral.
                    readonly property bool lit: modelData.kind === root.playKind && root.active
                    width: (buttons.width - 3 * Theme.s12) / 4
                    height: buttons.height
                    radius: Theme.radiusControl
                    color: lit ? Theme.accent : Theme.surfaceRaised
                    opacity: ma.pressed ? 0.7 : 1

                    Icon {
                        anchors.centerIn: parent
                        glyph: parent.modelData.glyph
                        color: parent.lit ? Theme.accentInk : Theme.textPrimary
                        font.pixelSize: Theme.iconSizeLg
                        width: Theme.iconSizeLg
                        height: Theme.iconSizeLg
                    }
                    MouseArea {
                        id: ma
                        objectName: root.objectNamePrefix + "Button-" + parent.modelData.kind
                        anchors.fill: parent
                        onClicked: {
                            switch (parent.modelData.kind) {
                            case root.playKind: root.playRequested(); break
                            case "stop": root.stopRequested(); break
                            case "next": root.nextRequested(); break
                            default: root.previousRequested()
                            }
                        }
                    }
                }
            }
        }
    }
}
