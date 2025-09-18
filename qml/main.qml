// 导入必要的模块
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import VTK 1.0

ApplicationWindow {
    id: rootWindow
    visible: true
    width: 1600 // 稍微加宽以容纳更多控件
    height: 900
    // --- 添加字体属性 ---
    font.family: "Meiryo UI" // 设置字体家族
    font.pixelSize: 14        // 设置字体大小（像素）
    font.bold: true           // 设置为粗体
    title: "CiBitMEMS-LiDAR 激光雷达"
    color: "#f3ecec" // 设置一个柔和的背景色

    // ------------------ 主布局 (左右两栏) ------------------
    RowLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        // ------------------ 左侧控制面板 ------------------
        Frame {
            id: leftPane
            Layout.fillHeight: true
            Layout.preferredWidth: 420 // 左侧面板宽度
            Layout.minimumWidth: 380
            background: Rectangle {
                color: "#f5f5f5"
                radius: 5
            }

            ScrollView {
                anchors.fill: parent
                clip: true

                ColumnLayout {
                    width: leftPane.width // 确保 ColumnLayout 宽度与父容器一致
                    spacing: 10

                    // 1. 状态与连接区域
                    Frame {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 60
                        background: Rectangle {
                            color: "#ffffff"
                            radius: 5
                            border.color: "#dcdcdc" }

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 10

                            Label {
                                id: statusLabel
                                text: "状态: " + controller.deviceStatus
                                font.pixelSize: 14
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Button {
                                id: connectButton
                                text: controller.deviceStatus === "已连接" ? "断开连接" : "连接设备"
                                Layout.preferredWidth: 100
                                onClicked: {
                                    if (controller.deviceStatus !== "已连接") {
                                        controller.connectDevice("192.168.1.102", 1234)
                                    } else {
                                        controller.disconnectDevice()
                                    }
                                }
                            }
                        }
                    }

                    // 2. 日志区域
                    Frame {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 180
                        background: Rectangle {
                            color: "#ffffff"
                            radius: 5
                            border.color: "#dcdcdc" }

                        TextArea {
                            id: logArea
                            anchors.fill: parent
                            anchors.margins: 5
                            readOnly: true
                            font.family: "monospace"
                            font.pixelSize: 12
                            background: Rectangle {
                                color: "#f0f0f0"
                                radius: 3 }
                            text: "--- 系统日志 ---\n" + controller.detectionResult
                        }
                    }

                    // 3. 点云处理控制区域
                    Frame {
                        Layout.fillWidth: true
                        background: Rectangle {
                            color: "#ffffff"
                            radius: 5
                            border.color: "#dcdcdc" }

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 10

                            Label {
                                text: "点云处理"
                                font.bold: true
                                font.pixelSize: 16
                            }

                            // 欧几里得聚类 (目标检测)
                            Label { text: "目标检测 (聚类)"; font.bold: true; topPadding: 5 }
                            GridLayout {
                                columns: 2
                                columnSpacing: 10
                                Label { text: "聚类容差:"; verticalAlignment: Text.AlignVCenter }
                                SpinBox { id: toleranceSpin; from: 1; to: 20; value: 5; stepSize: 1; Layout.fillWidth: true }
                                Label { text: "最小点数:"; verticalAlignment: Text.AlignVCenter }
                                SpinBox { id: minSizeSpin; from: 10; to: 1000; value: 50; stepSize: 10; Layout.fillWidth: true }
                            }
                            Button {
                                text: "执行目标检测"
                                Layout.fillWidth: true
                                onClicked: controller.applyClustering(toleranceSpin.value, minSizeSpin.value)
                            }
                            Label {
                                id: detectionResultLabel
                                text: "检测结果: " + controller.detectionResult
                                wrapMode: Text.Wrap
                            }

                            // 上采样/稠密化 (MLS)
                            Label { text: "点云稠密化 (MLS)"; font.bold: true; topPadding: 10 }
                            GridLayout {
                                columns: 2
                                columnSpacing: 10
                                Label { text: "搜索半径:"; verticalAlignment: Text.AlignVCenter }
                                SpinBox { id: radiusSpin; from: 1; to: 20; value: 5; stepSize: 1; Layout.fillWidth: true }
                            }
                            Button {
                                text: "执行稠密化"
                                Layout.fillWidth: true
                                onClicked: controller.applyUpsampling(radiusSpin.value)
                            }

                            // 重置
                            Button {
                                id: resetButton
                                text: "恢复原始点云"
                                Layout.fillWidth: true
                                Layout.topMargin: 15
                                onClicked: controller.resetCloud()
                                background: Rectangle {
                                    color: resetButton.pressed ? "#c0392b" : "#e74c3c" // 使用醒目的颜色
                                    radius: 3
                                }
                                contentItem: Text {
                                    text: parent.text
                                    color: "white"
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }
                } // End of ColumnLayout in ScrollView
            } // End of ScrollView
        } // End of Left Pane

        // ------------------ 右侧 3D 渲染面板 ------------------
        Frame {
            id: rightPane
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true // 必须设置，确保 VTK 内容不会画到 Frame 外面
            background: Rectangle { color: "#000000" }

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // VTK 渲染窗口
                VTKRenderItem {
                    id: vtkView
                    objectName: "vtkView"
                    Layout.fillWidth: true
                    Layout.fillHeight: true // 占据主要空间
                }

                // 底部控制栏
                Frame {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 60
                    background: Rectangle { color: "#f5f5f5" }

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 15

                        Button {
                            text: "开启点云测量"; enabled: controller.deviceStatus === "已连接" }
                        Item { Layout.fillWidth: true } // 弹簧

                        Label { text: "点大小:"; verticalAlignment: Text.AlignVCenter }
                        SpinBox {
                            id: pointSizeSpin
                            from: 1
                            to: 10
                            value: 2
                            onValueChanged: vtkView.setPointSize(value)
                        }

                        Button { text: "重置视角"; onClicked: vtkView.resetCamera() }
                        Button { text: "保存点云"; onClicked: { /* TODO: vtkView.savePointCloud() */ } }
                    }
                }
            }
        } // End of Right Pane
    } // End of Main RowLayout
}
