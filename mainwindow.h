#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QSerialPortInfo>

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
    void readSerialData();
    void handleError(QSerialPort::SerialPortError error);


private:
    Ui::MainWindow *ui;
    QSerialPort *serialPort; 
};
#endif // MAINWINDOW_H
