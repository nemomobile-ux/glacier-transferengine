import QtQuick
import QtQuick.Controls

import Nemo
import Nemo.Controls

import org.glacier.transferengine 1.0

Item {
    id: root

    property var resources: []
    property string mimeType: resources.length > 0 && resources[0].mimeType ? resources[0].mimeType : "*"
    property alias model: methodsModel

    signal closed()

    anchors.fill: parent

    ShareMethodsModel {
        id: methodsModel
        mimeType: root.mimeType
    }

    QtObject {
        id: shareAction
        property var resources: root.resources
    }

    StackView {
        id: stack
        anchors.fill: parent
        initialItem: methodsPage
    }

    Component {
        id: methodsPage

        Item {
            Label {
                id: statusLabel
                anchors.centerIn: parent
                visible: methodsModel.ready && methodsModel.count === 0
                text: qsTr("No share methods available")
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                width: parent.width - Theme.itemSpacingLarge * 2
            }

            ListView {
                anchors.fill: parent
                anchors.margins: Theme.itemSpacingLarge
                clip: true
                spacing: Theme.itemSpacingSmall
                model: methodsModel

                delegate: ListViewItemWithActions {
                    width: ListView.view.width
                    height: Theme.itemHeightLarge
                    label: model.displayName
                    description: model.subtitle
                    icon: model.methodIcon ? model.methodIcon : "image://theme/share-alt"
                    iconColorized: true
                    showNext: true

                    onClicked: {
                        var component = Qt.createComponent(model.shareUIPath)
                        if (component.status === Component.Ready) {
                            stack.push(component, {
                                "shareAction": shareAction,
                                "shareSheet": root
                            })
                        } else if (component.status === Component.Error) {
                            console.warn("Failed to load share UI:", component.errorString())
                        } else {
                            component.statusChanged.connect(function() {
                                if (component.status === Component.Ready) {
                                    stack.push(component, {
                                        "shareAction": shareAction,
                                        "shareSheet": root
                                    })
                                } else if (component.status === Component.Error) {
                                    console.warn("Failed to load share UI:", component.errorString())
                                }
                            })
                        }
                    }
                }
            }
        }
    }

    function close() {
        closed()
    }
}
