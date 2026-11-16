// FlowWidget.qml: Wrapper for a start-page widget in the flowing layout.
import QtQuick

// Wrapper for a start-page widget inside the flowing layout (Main.qml stacks
// the visible widgets top-to-bottom in a Column - no coordinates, no overlap).
// It only adds two things:
//   * visibility: the user's choice from LayoutService (WidgetPicker), a hidden
//     widget is `visible: false`, so the Column collapses its slot and the
//     others move up.
//   * tapped(): a short tap on the widget background (content with its own
//     buttons keeps working, the tap area sits below it).
//
// Usage:
//   FlowWidget {
//       widgetName: "weather"       // storage key
//       height: weatherCard.implicitHeight
//       WeatherWidget { id: weatherCard, anchors.fill: parent }
//       onTapped: weatherCard.nextCondition()
//   }
Item {
    id: root
    objectName: "widget-" + widgetName

    /// Storage key in LayoutService ("clock", "weather", ...).
    property string widgetName: ""
    /// Visibility used until the user toggled the widget in the picker.
    property bool shownByDefault: true
    property bool shown: true
    visible: shown

    /// Emitted on a tap that hits the widget background.
    signal tapped()

    default property alias content: contentItem.data

    Item {
        id: contentItem
        anchors.fill: parent
        z: 0
    }

    // Below the content: buttons inside the widget receive their own touches.
    MouseArea {
        anchors.fill: parent
        z: -1
        onPressed: backlight.poke() // touch = activity (idle-blank reset)
        onClicked: root.tapped()
    }

    Connections {
        target: layoutService
        function onWidgetVisibleChanged(name, v) {
            if (name === root.widgetName)
                root.shown = v
        }
    }

    Component.onCompleted: shown = layoutService.isWidgetVisible(widgetName, shownByDefault)
}
