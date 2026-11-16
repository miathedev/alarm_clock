// SettingsPage.qml: scrollable column that every settings page of WidgetSettings builds on.
import QtQuick

// Children go into the column (spacing 8, page margins left and right).
Flickable {
    id: page
    default property alias content: col.data
    property int topMargin: Theme.s8

    contentHeight: col.height + Theme.s24
    clip: true

    Column {
        id: col
        x: Theme.pageMargin
        y: page.topMargin
        width: page.width - 2 * Theme.pageMargin
        spacing: Theme.s8
    }
}
