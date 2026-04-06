#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_worker(new SerialWorker(this))
{
    ui->setupUi(this);

    connect(m_worker,  &SerialWorker::frameReceived, this, &MainWindow::onFrameReceived);
    connect(m_worker, &SerialWorker::errorOccurred, this, &MainWindow::onSerialError);

    refreshPorts();
    updateUiConnected(false);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::refreshPorts()
{
    ui->portComboBox->clear();
    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &port : ports)
    {
        ui->portComboBox->addItem(port.portName());
    }
}


void MainWindow::updateUiConnected(bool connected)
{
    ui->openButton->setEnabled(!connected);
    ui->closeButton->setEnabled(connected);
    ui->sendButton->setEnabled(connected);
    ui->portComboBox->setEnabled(!connected);
    ui->baudComboBox->setEnabled(!connected);

    statusBar()->showMessage(connected ? tr("Connected") : tr("Disconnected"));
}


void MainWindow::on_openButton_clicked()
{
    refreshPorts();  // 加这一行
    QString port = ui->portComboBox->currentText();
    int baud = ui->baudComboBox->currentText().toInt();

    if (m_worker->open(port, baud))
    {
        updateUiConnected(true);
    }
}

void MainWindow::on_closeButton_clicked()
{
    m_worker->close();
    updateUiConnected(false);
}

void MainWindow::on_sendButton_clicked()
{
    bool ok;
    uint8_t cmd = ui->cmdLineEdit->text().toUInt(&ok, 16);

    if (!ok)
    {
        statusBar()->showMessage(tr("CMD must be a valid hex number"));
        return;
    }

    QByteArray data;
    QString hexText = ui->dataLineEdit->text();
    hexText.remove(' ');
    hexText.remove('\t');

    if (hexText.size() % 2 != 0)
    {
        statusBar()->showMessage(tr("Data must be a valid hex string"));
        return;
    }

    for (int i = 0; i < hexText.size(); i += 2)
    {
        const QString byteText = hexText.mid(i, 2);
        uint8_t byte = static_cast<uint8_t>(byteText.toUInt(&ok, 16));
        if (!ok)
        {
            statusBar()->showMessage(tr("Data must be a valid hex string"));
            return;
        }
        data.append(static_cast<char>(byte));
    }

    m_worker->sendFrame(cmd, data);
}

void MainWindow::onFrameReceived(const ParsedFrame &frame)
{
    const QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    QString line = QString("[%1] CMD: 0x%2, Data: %3")
            .arg(timestamp)
            .arg(frame.cmd, 2, 16, QChar('0'))
            .arg(QString(frame.data.toHex(' ')));
    ui->receiveTextEdit->append(line);
}

void MainWindow::onSerialError(const QString &message)
{
    const QString timestamp = QDateTime::currentDateTime()
    .toString("yyyy-MM-dd HH:mm:ss");
    ui->receiveTextEdit->append(QString("[%1] [error]  %2").arg(timestamp, message));
    statusBar()->showMessage(message);
}
