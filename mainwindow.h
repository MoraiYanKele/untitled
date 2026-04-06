#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QSerialPortInfo>
#include "serialworker.h"

QT_BEGIN_NAMESPACE
namespace Ui
{
    class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_openButton_clicked();
    void on_closeButton_clicked();
    void on_sendButton_clicked();
    void onFrameReceived(const ParsedFrame &frame);
    void onSerialError(const QString &message);


private:
    void refreshPorts();           // 刷新可用端口列表
    void updateUiConnected(bool connected);  // 更新按钮可用状态

    Ui::MainWindow *ui;
    SerialWorker *m_worker; 
};
#endif // MAINWINDOW_H
