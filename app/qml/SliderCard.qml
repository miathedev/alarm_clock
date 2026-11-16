// SliderCard.qml: card with title, value text and a volume style slider.
import QtQuick

// Card with title, value text and a slider (VolumeSlider), `dimmed` greys it
// out (inactive mode) but keeps it usable.
Rectangle {
    id: card
    property string title: ""
    property string valueText: ""
    property real value: 0
    property bool dimmed: false
    /// objectNames of the value text and the slider (tests / remote inspection).
    property string valueName: ""
    property string sliderName: ""
    /// Children (for example a preview button) sit at the bottom right,
    /// the slider gives up their width.
    default property alias trailing: trailingItem.data
    signal moved(real v)
    height: 128
    radius: Theme.radiusControl
    color: Theme.surface
    border.color: Theme.hairline
    border.width: 1
    opacity: dimmed ? 0.5 : 1.0
    Text {
        x: Theme.s16; y: Theme.s8
        text: card.title
        color: Theme.textPrimary
        font.pixelSize: Theme.typeBody
    }
    Text {
        objectName: card.valueName
        anchors.right: parent.right
        anchors.rightMargin: Theme.s16
        y: Theme.s8
        text: card.valueText
        color: Theme.textSecondary
        font.pixelSize: Theme.typeBody
    }
    Item {
        id: trailingItem
        anchors.right: parent.right
        anchors.rightMargin: Theme.s8
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.s8
        width: childrenRect.width
        height: childrenRect.height
    }
    VolumeSlider {
        objectName: card.sliderName
        x: Theme.s16
        width: parent.width - 2 * Theme.s16 - (trailingItem.width > 0 ? trailingItem.width + Theme.s8 : 0)
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.s8
        value: card.value
        onMoved: function (v) { card.moved(v) }
    }
}
