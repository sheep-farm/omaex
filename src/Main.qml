import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Window

ApplicationWindow {
    id: win
    width: 520
    height: 120
    minimumWidth: 360
    minimumHeight: 90
    visible: true
    title: "Omaex"

    readonly property bool darkMode: backend.darkMode
    readonly property color pageColor: backend.themeBackground
    readonly property color inkColor: backend.themeForeground
    readonly property color accentColor: backend.themeAccent
    // Every hardcoded size in the interface is expressed at the 520 x 120
    // design size; resizing the window scales the whole face with it. The
    // desktop text scale is folded into the default window size below, and
    // runtime changes resize the window proportionally so the face re-flows
    // live along with the rest of the desktop.
    readonly property real uiScale: Math.min(width / 520, height / 120)
    property real appliedTextScale: backend.textScale

    Connections {
        target: backend

        function onTextScaleChanged() {
            var factor = backend.textScale / win.appliedTextScale;
            win.appliedTextScale = backend.textScale;
            if (win.visibility === Window.Windowed) {
                win.width = Math.round(win.width * factor);
                win.height = Math.round(win.height * factor);
            }
        }
    }

    function scaledSize(pixels) {
        return Math.max(1, Math.round(pixels * uiScale));
    }

    function mixColors(base, tint, amount) {
        return Qt.rgba(
            base.r + (tint.r - base.r) * amount,
            base.g + (tint.g - base.g) * amount,
            base.b + (tint.b - base.b) * amount, 1);
    }

    Material.theme: darkMode ? Material.Dark : Material.Light
    Material.accent: accentColor
    color: pageColor

    Shortcut {
        sequence: "Esc"
        context: Qt.ApplicationShortcut
        onActivated: win.close()
    }

    Shortcut {
        sequence: "Ctrl+Q"
        context: Qt.ApplicationShortcut
        onActivated: win.close()
    }

    // Inline ("ghost text") autocomplete: as soon as what's typed after "@"
    // uniquely narrows down to a shortcut, the rest of its name is shown
    // faded right after the cursor, the way a browser's address bar or a
    // shell completes history. Tab (or Right at the end of the text)
    // accepts it; anything else and it just quietly stays out of the way.
    function completionFor(text) {
        if (!text.startsWith("@"))
            return "";
        const afterAt = text.slice(1);
        if (afterAt.length === 0 || afterAt.indexOf(" ") !== -1)
            return "";
        const prefix = afterAt.toLowerCase();
        for (const name of backend.shortcutNames) {
            if (name.toLowerCase().startsWith(prefix) && name.toLowerCase() !== prefix)
                return name.slice(afterAt.length);
        }
        return "";
    }

    property string ghostRemainder: completionFor(commandField.text)

    function acceptCompletion() {
        if (ghostRemainder.length === 0)
            return;
        commandField.text = commandField.text + ghostRemainder + " ";
        commandField.cursorPosition = commandField.text.length;
    }

    Rectangle {
        id: inputRect
        anchors.centerIn: parent
        width: parent.width - win.scaledSize(48)
        height: win.scaledSize(56)
        radius: win.scaledSize(8)
        color: win.pageColor

        Text {
            id: ghostText
            anchors.left: commandField.left
            anchors.verticalCenter: commandField.verticalCenter
            visible: win.ghostRemainder.length > 0
            text: commandField.text + win.ghostRemainder
            font: commandField.font
            color: win.mixColors(win.pageColor, win.inkColor, 0.35)
        }

        TextField {
            id: commandField
            anchors.fill: parent
            anchors.leftMargin: win.scaledSize(12)
            anchors.rightMargin: win.scaledSize(12)
            leftPadding: 0
            rightPadding: 0
            topPadding: 0
            bottomPadding: 0

            text: backend.command
            font.family: "iA Writer Mono S"
            font.pixelSize: win.scaledSize(18)
            color: win.inkColor

            background: Item {}

            onTextChanged: backend.command = text

            onAccepted: {
                backend.runCommand();
                win.close();
            }

            Keys.onPressed: function(event) {
                const atEnd = cursorPosition === text.length;
                if (win.ghostRemainder.length > 0 && atEnd
                        && (event.key === Qt.Key_Tab || event.key === Qt.Key_Right)) {
                    win.acceptCompletion();
                    event.accepted = true;
                }
            }

            Component.onCompleted: forceActiveFocus()
        }
    }

    // Remember the last windowed geometry rather than whatever the window
    // happens to measure at teardown: a maximized window reports screen-sized
    // dimensions, and the close sequence hides the window before destruction,
    // so neither the live geometry nor the final visibility can be trusted.
    property rect normalGeometry: Qt.rect(x, y, width, height)
    property bool wasMaximized: false

    function trackNormalGeometry() {
        if (visibility === Window.Windowed)
            normalGeometry = Qt.rect(x, y, width, height);
    }

    onXChanged: trackNormalGeometry()
    onYChanged: trackNormalGeometry()
    onWidthChanged: trackNormalGeometry()
    onHeightChanged: trackNormalGeometry()

    onVisibilityChanged: {
        // Fullscreen is a compositor-level toggle (e.g. Hyprland's Super+F)
        // unrelated to this window's own state; only a real maximize should
        // be remembered, otherwise closing while fullscreen would make every
        // future launch open full-screen too.
        if (visibility === Window.Maximized)
            wasMaximized = true;
        else if (visibility === Window.Windowed)
            wasMaximized = false;
    }

    Component.onCompleted: {
        var geometry = backend.windowGeometry();
        if (geometry.valid) {
            x = geometry.x;
            y = geometry.y;
            width = geometry.width;
            height = geometry.height;
            if (geometry.maximized) showMaximized();
        } else {
            // First run: open at the design size, grown by the desktop text scale.
            width = Math.round(520 * backend.textScale);
            height = Math.round(120 * backend.textScale);
        }
        commandField.forceActiveFocus();
    }

    Component.onDestruction: backend.saveWindowGeometry(
        normalGeometry.x, normalGeometry.y,
        normalGeometry.width, normalGeometry.height, wasMaximized)
}
