import QtQuick

import Nemo
import Nemo.Controls

import Nemo.DBus 2.0
import org.kde.bluezqt 1.0 as BluezQt
import org.glacier.transferengine 1.0

Item {
    id: root

    property var shareAction
    property var shareSheet
    property string statusText: ""
    property QtObject adapter: BluezQt.Manager.usableAdapter
    property int transferId: -1
    property bool transferActive: transferId >= 0

    TransferWatcher {
        id: transferWatcher
        transferId: root.transferId
    }

    DBusInterface {
        id: btAgent
        bus: DBus.SessionBus
        service: "org.nemomobile.lipstick"
        path: "/org/nemomobile/lipstick/bluetoothagent"
        iface: "org.nemomobile.lipstick"
    }

    DBusInterface {
        id: transferEngine
        bus: DBus.SessionBus
        service: "org.nemo.transferengine"
        path: "/org/nemo/transferengine"
        iface: "org.nemo.transferengine"
    }

    BluezQt.DevicesModel {
        id: devicesModel
    }

    Label {
        id: titleLabel
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            margins: Theme.itemSpacingLarge
        }
        text: qsTr("Send via Bluetooth")
        font.pixelSize: Theme.fontSizeLarge
    }

    Item {
        id: progressView
        anchors {
            top: titleLabel.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            margins: Theme.itemSpacingLarge
        }
        visible: root.transferActive

        Label {
            id: transferStateLabel
            anchors {
                top: parent.top
                left: parent.left
                right: parent.right
            }
            wrapMode: Text.Wrap
            text: {
                if (transferWatcher.status === 4) {
                    return qsTr("Transfer complete")
                }
                if (transferWatcher.status === 3) {
                    return qsTr("Transfer canceled")
                }
                if (transferWatcher.status === 5) {
                    return qsTr("Transfer failed")
                }
                if (transferWatcher.progress > 0) {
                    return qsTr("Sending...")
                }
                return qsTr("Waiting for device approval...")
            }
        }

        ProgressBar {
            id: progressBar
            anchors {
                top: transferStateLabel.bottom
                topMargin: Theme.itemSpacingLarge
                left: parent.left
                right: parent.right
            }
            from: 0
            to: 1
            value: transferWatcher.progress
            indeterminate: transferWatcher.status !== 3 && transferWatcher.status !== 4 && transferWatcher.status !== 5 && transferWatcher.progress <= 0
        }

        Label {
            anchors {
                top: progressBar.bottom
                topMargin: Theme.itemSpacingSmall
                left: parent.left
                right: parent.right
            }
            visible: transferWatcher.progress > 0
            text: Math.round(transferWatcher.progress * 100) + "%"
        }

        Button {
            anchors {
                bottom: parent.bottom
                left: parent.left
                right: parent.right
            }
            text: (transferWatcher.status === 3 || transferWatcher.status === 4 || transferWatcher.status === 5) ? qsTr("Close") : qsTr("Cancel")
            onClicked: {
                if (transferWatcher.status === 3 || transferWatcher.status === 4 || transferWatcher.status === 5) {
                    if (shareSheet && shareSheet.close) {
                        shareSheet.close()
                    }
                } else {
                    transferEngine.call("cancelTransfer", [root.transferId])
                }
            }
        }
    }

    Item {
        id: deviceListView
        anchors {
            top: titleLabel.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        visible: !root.transferActive

        Label {
            id: statusLabel
            anchors {
                top: parent.top
                left: parent.left
                right: parent.right
                margins: Theme.itemSpacingLarge
            }
            visible: text.length > 0
            wrapMode: Text.Wrap
            text: root.statusText
        }

        Button {
            id: discoveryButton
            anchors {
                top: statusLabel.visible ? statusLabel.bottom : parent.top
                left: parent.left
                right: parent.right
                margins: Theme.itemSpacingLarge
            }
            visible: root.adapter !== null
            text: root.adapter && root.adapter.discovering ? qsTr("Stop discovery") : qsTr("Pair new device")
            onClicked: {
                if (!root.adapter) {
                    return
                }
                if (root.adapter.discovering) {
                    root.adapter.stopDiscovery()
                } else {
                    root.adapter.startDiscovery()
                    root.statusText = qsTr("Searching for devices...")
                }
            }
        }

        ListView {
            id: devicesView
            anchors {
                top: discoveryButton.visible ? discoveryButton.bottom : (statusLabel.visible ? statusLabel.bottom : parent.top)
                left: parent.left
                right: parent.right
                bottom: parent.bottom
                margins: Theme.itemSpacingLarge
            }
            spacing: Theme.itemSpacingSmall
            clip: true
            model: devicesModel

            delegate: ListViewItemWithActions {
                width: ListView.view.width
                height: Theme.itemHeightLarge
                label: (model.Name && model.Name.length > 0) ? model.Name : model.Address
                description: model.Paired ? qsTr("Paired - tap to send") : qsTr("Tap to pair")
                icon: "image://theme/bluetooth"
                iconColorized: true
                showNext: false

                onClicked: {
                    if (model.Paired) {
                        startTransfer(model.Address)
                    } else {
                        root.statusText = qsTr("Pairing...")
                        btAgent.call("pair", [model.Address])
                    }
                }
            }

            Label {
                anchors.centerIn: parent
                visible: devicesView.count === 0
                width: parent.width - Theme.itemSpacingLarge * 2
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("No Bluetooth devices found. Start discovery to pair a device.")
            }
        }
    }

    function startTransfer(deviceAddress) {
        if (!shareAction || !shareAction.resources || shareAction.resources.length === 0) {
            root.statusText = qsTr("Nothing to share")
            return
        }

        var resource = shareAction.resources[0]
        var source = resource.url ? resource.url : resource
        var mimeType = resource.mimeType ? resource.mimeType : "application/octet-stream"

        var userData = {
            "deviceAddress": deviceAddress
        }

        transferEngine.typedCall("uploadMediaItem", [
            { "type": "s", "value": String(source) },
            { "type": "s", "value": "Glacier-Bluetooth-Share-Method-ID" },
            { "type": "s", "value": String(mimeType) },
            { "type": "b", "value": false },
            { "type": "a{sv}", "value": userData }
        ], function(result) {
            root.transferId = result
            root.statusText = ""
        }, function(error) {
            root.statusText = qsTr("Failed to start transfer")
            console.warn("uploadMediaItem failed:", error)
        })
    }
}
