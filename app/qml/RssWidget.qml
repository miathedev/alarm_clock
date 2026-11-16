// RssWidget.qml: RSS headlines card.
import QtQuick

// RSS headlines card (feed comes from the C++ `rssService`). Shows the feed
// title and the latest headlines (2 lines each, elided), tapping the card
// (FlowWidget.tapped -> refresh()) reloads the feed.
Card {
    id: root
    objectName: "rssWidget"


    implicitHeight: 280

    readonly property int maxVisible: 3
    function refresh() { rssService.refresh() }

    Column {
        anchors.fill: parent
        anchors.margins: Theme.s24
        spacing: Theme.s12

        Row {
            width: parent.width
            height: 28
            spacing: Theme.s8
            Icon {
                glyph: Theme.iRss
                color: rssService.error !== "" ? Theme.negative : Theme.textMuted
                font.pixelSize: Theme.iconSize
                width: Theme.iconSize
                height: 28
            }
            Text {
                width: parent.width - Theme.iconSize - Theme.s8
                height: 28
                text: rssService.error !== "" ? rssService.error
                      : (rssService.feedTitle !== "" ? rssService.feedTitle : qsTr("Loading ..."))
                color: rssService.error !== "" ? Theme.negative : Theme.textSecondary
                font.pixelSize: Theme.typeMeta
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
            }
        }

        Rectangle { width: parent.width; height: 1; color: Theme.hairline }

        Repeater {
            objectName: "rssRepeater"
            model: rssService.items.slice(0, root.maxVisible)
            delegate: Text {
                required property var modelData
                width: parent.width
                height: 56
                text: modelData.title
                color: Theme.textPrimary
                font.pixelSize: Theme.typeMeta
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
            }
        }
    }
}
