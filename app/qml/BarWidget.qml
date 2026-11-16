// BarWidget.qml: Bottom menu bar.
import QtQuick

// Bottom menu bar of the kiosk UI. Quiet chrome: surface + hairline, one
// accent-free button for now. Pure UI - it only EMITS signals, Main.qml
// decides what happens (callback style).
Rectangle {
    id: root


    implicitHeight: Theme.barHeight
    color: Theme.surface
    border.color: Theme.hairline
    border.width: 1

    /// Emitted when the user wants to manage alarms.
    signal alarmsRequested()
    /// Emitted when the user wants to add/remove start-page widgets.
    signal widgetsRequested()

    Row {
        anchors.centerIn: parent
        spacing: Theme.pageMargin

        Repeater {
            id: buttonRepeater
            model: [
                { label: qsTr("Alarms"), glyph: Theme.iBell, kind: "alarms" },
                { label: qsTr("Settings"), glyph: Theme.iGear, kind: "widgets" }
            ]
            delegate: Rectangle {
                required property var modelData
                // Equal share of the bar width, pageMargin gutters at the edges.
                width: (root.width - (buttonRepeater.count + 1) * Theme.pageMargin)
                       / buttonRepeater.count
                height: 72
                radius: Theme.radiusControl
                color: ma.pressed ? Theme.surfaceRaised : Theme.bgPage
                border.color: Theme.hairline
                border.width: 1

                Row {
                    anchors.centerIn: parent
                    spacing: Theme.s12

                    Icon {
                        glyph: modelData.glyph
                        color: Theme.textPrimary
                        font.pixelSize: Theme.iconSize
                        width: Theme.iconSize
                        height: Theme.iconSize
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.label
                        color: Theme.textPrimary
                        font.pixelSize: Theme.typeBody
                    }
                }

                MouseArea {
                    id: ma
                    objectName: "barButton-" + modelData.kind
                    anchors.fill: parent
                    onClicked: {
                        if (modelData.kind === "alarms")
                            root.alarmsRequested()
                        else
                            root.widgetsRequested()
                    }
                }
            }
        }
    }
}
