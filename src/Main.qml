import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 960
    height: 680
    minimumWidth: 680
    minimumHeight: 480
    visible: true
    title: "Sonata"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property bool confirmQuit: false
    property string selectedId: ""

    // Space focuses the request. It is not the send key: a request has to be
    // able to contain spaces, and a Shortcut on Space would eat them.
    Shortcut {
        sequence: "Space"
        context: Qt.ApplicationShortcut
        enabled: !composer.activeFocus && !win.helpVisible && !win.confirmQuit
        onActivated: composer.forceActiveFocus()
    }
    Shortcut {
        sequences: ["Ctrl+Return", "Ctrl+Enter"]
        context: Qt.ApplicationShortcut
        enabled: !win.confirmQuit
        onActivated: backend.send()
    }
    Shortcut {
        sequence: "D"
        context: Qt.ApplicationShortcut
        enabled: !composer.activeFocus && !win.helpVisible && !win.confirmQuit && win.selectedId !== ""
        onActivated: backend.markDone(win.selectedId)
    }
    Shortcut {
        sequence: "?"
        context: Qt.ApplicationShortcut
        enabled: !composer.activeFocus && !win.confirmQuit
        onActivated: win.helpVisible = !win.helpVisible
    }
    Shortcut {
        sequence: "Q"
        context: Qt.ApplicationShortcut
        enabled: !composer.activeFocus && !win.confirmQuit
        onActivated: {
            if (backend.hasUnsentDraft())
                win.confirmQuit = true
            else
                Qt.quit()
        }
    }
    Shortcut {
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        onActivated: {
            if (win.confirmQuit) {
                win.confirmQuit = false
                return
            }
            if (win.helpVisible) {
                win.helpVisible = false
                return
            }
            composer.focus = false
        }
    }
    Shortcut {
        sequence: "Down"
        context: Qt.ApplicationShortcut
        enabled: !composer.activeFocus && !win.helpVisible && !win.confirmQuit
        onActivated: win.moveSelection(1)
    }
    Shortcut {
        sequence: "Up"
        context: Qt.ApplicationShortcut
        enabled: !composer.activeFocus && !win.helpVisible && !win.confirmQuit
        onActivated: win.moveSelection(-1)
    }

    function moveSelection(delta) {
        var tasks = backend.openTasks
        if (!tasks || tasks.length === 0) {
            selectedId = ""
            return
        }
        var index = -1
        for (var i = 0; i < tasks.length; ++i) {
            if (tasks[i].taskId === selectedId) {
                index = i
                break
            }
        }
        if (index < 0)
            index = delta < 0 ? tasks.length - 1 : 0
        else
            index = Math.max(0, Math.min(tasks.length - 1, index + delta))
        selectedId = tasks[index].taskId
    }

    Connections {
        target: backend
        function onRequestFocus() { composer.forceActiveFocus() }
        function onDraftChanged() {
            if (composer.text !== backend.draft)
                composer.text = backend.draft
        }
        function onTasksChanged() {
            var tasks = backend.openTasks
            for (var i = 0; i < tasks.length; ++i) {
                if (tasks[i].taskId === win.selectedId)
                    return
            }
            win.selectedId = ""
        }
    }

    component BoardColumn : Rectangle {
        id: column
        required property string heading
        required property string emptyTitle
        required property string emptyDetail
        required property var tasks
        property bool allowDone: false
        property string selectedId: ""
        signal select(string taskId)

        color: "#16161a"
        radius: theme.radius

        readonly property var rows: {
            var source = tasks
            var out = []
            if (!source)
                return out
            for (var i = 0; i < source.length; ++i)
                out.push(source[i])
            return out
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 14
            spacing: 12

            Text {
                text: column.heading
                color: "#f4f4f5"
                font.pixelSize: 16
                font.weight: Font.Medium
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ListView {
                    id: list
                    anchors.fill: parent
                    model: column.rows
                    spacing: 8
                    clip: true
                    visible: count > 0
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    delegate: Item {
                        required property var modelData
                        required property int index
                        width: ListView.view.width
                        height: card.height

                        Rectangle {
                            id: card
                            width: parent.width
                            height: inner.implicitHeight + 20
                            radius: theme.radius
                            color: column.selectedId === modelData.taskId ? "#222228" : (cardHover.hovered ? "#1c1c22" : "transparent")
                            border.width: column.selectedId === modelData.taskId ? 1 : 0
                            border.color: theme.accent

                            HoverHandler { id: cardHover }
                            TapHandler { onTapped: column.select(modelData.taskId) }

                            Column {
                                id: inner
                                x: 10
                                y: 10
                                width: parent.width - 20
                                spacing: 4

                                Text {
                                    width: parent.width
                                    text: modelData.title
                                    color: "#f4f4f5"
                                    font.pixelSize: 15
                                    elide: Text.ElideRight
                                }

                                Text {
                                    visible: modelData.body !== ""
                                    width: parent.width
                                    text: modelData.body
                                    color: "#c4c4cc"
                                    font.pixelSize: 13
                                    wrapMode: Text.WordWrap
                                    maximumLineCount: 2
                                    elide: Text.ElideRight
                                }

                                RowLayout {
                                    width: parent.width
                                    spacing: 8

                                    Text {
                                        color: "#b7b7c2"
                                        font.pixelSize: 12
                                        Layout.fillWidth: true
                                        text: {
                                            var language = translator.language
                                            var when = new Date(modelData.created)
                                            if (isNaN(when.getTime()))
                                                return ""
                                            return when.toLocaleString(Qt.locale(), Locale.ShortFormat)
                                        }
                                    }

                                    Button {
                                        visible: column.allowDone
                                        text: qsTr("Mark done")
                                        flat: true
                                        font.pixelSize: 14
                                        Material.foreground: "#f4f4f5"
                                        Material.roundedScale: theme.radius
                                        onClicked: backend.markDone(modelData.taskId)
                                    }
                                }
                            }
                        }
                    }
                }

                Column {
                    anchors.centerIn: parent
                    width: parent.width
                    spacing: 6
                    visible: list.count === 0

                    Text {
                        width: parent.width
                        text: column.emptyTitle
                        color: "#f4f4f5"
                        font.pixelSize: 15
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }

                    Text {
                        width: parent.width
                        text: column.emptyDetail
                        color: "#c4c4cc"
                        font.pixelSize: 13
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        visible: text !== ""
                    }
                }
            }
        }
    }

    component PrimaryButton : Button {
        font.pixelSize: 15
        leftPadding: 16
        rightPadding: 16
        topPadding: 10
        bottomPadding: 10
        // Material's highlighted button stays a dark tint, so the accent is
        // painted here. The label uses whichever of black or white reads on it.
        contentItem: Text {
            text: parent.text
            font: parent.font
            color: parent.enabled ? theme.accentForeground : "#c4c4cc"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
        background: Rectangle {
            color: parent.enabled ? theme.accent : "#2a2a30"
            radius: theme.radius
        }
    }

    component KeyRow : RowLayout {
        required property string keyLabel
        required property string action

        spacing: 14

        Rectangle {
            color: "#2a2a30"
            radius: Math.min(4, theme.radius)
            implicitWidth: Math.max(36, keyText.implicitWidth + 16)
            implicitHeight: keyText.implicitHeight + 8

            Text {
                id: keyText
                anchors.centerIn: parent
                text: keyLabel
                color: "#f4f4f5"
                font.pixelSize: 13
            }
        }

        Text {
            text: action
            color: "#f4f4f5"
            font.pixelSize: 15
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
    }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 20
            spacing: 16

            RowLayout {
                Layout.fillWidth: true

                Text {
                    text: "Sonata"
                    color: "#f4f4f5"
                    font.pixelSize: 22
                    font.weight: Font.Medium
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: qsTr("%n open", "", backend.openCount)
                    color: "#c4c4cc"
                    font.pixelSize: 14
                }
            }

            Text {
                Layout.fillWidth: true
                text: backend.notice ? backend.notice : qsTr("Agents are not connected yet.")
                color: backend.notice ? "#ffb0a4" : "#c4c4cc"
                font.pixelSize: 14
                wrapMode: Text.WordWrap
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 16

                BoardColumn {
                    heading: qsTr("Open")
                    emptyTitle: qsTr("No open requests")
                    emptyDetail: qsTr("Write a request, then press Ctrl+Enter.")
                    tasks: backend.openTasks
                    allowDone: true
                    selectedId: win.selectedId
                    onSelect: (taskId) => win.selectedId = taskId
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }

                BoardColumn {
                    heading: qsTr("Done")
                    emptyTitle: qsTr("Nothing finished yet")
                    emptyDetail: ""
                    tasks: backend.doneTasks
                    allowDone: false
                    selectedId: ""
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                TextArea {
                    id: composer
                    placeholderText: qsTr("Write a request")
                    placeholderTextColor: "#c4c4cc"
                    color: "#f4f4f5"
                    wrapMode: TextArea.Wrap
                    selectByMouse: true
                    leftPadding: 14
                    rightPadding: 14
                    topPadding: 18
                    bottomPadding: 10
                    font.pixelSize: 16
                    Material.background: "#17171b"
                    Material.accent: theme.accent
                    Material.roundedScale: theme.radius
                    Layout.fillWidth: true
                    Layout.preferredHeight: 88
                    Accessible.name: qsTr("Write a request")
                    onTextChanged: {
                        if (text !== backend.draft)
                            backend.draft = text
                    }
                }

                PrimaryButton {
                    text: qsTr("Send")
                    enabled: backend.draft.trim().length > 0
                    Layout.alignment: Qt.AlignVCenter
                    Layout.preferredHeight: 44
                    onClicked: backend.send()
                }
            }

            Text {
                text: qsTr("Ctrl+Enter sends. Esc leaves the request.")
                color: "#c4c4cc"
                font.pixelSize: 13
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        Item {
            anchors.fill: parent
            visible: win.helpVisible

            Rectangle {
                anchors.fill: parent
                color: "#000000"
                opacity: 0.55
                MouseArea { anchors.fill: parent; onClicked: win.helpVisible = false }
            }

            Rectangle {
                width: Math.min(520, parent.width - 48)
                height: helpColumn.implicitHeight + 40
                anchors.centerIn: parent
                color: "#16161a"
                radius: theme.radius

                MouseArea { anchors.fill: parent }

                ColumnLayout {
                    id: helpColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 20
                    spacing: 12

                    Text {
                        text: qsTr("Shortcuts")
                        color: "#f4f4f5"
                        font.pixelSize: 18
                        font.weight: Font.Medium
                    }

                    KeyRow { Layout.fillWidth: true; keyLabel: "Space"; action: qsTr("New request") }
                    KeyRow { Layout.fillWidth: true; keyLabel: "Ctrl+Enter"; action: qsTr("Send") }
                    KeyRow { Layout.fillWidth: true; keyLabel: "Down / Up"; action: qsTr("Choose a request") }
                    KeyRow { Layout.fillWidth: true; keyLabel: "D"; action: qsTr("Mark done") }
                    KeyRow { Layout.fillWidth: true; keyLabel: "?"; action: qsTr("Show or hide shortcuts") }
                    KeyRow { Layout.fillWidth: true; keyLabel: "Esc"; action: qsTr("Close") }
                    KeyRow { Layout.fillWidth: true; keyLabel: "Q"; action: qsTr("Quit") }
                }
            }
        }

        Item {
            anchors.fill: parent
            visible: win.confirmQuit

            Rectangle {
                anchors.fill: parent
                color: "#000000"
                opacity: 0.55
                MouseArea { anchors.fill: parent; onClicked: win.confirmQuit = false }
            }

            Rectangle {
                width: Math.min(420, parent.width - 48)
                height: quitColumn.implicitHeight + 40
                anchors.centerIn: parent
                color: "#16161a"
                radius: theme.radius

                MouseArea { anchors.fill: parent }

                ColumnLayout {
                    id: quitColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 20
                    spacing: 14

                    Text {
                        text: qsTr("Discard this request?")
                        color: "#f4f4f5"
                        font.pixelSize: 18
                        font.weight: Font.Medium
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    PrimaryButton {
                        id: keepButton
                        text: qsTr("Keep writing")
                        Layout.fillWidth: true
                        onClicked: win.confirmQuit = false
                    }

                    Button {
                        text: qsTr("Discard")
                        flat: true
                        font.pixelSize: 15
                        Material.foreground: "#f4f4f5"
                        Material.roundedScale: theme.radius
                        Layout.fillWidth: true
                        onClicked: Qt.quit()
                    }
                }
            }
        }
    }

    onConfirmQuitChanged: {
        if (confirmQuit)
            keepButton.forceActiveFocus()
    }

    Component.onCompleted: {
        if (shotPage === "help") {
            helpVisible = true
        } else if (shotPage === "quit") {
            backend.draft = "Collect the cues for the second movement"
            confirmQuit = true
        } else {
            composer.forceActiveFocus()
        }
    }
}
