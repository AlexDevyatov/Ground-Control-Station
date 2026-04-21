import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    width: 1360
    height: 820
    visible: true
    title: "Mini Ground Control Station"
    color: "#06131d"

    readonly property color bg: "#06131d"
    readonly property color panel: "#102433"
    readonly property color panelAlt: "#153145"
    readonly property color textPrimary: "#f4f7fb"
    readonly property color textSecondary: "#8ea8bd"
    readonly property color accent: "#67d3ff"
    readonly property color accentStrong: "#1fb6ff"
    readonly property color success: "#65f0b5"
    readonly property color danger: "#ff7f92"
    readonly property color warning: "#ffd36c"

    function statusColor(status) {
        if (status === "OK")
            return success
        if (status === "LOST")
            return danger
        return warning
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#081722" }
            GradientStop { position: 1.0; color: "#030a10" }
        }
    }

    Item {
        anchors.fill: parent

        Rectangle {
            width: parent.width * 0.42
            height: width
            radius: width / 2
            x: -width * 0.15
            y: -height * 0.3
            color: "#11314b"
            opacity: 0.18
        }

        Rectangle {
            width: parent.width * 0.3
            height: width
            radius: width / 2
            x: parent.width * 0.82
            y: parent.height * 0.65
            color: "#0f4660"
            opacity: 0.22
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 20

        RowLayout {
            Layout.fillWidth: true
            spacing: 18

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Label {
                    text: "Flight Telemetry Console"
                    color: textPrimary
                    font.pixelSize: 30
                    font.bold: true
                }

                Label {
                    text: telemetryController.connectionLabel
                    color: textSecondary
                    font.pixelSize: 14
                }
            }

            Rectangle {
                radius: 18
                color: "#0e2231"
                border.color: statusColor(telemetryController.linkStatus)
                border.width: 1
                implicitWidth: 170
                implicitHeight: 54

                Row {
                    anchors.centerIn: parent
                    spacing: 10

                    Rectangle {
                        width: 12
                        height: 12
                        radius: 6
                        color: statusColor(telemetryController.linkStatus)
                    }

                    Column {
                        spacing: 2

                        Label {
                            text: telemetryController.linkStatus
                            color: textPrimary
                            font.pixelSize: 16
                            font.bold: true
                        }

                        Label {
                            text: "Link status"
                            color: textSecondary
                            font.pixelSize: 12
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 18

            ColumnLayout {
                Layout.preferredWidth: 360
                Layout.fillHeight: true
                spacing: 16

                Repeater {
                    model: [
                        { label: "Latitude", value: telemetryController.latitude.toFixed(6), suffix: "deg" },
                        { label: "Longitude", value: telemetryController.longitude.toFixed(6), suffix: "deg" },
                        { label: "Altitude", value: telemetryController.altitude.toFixed(1), suffix: "m" },
                        { label: "Speed", value: telemetryController.speed.toFixed(1), suffix: "m/s" }
                    ]

                    delegate: Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 112
                        radius: 24
                        color: panel
                        border.color: "#23465f"
                        border.width: 1

                        Column {
                            anchors.fill: parent
                            anchors.margins: 18
                            spacing: 8

                            Label {
                                text: modelData.label
                                color: textSecondary
                                font.pixelSize: 14
                            }

                            Row {
                                spacing: 10

                                Label {
                                    text: modelData.value
                                    color: textPrimary
                                    font.pixelSize: 30
                                    font.bold: true
                                }

                                Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: modelData.suffix
                                    color: accent
                                    font.pixelSize: 15
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 24
                    color: panelAlt
                    border.color: "#2a526d"
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 12

                        Label {
                            text: "Mission Notes"
                            color: textPrimary
                            font.pixelSize: 18
                            font.bold: true
                        }

                        Label {
                            width: parent.width
                            wrapMode: Text.WordWrap
                            text: "Архитектура держит UI отдельно от сети. UDP получает пакеты в worker thread, затем controller обновляет QML через signals/slots."
                            color: textSecondary
                            font.pixelSize: 14
                        }

                        Label {
                            width: parent.width
                            wrapMode: Text.WordWrap
                            text: telemetryController.lastError.length > 0
                                  ? "Last parser/network issue: " + telemetryController.lastError
                                  : "Ошибок парсинга нет. Отправь UDP JSON на порт 45454, чтобы увидеть поток телеметрии."
                            color: telemetryController.lastError.length > 0 ? warning : textSecondary
                            font.pixelSize: 13
                        }

                        Item { width: 1; height: 8 }

                        Button {
                            text: "Restart UDP Listener"
                            onClicked: telemetryController.restart()
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 28
                color: "#0b1d2a"
                border.color: "#21455b"
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 16

                    RowLayout {
                        Layout.fillWidth: true

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4

                            Label {
                                text: "Tactical Map"
                                color: textPrimary
                                font.pixelSize: 22
                                font.bold: true
                            }

                            Label {
                                text: "Упрощённая карта-трек для демонстрации движения и состояния канала"
                                color: textSecondary
                                font.pixelSize: 13
                            }
                        }

                        Rectangle {
                            radius: 16
                            color: "#102a3b"
                            implicitWidth: 120
                            implicitHeight: 44

                            Column {
                                anchors.centerIn: parent
                                spacing: 1

                                Label {
                                    text: telemetryController.packetCount
                                    color: textPrimary
                                    font.pixelSize: 18
                                    font.bold: true
                                    horizontalAlignment: Text.AlignHCenter
                                }

                                Label {
                                    text: "Packets"
                                    color: textSecondary
                                    font.pixelSize: 12
                                    horizontalAlignment: Text.AlignHCenter
                                }
                            }
                        }
                    }

                    Rectangle {
                        id: mapSurface

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 24
                        color: "#07141d"
                        border.color: "#183549"
                        border.width: 1
                        clip: true

                        function pointX(lon) {
                            return ((lon + 180.0) / 360.0) * width
                        }

                        function pointY(lat) {
                            return ((90.0 - lat) / 180.0) * height
                        }

                        Repeater {
                            model: 8

                            delegate: Rectangle {
                                width: parent.width
                                height: 1
                                y: (index + 1) * parent.height / 9
                                color: "#123247"
                                opacity: 0.55
                            }
                        }

                        Repeater {
                            model: 10

                            delegate: Rectangle {
                                width: 1
                                height: parent.height
                                x: (index + 1) * parent.width / 11
                                color: "#123247"
                                opacity: 0.55
                            }
                        }

                        Canvas {
                            id: trailCanvas
                            anchors.fill: parent

                            Connections {
                                target: telemetryController
                                function onTrailChanged() {
                                    trailCanvas.requestPaint()
                                }
                            }

                            onPaint: {
                                var ctx = getContext("2d")
                                ctx.clearRect(0, 0, width, height)
                                ctx.lineWidth = 3
                                ctx.strokeStyle = "#57c7ff"
                                ctx.beginPath()

                                var trail = telemetryController.trail
                                for (var i = 0; i < trail.length; ++i) {
                                    var point = trail[i]
                                    var x = mapSurface.pointX(point.lon)
                                    var y = mapSurface.pointY(point.lat)

                                    if (i === 0)
                                        ctx.moveTo(x, y)
                                    else
                                        ctx.lineTo(x, y)
                                }

                                ctx.stroke()
                            }
                        }

                        Repeater {
                            model: telemetryController.trail

                            delegate: Rectangle {
                                required property var modelData

                                width: index === telemetryController.trail.length - 1 ? 18 : 8
                                height: width
                                radius: width / 2
                                color: index === telemetryController.trail.length - 1 ? accentStrong : "#2d6680"
                                border.color: index === telemetryController.trail.length - 1 ? "#b5ecff" : "transparent"
                                border.width: 1
                                x: mapSurface.pointX(modelData.lon) - width / 2
                                y: mapSurface.pointY(modelData.lat) - height / 2
                                opacity: index === telemetryController.trail.length - 1 ? 1.0 : 0.55
                            }
                        }

                        Rectangle {
                            anchors.left: parent.left
                            anchors.bottom: parent.bottom
                            anchors.margins: 16
                            radius: 18
                            color: "#0e2637"
                            width: 260
                            height: 74

                            Column {
                                anchors.fill: parent
                                anchors.margins: 14
                                spacing: 4

                                Label {
                                    text: "Vehicle"
                                    color: textSecondary
                                    font.pixelSize: 12
                                }

                                Label {
                                    text: telemetryController.latitude.toFixed(6) + ", " + telemetryController.longitude.toFixed(6)
                                    color: textPrimary
                                    font.pixelSize: 16
                                    font.bold: true
                                }

                                Label {
                                    text: "ALT " + telemetryController.altitude.toFixed(1) + " m   |   SPD " + telemetryController.speed.toFixed(1) + " m/s"
                                    color: accent
                                    font.pixelSize: 13
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
