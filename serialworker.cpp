#include "serialworker.h"
#include <QDebug>

SerialWorker::SerialWorker(QObject *parent)
    : QObject(parent)
    , m_serial(new QSerialPort(this)) 
{
    connect(m_serial, &QSerialPort::readyRead, this, &SerialWorker::onReadyRead);
    connect(m_serial, &QSerialPort::errorOccurred, this, &SerialWorker::onErrorOccurred);
}
SerialWorker::~SerialWorker()
{
    close();
}

bool SerialWorker::open(const QString &portName, int baudRate)
{
    m_serial->setPortName(portName);
    m_serial->setBaudRate(baudRate);
    m_serial->setDataBits(QSerialPort::Data8); 
    m_serial->setParity(QSerialPort::NoParity);
    m_serial->setStopBits(QSerialPort::OneStop);
    m_serial->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serial->open(QIODevice::ReadWrite)) 
    {
        emit errorOccurred(tr("Failed to open port %1: %2").arg(portName, m_serial->errorString()));
        return false;
    }
    return true;
}

void SerialWorker::close()
{
    if (m_serial->isOpen())
    {
        m_serial->close();
    }
    m_rxBuffer.clear();
}

bool SerialWorker::isOpen() const
{
    return m_serial->isOpen();
}

void SerialWorker::sendFrame(uint8_t cmd, const QByteArray &data)
{
    if (!m_serial->isOpen())
    {
        emit errorOccurred(tr("Serial port is not open"));
        return;
    }
    QByteArray frame = buildFrame(cmd, data);
    m_serial->write(frame);
}

void SerialWorker::onReadyRead()
{
    m_rxBuffer.append(m_serial->readAll());
    qDebug() << "收到:" << QString::fromUtf8(m_rxBuffer);  // 临时调试
    m_rxBuffer.clear();
    
    while (true)
    {
        int consumed = 0;
        ParsedFrame frame = parseFrame(m_rxBuffer, &consumed);

        if (consumed == 0)
        {
            break;
        }

        m_rxBuffer.remove(0, consumed);
        if (frame.valid)
        {
            emit frameReceived(frame);
        }
        else 
        {
            emit errorOccurred(tr("CRC error in received frame"));
        }
    }
}

void SerialWorker::onErrorOccurred(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError)
        return;

    emit errorOccurred(tr("Serial port error: %1").arg(m_serial->errorString()));
}