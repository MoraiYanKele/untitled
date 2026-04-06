#pragma once

#include <QObject>
#include <QSerialPort>
#include "protocol.h"

class SerialWorker : public QObject
{
    Q_OBJECT

public:
    explicit SerialWorker(QObject *parent = nullptr);
    ~SerialWorker() override;

    bool open(const QString &portName, int baudRate);
    void close();
    
    bool isOpen() const;
    void sendFrame(uint8_t cmd, const QByteArray &data);

signals:
 // TODO： emit?
    void frameReceived(const ParsedFrame &frame);
    void errorOccurred(const QString &message);

private slots:
    void onReadyRead();
    void onErrorOccurred(QSerialPort::SerialPortError error);

private:
    QSerialPort *m_serial;
    QByteArray m_rxBuffer; // 接收缓冲区
    
};