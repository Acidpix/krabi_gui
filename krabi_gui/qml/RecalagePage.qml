import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

// Recalage on the borders: put the robot where the map shows it, then start. Possible with or
// without the tirette; the pose and the sequence come from the robot (goal_strategy/config).
Item {
    id: root
    required property var palette

    Rectangle { anchors.fill: parent; color: root.palette.bg }

    RowLayout {
        anchors { fill: parent; margins: 10 }
        spacing: 12

        RecalageMap {
            Layout.fillWidth:  true
            Layout.fillHeight: true
        }

        // ── Pose and start ───────────────────────────────────────────────
        ColumnLayout {
            Layout.preferredWidth: 220
            Layout.maximumWidth:   220
            Layout.fillWidth:      false
            Layout.fillHeight: true
            spacing: 12

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "OÙ POSER LE ROBOT ?"
                color: root.palette.textSec
                font.pixelSize: 11
                font.letterSpacing: 1
                font.weight: Font.Medium
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: !preMatch.hasPose ? "Pose pas reçue du robot"
                    : "x " + preMatch.poseX.toFixed(2) + "   y " + preMatch.poseY.toFixed(2)
                      + "\ncap " + Math.round(preMatch.poseTheta * 180 / Math.PI) + "°"
                color: preMatch.hasPose ? root.palette.textPri : root.palette.textSec
                font.pixelSize: preMatch.hasPose ? 15 : 13
                font.italic: !preMatch.hasPose
                font.family: preMatch.hasPose ? "Monospace" : "Sans Serif"
            }

            RecalageButton {
                palette: root.palette
                Layout.fillWidth: true
                Layout.preferredHeight: 52
            }

            // Refusal of the robot, or full failure (cut in the banner)
            Text {
                Layout.fillWidth:  true
                Layout.fillHeight: true
                wrapMode: Text.WordWrap
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
                text: preMatch.message !== "" ? preMatch.message
                    : preMatch.bannerKind === "error" ? preMatch.bannerText : ""
                color: "#fca5a5"
                font.pixelSize: 12
            }
        }
    }
}
