// Card.qml: surface with rounded corners and a hairline border (base of all cards).
import QtQuick

// The look every card on the start page and in the overlays shares.
// Content goes inside as children, `clip` keeps it inside the corners.
Rectangle {
    clip: true
    radius: Theme.radiusCard
    color: Theme.surface
    border.color: Theme.hairline
    border.width: 1
}
