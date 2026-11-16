// FileBrowser.qml: Touch file browser for the alarm sound.
import QtQuick
import Qt.labs.folderlistmodel

// Touch-friendly file browser (custom - NOT the system FileDialog, which is
// not usable on a touch kiosk without a mouse). Lists folders + audio files
// of `folder`, emits fileSelected(url) when a file is tapped.
//
// Usage: fileBrowser.open(startFolder), listen to fileSelected / cancelled.
Rectangle {
    id: root
    objectName: "fileBrowser" // for tests / remote inspection


    visible: false
    color: Theme.bgPage

    /// Folder shown when open() is called without an argument (configurable).
    property string defaultFolder: "/"

    /// Current folder (plain path, e.g. "/data/sounds").
    property string folder: defaultFolder

    /// Audio file name filters (folders are always shown for navigation).
    property var nameFilters: ["*.mp3", "*.wav", "*.ogg", "*.oga", "*.flac", "*.aac", "*.m4a",
                               "*.opus", "*.wma", "*.mp4"]

    /// Emitted with the selected file as a URL string ("file:///...").
    signal fileSelected(string url)

    /// Emitted when the browser is closed without a selection.
    signal cancelled()

    function open(startFolder) {
        if (startFolder !== undefined && startFolder.length > 0)
            folder = startFolder
        else
            folder = defaultFolder
        visible = true
    }

    function close() {
        visible = false
    }

    /// file:// URL -> plain path.
    function toPath(url) {
        var s = url.toString()
        if (s.startsWith("file://"))
            s = s.substring(7)
        return decodeURIComponent(s)
    }

    FolderListModel {
        id: dirModel
        objectName: "dirModel"
        folder: "file://" + root.folder
        nameFilters: root.nameFilters
        showDirs: true
        showDotAndDotDot: false
        showOnlyReadable: true
        sortField: FolderListModel.Name
    }

    // Header: up-navigation, current path, cancel.
    Item {
        id: headerBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 88

        Rectangle {
            id: upButton
            anchors.left: parent.left
            anchors.leftMargin: Theme.s12
            anchors.verticalCenter: parent.verticalCenter
            width: 96
            height: 56
            radius: Theme.radiusControl
            color: upMa.pressed ? Theme.surfaceRaised : Theme.surface
            border.color: Theme.hairline
            border.width: 1
            enabled: dirModel.parentFolder.toString().length > 0
                     && root.toPath(dirModel.parentFolder) !== root.folder
            opacity: enabled ? 1.0 : 0.4
            Row {
                anchors.centerIn: parent
                spacing: Theme.s8
                Icon {
                    glyph: Theme.iArrowUp
                    color: Theme.textPrimary
                    font.pixelSize: 20
                    width: 20
                    height: 20
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Up")
                    color: Theme.textPrimary
                    font.pixelSize: Theme.typeMeta
                }
            }
            MouseArea {
                id: upMa
                anchors.fill: parent
                onClicked: root.folder = root.toPath(dirModel.parentFolder)
            }
        }

        Text {
            anchors.left: upButton.right
            anchors.leftMargin: Theme.s16
            anchors.right: cancelBtn.left
            anchors.rightMargin: Theme.s16
            anchors.verticalCenter: parent.verticalCenter
            text: root.folder
            color: Theme.textSecondary
            font.pixelSize: Theme.typeBody
            elide: Text.ElideMiddle
        }

        Item {
            id: cancelBtn
            anchors.right: parent.right
            anchors.rightMargin: Theme.s12
            anchors.verticalCenter: parent.verticalCenter
            width: Theme.touchMin
            height: Theme.touchMin
            Icon {
                anchors.centerIn: parent
                glyph: Theme.iXmark
                color: cancelMa.pressed ? Theme.textPrimary : Theme.textSecondary
                font.pixelSize: Theme.iconSize
                width: Theme.iconSize
                height: Theme.iconSize
            }
            MouseArea {
                id: cancelMa
                anchors.fill: parent
                onClicked: {
                    root.close()
                    root.cancelled()
                }
            }
        }
    }

    Rectangle {
        anchors.top: headerBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: Theme.hairline
    }

    ListView {
        id: list
        objectName: "fileList"
        anchors.top: headerBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        clip: true
        model: dirModel

        Text {
            anchors.centerIn: parent
            visible: list.count === 0
            text: qsTr("No audio files here")
            color: Theme.textMuted
            font.pixelSize: Theme.typeBody
        }

        delegate: Item {
            id: dlg
            // Qt 6: `model` inside a delegate binds to the view's model
            // PROPERTY, not the role context - so declare the roles as
            // required properties (this is the qmllint-clean way).
            // NOTE: use only the stable roles fileName/filePath - Qt 6
            // renamed isFolder/fileURL to fileIsDir/fileUrl, so folder-ness
            // comes from the isFolder(index) METHOD (exists in Qt 5 + 6).
            required property int index
            required property string fileName
            required property string filePath

            readonly property bool isDir: dirModel.isFolder(dlg.index)
            // filePath -> file:// URL (percent-encode each path segment).
            readonly property string fileUrlString: "file://" +
                dlg.filePath.split("/").map(encodeURIComponent).join("/")

            width: list.width
            height: 72

            Row {
                anchors.fill: parent
                anchors.leftMargin: Theme.s24
                anchors.rightMargin: Theme.s24
                spacing: Theme.s16

                Icon {
                    glyph: dlg.isDir ? Theme.iFolder : Theme.iMusic
                    color: dlg.isDir ? Theme.accent : Theme.textSecondary
                    font.pixelSize: Theme.iconSize
                    width: Theme.iconSize
                    height: Theme.iconSize
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    width: parent.width - Theme.s24 * 2 - Theme.iconSize - Theme.s16
                    anchors.verticalCenter: parent.verticalCenter
                    text: dlg.fileName
                    color: Theme.textPrimary
                    font.pixelSize: Theme.typeBody
                    elide: Text.ElideRight
                }
            }

            // Hairline separator (no alternating row tints).
            Rectangle {
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.leftMargin: Theme.s24
                anchors.right: parent.right
                height: 1
                color: Theme.hairline
            }

            MouseArea {
                id: ma
                anchors.fill: parent
                onClicked: {
                    backlight.poke()
                    if (dlg.isDir)
                        root.folder = dlg.filePath
                    else {
                        root.close()
                        root.fileSelected(dlg.fileUrlString)
                    }
                }
            }
        }
    }
}
