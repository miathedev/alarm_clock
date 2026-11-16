// SettingsRow.qml: card row with title, subtitle and trailing controls.
import QtQuick

// Card row: title (+ optional subtitle) on the left, children go to the right.
Rectangle {
    id: row
    property string title: ""
    property string subtitle: ""
    property bool highlighted: false
    signal clicked()
    default property alias trailing: trailingItem.data
    height: Theme.rowHeight - Theme.s16
    radius: Theme.radiusControl
    color: rowMa.pressed ? Theme.surfaceRaised : Theme.surface
    border.color: highlighted ? Theme.accent : Theme.hairline
    border.width: 1
    MouseArea { id: rowMa; anchors.fill: parent; onClicked: row.clicked() }
    Column {
        anchors.left: parent.left
        anchors.leftMargin: Theme.s16
        anchors.right: trailingItem.left
        anchors.rightMargin: Theme.s8
        anchors.verticalCenter: parent.verticalCenter
        Text {
            width: parent.width
            text: row.title
            color: Theme.textPrimary
            font.pixelSize: Theme.typeBody
            elide: Text.ElideRight
        }
        Text {
            width: parent.width
            visible: row.subtitle !== ""
            text: row.subtitle
            color: Theme.textMuted
            font.pixelSize: Theme.typeMeta
            elide: Text.ElideRight
        }
    }
    Item {
        id: trailingItem
        anchors.right: parent.right
        anchors.rightMargin: Theme.s8
        anchors.verticalCenter: parent.verticalCenter
        width: childrenRect.width
        height: Theme.touchMin
    }
}
