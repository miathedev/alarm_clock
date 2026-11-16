// RadioSettingsPage.qml: station list and station search.
import QtQuick

// Page of WidgetSettings. `host` is the WidgetSettings overlay (settings access,
// on-screen keyboard, widget instances).
SettingsPage {
    topMargin: Theme.s8
    required property var host

    SectionLabel { text: qsTr("Your stations") }
    Repeater {
        objectName: "radioStationRepeater"
        model: host.radioWidget ? host.radioWidget.stations : []
        delegate: SettingsRow {
            required property var modelData
            required property int index
            width: parent.width
            title: modelData.name
            highlighted: host.radioWidget && index === host.radioWidget.stationIndex
            onClicked: host.radioWidget.selectStation(index)
            IconButton {
                objectName: "radioRemove-" + index
                visible: host.radioWidget.stations.length > 1
                glyph: Theme.iTrash
                glyphColor: Theme.negative
                onClicked: host.radioWidget.removeStation(index)
            }
        }
    }

    SectionLabel { text: qsTr("Find stations (radio-browser.info)") }
    SettingsTextField {
        objectName: "radioSearchField"
        width: parent.width
        placeholder: qsTr("Search by name, e.g. 80s80s")
        onActivated: function (f) { host.openKeyboard(f) }
        onSubmitted: function (t) { radioBrowser.search(t) }
    }
    Text {
        width: parent.width
        visible: radioBrowser.searching || radioBrowser.error !== ""
        text: radioBrowser.searching ? qsTr("Searching ...") : radioBrowser.error
        color: radioBrowser.error !== "" && !radioBrowser.searching ? Theme.negative
                                                                  : Theme.textMuted
        font.pixelSize: Theme.typeMeta
        wrapMode: Text.WordWrap
    }
    Repeater {
        objectName: "radioResultRepeater"
        model: radioBrowser.results
        delegate: SettingsRow {
            id: resultRow
            required property var modelData
            readonly property bool added: host.radioWidget
                && host.radioWidget.hasStation(modelData.uuid, modelData.url)
            width: parent.width
            title: modelData.name
            subtitle: [modelData.country, modelData.codec,
                       modelData.bitrate > 0 ? modelData.bitrate + "k" : ""]
                      .filter(function (x) { return x }).join(" - ")
            onClicked: if (!added) host.radioWidget.addStation(modelData)
            IconButton {
                objectName: "radioAdd-" + resultRow.modelData.uuid
                glyph: resultRow.added ? Theme.iCheck : Theme.iPlus
                glyphColor: resultRow.added ? Theme.positive : Theme.accent
                onClicked: if (!resultRow.added) host.radioWidget.addStation(resultRow.modelData)
            }
        }
    }
}
