// AlarmConfigureWidget.qml: List, add and edit alarms.
import QtQuick

// Alarm management overlay: lists all alarms and lets the user configure them
// (weekday chips + time stepper + label + sound). Pure UI + context-property
// services, all mutations go through AlarmService (persists to JSON, emits
// alarmsChanged -> alarmListModel resets and the ListView follows).
//
// Look: Theme tokens (ink ramp), cards + hairlines, FA icons, no emojis.
// The sound picker is the custom touch FileBrowser (NO system dialogs - not
// touch-friendly on the kiosk). Default folder configurable via `soundFolder`.
Rectangle {
    id: root


    visible: false
    color: Theme.bgPage

    /// Default folder of the sound file browser (configurable).
    property string soundFolder: defaultSoundFolder

    //--- form state -------------------------------------------------------
    property int selDays: 0 // bit mask of LOCAL weekdays (bit 0 = Monday ... bit 6 = Sunday)
    property int selHour: 7
    property int selMinute: 0
    property string selLabel: ""
    readonly property string defaultSound: "qrc:/sounds/alarm.wav"
    property string selSound: defaultSound // "" = default beep too (old alarms), file://... = picked
    property int editingId: 0 // 0 = "add new" mode (QML has no quint64; ids are small)

    function open() {
        resetForm()
        osk.close()
        visible = true
        backlight.poke()
    }

    function close() {
        osk.close()
        visible = false
        cancelEdit()
        backlight.poke()
    }

    function resetForm() {
        selDays = 1 << timeZone.getTodayLocalWeekday()
        selHour = 7
        selMinute = 0
        selLabel = ""
        selSound = defaultSound
        editingId = 0
    }

    function cancelEdit() {
        editingId = 0
        resetForm()
    }

    /// Load an existing alarm into the form (edit mode).
    function startEdit(a) {
        editingId = a.id
        selDays = timeZone.toLocalDays(a.weekdaysUtc, a.timeUtc)
        var lt = timeZone.toLocalTimeOfDays(a.weekdaysUtc, a.timeUtc)
        selHour = parseInt(Qt.formatTime(lt, "HH"))
        selMinute = parseInt(Qt.formatTime(lt, "mm"))
        selLabel = a.label
        selSound = a.soundSource.length > 0 ? a.soundSource : defaultSound
        backlight.poke()
    }

    /// Add (or save over editingId) the alarm from the form. LOCAL time -
    /// AlarmService converts to UTC (DST-aware) and persists.
    function saveAlarm() {
        var ok = false
        if (selDays === 0) // at least one weekday is required
            return
        if (editingId !== 0)
            ok = alarmService.updateAlarmDays(editingId, selDays, selHour, selMinute, selLabel,
                                              selSound)
        else
            ok = alarmService.addAlarmDays(selDays, selHour, selMinute, selLabel, selSound)
        if (ok) {
            resetForm()
            osk.close()
        }
        backlight.poke()
    }

    /// Tap on the label field: focus it and show the on-screen keyboard
    /// (EGLFS has no input method - on the Pi the OSK is the only way to
    /// type, a USB/desktop keyboard still works, the field is not readOnly).
    function focusLabel() {
        labelInput.forceActiveFocus()
        osk.open()
        backlight.poke()
    }

    /// Keyboard toggle button next to the label field.
    function toggleKeyboard() {
        if (osk.visible)
            osk.close()
        else
            focusLabel()
    }

    function toggleEnabled(a) {
        alarmService.setEnabled(a.id, !a.enabled)
        backlight.poke()
    }

    function removeAlarmById(id) {
        alarmService.removeAlarm(id)
        if (editingId === id)
            cancelEdit()
        backlight.poke()
    }

    /// Short display name of the selected sound (last path/URL segment).
    function soundName(url) {
        if (url.length === 0 || url === defaultSound)
            return qsTr("Default beep")
        var s = url.split("/").pop()
        return decodeURIComponent(s)
    }

    //--- header -------------------------------------------------------------
    Item {
        id: headerBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: Theme.headerHeight

        Text {
            anchors.left: parent.left
            anchors.leftMargin: Theme.s24
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Alarms")
            color: Theme.textPrimary
            font.pixelSize: Theme.typeTitle
            font.bold: true
        }

        IconButton {
            anchors.right: parent.right
            anchors.rightMargin: Theme.s16
            anchors.verticalCenter: parent.verticalCenter
            glyph: Theme.iXmark
            glyphColor: Theme.textSecondary
            onClicked: root.close()
        }
    }

    //--- alarm list -----------------------------------------------------------
    ListView {
        id: alarmList
        objectName: "alarmList" // for tests / remote inspection
        anchors.top: headerBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: formCard.top
        anchors.margins: Theme.s16
        clip: true
        model: alarmListModel
        spacing: Theme.s8

        Text {
            anchors.centerIn: parent
            visible: alarmList.count === 0
            text: qsTr("No alarms yet")
            color: Theme.textMuted
            font.pixelSize: Theme.typeBody
        }

        delegate: AlarmRow {
            width: alarmList.width
            onToggleRequested: root.toggleEnabled(alarm)
            onEditRequested: root.startEdit(alarm)
            onRemoveRequested: root.removeAlarmById(alarm.id)
        }
    }

    //--- add/edit form (one card) ---------------------------------------------
    Card {
        id: formCard
        objectName: "formCard"
        anchors.left: parent.left
        anchors.right: parent.right
        // While the on-screen keyboard is open, the form moves up so the
        // label field stays visible above the keys.
        anchors.bottom: osk.visible ? osk.top : parent.bottom
        anchors.margins: Theme.s16
        height: formContent.height + Theme.s24 * 2

        Column {
            id: formContent
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: Theme.s24
            spacing: Theme.s16

            Text {
                text: root.editingId !== 0 ? qsTr("Edit alarm") : qsTr("New alarm")
                color: Theme.textMuted
                font.pixelSize: Theme.typeMeta
            }

            // Weekday chips: any combination (multi-select, bit 0 = Monday ... bit 6 = Sunday).
            Row {
                spacing: Theme.s8
                Repeater {
                    model: timeZone.getWeekdayNames()
                    Chip {
                        required property string modelData
                        required property int index
                        objectName: "dayChip-" + index
                        width: 48 // 7 * 48 + 6 * 8 = 384 <= 400 (card inner width)
                        height: 56
                        text: modelData
                        bold: true
                        on: (root.selDays >> index) & 1
                        onClicked: root.selDays = root.selDays ^ (1 << index)
                    }
                }
            }
            // Presets.
            Row {
                spacing: Theme.s8
                Repeater {
                    model: [
                        { name: "weekdays", label: qsTr("Mon-Fri"), mask: 31 },
                        { name: "weekend", label: qsTr("Sat, Sun"), mask: 96 },
                        { name: "daily", label: qsTr("Every day"), mask: 127 }
                    ]
                    Chip {
                        required property var modelData
                        objectName: "dayPreset-" + modelData.name
                        width: (400 - 2 * Theme.s8) / 3
                        height: 44
                        text: modelData.label
                        fontSize: Theme.typeMeta
                        offColor: Theme.bgPage
                        on: root.selDays === modelData.mask
                        onClicked: root.selDays = modelData.mask
                    }
                }
            }

            TimeStepper {
                anchors.horizontalCenter: parent.horizontalCenter
                hour: root.selHour
                minute: root.selMinute
                onHourEdited: function (h) { root.selHour = h }
                onMinuteEdited: function (m) { root.selMinute = m }
            }

            // Free-text label - on the Pi (EGLFS, no input method) the
            // on-screen keyboard below is used, desktop/USB keyboard works too.
            Rectangle {
                width: parent.width
                height: Theme.touchMin
                radius: Theme.radiusControl
                color: Theme.surfaceRaised
                border.color: labelInput.activeFocus ? Theme.accent : Theme.hairline
                border.width: 1
                TextInput {
                    id: labelInput
                    objectName: "labelInput" // for tests / remote inspection
                    anchors.fill: parent
                    anchors.margins: Theme.s16
                    anchors.rightMargin: 56 // room for the keyboard toggle icon
                    text: root.selLabel
                    onTextChanged: root.selLabel = text
                    color: Theme.textPrimary
                    font.pixelSize: Theme.typeBody
                    verticalAlignment: TextInput.AlignVCenter
                    maximumLength: 60
                }
                Text {
                    anchors.fill: parent
                    anchors.margins: Theme.s16
                    anchors.rightMargin: 56
                    visible: labelInput.text.length === 0 && !labelInput.activeFocus
                    text: qsTr("Label")
                    color: Theme.textMuted
                    font.pixelSize: Theme.typeBody
                    verticalAlignment: Text.AlignVCenter
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: root.focusLabel()
                }
                // Keyboard toggle (declared after the MouseArea -> on top).
                Item {
                    anchors.right: parent.right
                    anchors.rightMargin: Theme.s8
                    anchors.verticalCenter: parent.verticalCenter
                    width: 48
                    height: 48
                    Icon {
                        anchors.centerIn: parent
                        glyph: Theme.iKeyboard
                        color: kbToggleMa.pressed || osk.visible ? Theme.accent : Theme.textMuted
                        font.pixelSize: 20
                        width: 20
                        height: 20
                    }
                    MouseArea {
                        id: kbToggleMa
                        anchors.fill: parent
                        onClicked: root.toggleKeyboard()
                    }
                }
            }

            // Selected sound: name + source buttons.
            Row {
                width: parent.width
                height: 32
                spacing: Theme.s12
                Icon {
                    glyph: Theme.iMusic
                    color: Theme.textMuted
                    font.pixelSize: 20
                    width: 20
                    height: 20
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    width: parent.width - 32
                    height: 32
                    text: root.soundName(root.selSound)
                    color: Theme.textSecondary
                    font.pixelSize: Theme.typeMeta
                    elide: Text.ElideMiddle
                    verticalAlignment: Text.AlignVCenter
                }
            }
            Row {
                width: parent.width
                height: 56
                spacing: Theme.s8

                ActionButton {
                    width: 150
                    height: 56
                    glyph: Theme.iFolderOpen
                    text: qsTr("File")
                    onClicked: {
                        osk.close() // keyboard stays below the file browser
                        fileBrowser.open(root.soundFolder)
                    }
                }
                ActionButton {
                    width: 150
                    height: 56
                    glyph: Theme.iBell
                    text: qsTr("Default")
                    lit: root.selSound === root.defaultSound
                    onClicked: root.selSound = root.defaultSound
                }
            }

            // Save / add (or cancel edit). Primary button = the accent.
            Row {
                width: parent.width
                height: 72
                spacing: Theme.s12

                ActionButton {
                    visible: root.editingId !== 0
                    width: 150
                    height: 72
                    text: qsTr("Cancel")
                    textSize: Theme.typeBody
                    onClicked: root.cancelEdit()
                }
                ActionButton {
                    width: parent.width - (root.editingId !== 0 ? 162 : 0)
                    height: 72
                    glyph: Theme.iPlus
                    glyphSize: Theme.iconSize
                    text: root.editingId !== 0 ? qsTr("Save") : qsTr("Add alarm")
                    textSize: Theme.typeBody
                    primary: true
                    opacity: root.selDays === 0 ? 0.35 : 1.0 // needs >= 1 weekday
                    onClicked: root.saveAlarm()
                }
            }
        }
    }

    // On-screen keyboard for the label field (touch kiosk, EGLFS has no
    // input method). Emits keyPressed/backspacePressed/returnPressed - the
    // wiring to labelInput lives here (the keyboard itself stays generic).
    OnScreenKeyboard {
        id: osk
        objectName: "onScreenKeyboard"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: false
        z: 6 // above the form, below the file browser (z 10)
        onKeyPressed: function (text) {
            labelInput.insert(labelInput.cursorPosition, text)
        }
        onBackspacePressed: {
            if (labelInput.cursorPosition > 0)
                labelInput.remove(labelInput.cursorPosition - 1, labelInput.cursorPosition)
        }
        onReturnPressed: osk.close()
    }

    // Touch file browser for picking the alarm sound (no system dialogs).
    FileBrowser {
        id: fileBrowser
        anchors.fill: parent
        defaultFolder: root.soundFolder
        visible: false
        z: 10
        onFileSelected: function (url) {
            root.selSound = url
            backlight.poke()
        }
        onCancelled: backlight.poke()
    }
}
