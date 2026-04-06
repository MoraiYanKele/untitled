# FOC 串口通信第一阶段 实现计划

> **注意：** 本计划面向学习者，每一步都会说明要写什么、为什么这样写。
> 你来动手敲代码，遇到不懂的随时问。

> **学习方式约定（2026-03-29）：**
> 1) 你自己动手实现，助手不一次性代写完整 Task 5~9。
> 2) 在最简功能上做两点增强：
>    - 接收日志增加时间戳，并提供“清空日志”按钮；
>    - Data 输入同时支持空格分隔格式（如 `00 00 03 E8`）和无空格格式（如 `000003E8`）。

**目标：** 实现上位机与 FOC 驱动板的基础二进制帧串口通信，包含协议打包/解析、串口收发、最简 UI。

**架构：** 三层分离——protocol 纯数据处理，serialworker 管串口，mainwindow 管 UI。层与层之间通过 Qt 信号槽通信。

**技术栈：** Qt 6.11, C++17, QSerialPort, Qt Widgets, QTest（用于协议层单元测试）

---

## 文件清单

| 操作 | 文件 | 职责 |
|------|------|------|
| 新建 | `protocol.h` | 帧结构体定义、函数声明 |
| 新建 | `protocol.cpp` | CRC8、打包、解析实现 |
| 新建 | `serialworker.h` | SerialWorker 类声明（信号/槽） |
| 新建 | `serialworker.cpp` | SerialWorker 实现 |
| 修改 | `mainwindow.h` | 添加 SerialWorker 成员，更新槽声明 |
| 修改 | `mainwindow.cpp` | 连接信号槽，处理 UI 交互 |
| 修改 | `mainwindow.ui` | 添加所有 UI 控件 |
| 修改 | `CMakeLists.txt` | 添加新文件到构建 |

---

## Task 1：更新 CMakeLists.txt，加入新文件

**文件：**
- 修改：`CMakeLists.txt`

**📖 C++ 知识点：** Qt 项目用 CMake 管理构建，每个新加的 `.cpp`/`.h` 都要在这里注册，
否则编译器找不到它们。

- [ ] **步骤 1：** 打开 `CMakeLists.txt`，在 `qt_add_executable` 的文件列表里加入新文件：

```cmake
qt_add_executable(untitled
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    protocol.cpp
    protocol.h
    serialworker.cpp
    serialworker.h
)
```

- [ ] **步骤 2：** 保存，确认 Qt Creator / CMake 能正常重新配置（不报错即可，文件还没创建所以暂时会报找不到文件，下一步创建就好）。

---

## Task 2：创建 protocol.h —— 定义帧结构和函数声明

**文件：**
- 新建：`protocol.h`

**📖 C++ 知识点：**
- `#pragma once` 是现代写法，等价于传统的 `#ifndef PROTOCOL_H / #define / #endif` 头文件保护
- `struct` 在 C++ 里和 C 里基本一样，但成员默认是 public，也可以加成员函数
- `QByteArray` 是 Qt 的字节数组，相当于 C 的 `uint8_t[]`，但会自动管理内存

- [ ] **步骤 1：** 在项目根目录新建 `protocol.h`，写入以下内容（自己敲一遍）：

```cpp
#pragma once

#include <QByteArray>
#include <cstdint>

// 帧头常量
constexpr uint8_t FRAME_HEADER1 = 0xAA;
constexpr uint8_t FRAME_HEADER2 = 0x55;

// 命令字节定义
constexpr uint8_t CMD_SET_RPM     = 0x01;
constexpr uint8_t CMD_SET_TORQUE  = 0x02;
constexpr uint8_t CMD_ENABLE      = 0x03;
constexpr uint8_t CMD_READ_PARAM  = 0x10;
constexpr uint8_t CMD_WRITE_PARAM = 0x11;
constexpr uint8_t CMD_STATUS      = 0x81;
constexpr uint8_t CMD_PARAM_REPLY = 0x82;
constexpr uint8_t CMD_FAULT       = 0xFF;

// 解析后的帧结构体
struct ParsedFrame {
    uint8_t    cmd;
    QByteArray data;
    bool       valid;  // CRC 校验是否通过
};

// 函数声明
uint8_t    crc8(const QByteArray &data);
QByteArray buildFrame(uint8_t cmd, const QByteArray &data);
ParsedFrame parseFrame(const QByteArray &buffer, int *bytesConsumed);
```

- [ ] **步骤 2：** 保存，检查有没有拼写错误。此时编译会报错（因为 .cpp 还没有），正常。

---

## Task 3：实现 protocol.cpp —— CRC8 和帧打包

**文件：**
- 新建：`protocol.cpp`

**📖 C++ 知识点：**
- `#include "protocol.h"` 用引号表示找本地文件，`#include <QByteArray>` 用尖括号表示找系统/Qt 库
- `QByteArray` 可以像数组一样用下标访问，也有 `.append()`、`.size()` 等方法
- C++ 的 `static` 局部变量和 C 一样；这里的查找表用 `static const` 定义只初始化一次

- [ ] **步骤 1：** 新建 `protocol.cpp`，先写文件头和 include：

```cpp
#include "protocol.h"
```

- [ ] **步骤 2：** 实现 `crc8()`。CRC8 用查找表法效率最高。先写查找表（256 个元素），再写计算逻辑：

```cpp
uint8_t crc8(const QByteArray &data)
{
    // CRC8 查找表（多项式 0x07）
    static const uint8_t table[256] = {
        0x00,0x07,0x0E,0x09,0x1C,0x1B,0x12,0x15,
        0x38,0x3F,0x36,0x31,0x24,0x23,0x2A,0x2D,
        0x70,0x77,0x7E,0x79,0x6C,0x6B,0x62,0x65,
        0x48,0x4F,0x46,0x41,0x54,0x53,0x5A,0x5D,
        0xE0,0xE7,0xEE,0xE9,0xFC,0xFB,0xF2,0xF5,
        0xD8,0xDF,0xD6,0xD1,0xC4,0xC3,0xCA,0xCD,
        0x90,0x97,0x9E,0x99,0x8C,0x8B,0x82,0x85,
        0xA8,0xAF,0xA6,0xA1,0xB4,0xB3,0xBA,0xBD,
        0xC7,0xC0,0xC9,0xCE,0xDB,0xDC,0xD5,0xD2,
        0xFF,0xF8,0xF1,0xF6,0xE3,0xE4,0xED,0xEA,
        0xB7,0xB0,0xB9,0xBE,0xAB,0xAC,0xA5,0xA2,
        0x8F,0x88,0x81,0x86,0x93,0x94,0x9D,0x9A,
        0x27,0x20,0x29,0x2E,0x3B,0x3C,0x35,0x32,
        0x1F,0x18,0x11,0x16,0x03,0x04,0x0D,0x0A,
        0x57,0x50,0x59,0x5E,0x4B,0x4C,0x45,0x42,
        0x6F,0x68,0x61,0x66,0x73,0x74,0x7D,0x7A,
        0x89,0x8E,0x87,0x80,0x95,0x92,0x9B,0x9C,
        0xB1,0xB6,0xBF,0xB8,0xAD,0xAA,0xA3,0xA4,
        0xF9,0xFE,0xF7,0xF0,0xE5,0xE2,0xEB,0xEC,
        0xC1,0xC6,0xCF,0xC8,0xDD,0xDA,0xD3,0xD4,
        0x69,0x6E,0x67,0x60,0x75,0x72,0x7B,0x7C,
        0x51,0x56,0x5F,0x58,0x4D,0x4A,0x43,0x44,
        0x19,0x1E,0x17,0x10,0x05,0x02,0x0B,0x0C,
        0x21,0x26,0x2F,0x28,0x3D,0x3A,0x33,0x34,
        0x4E,0x49,0x40,0x47,0x52,0x55,0x5C,0x5B,
        0x76,0x71,0x78,0x7F,0x6A,0x6D,0x64,0x63,
        0x3E,0x39,0x30,0x37,0x22,0x25,0x2C,0x2B,
        0x06,0x01,0x08,0x0F,0x1A,0x1D,0x14,0x13,
        0xAE,0xA9,0xA0,0xA7,0xB2,0xB5,0xBC,0xBB,
        0x96,0x91,0x98,0x9F,0x8A,0x8D,0x84,0x83,
        0xDE,0xD9,0xD0,0xD7,0xC2,0xC5,0xCC,0xCB,
        0xE6,0xE1,0xE8,0xEF,0xFA,0xFD,0xF4,0xF3
    };

    uint8_t crc = 0x00;
    for (int i = 0; i < data.size(); ++i) {
        crc = table[crc ^ static_cast<uint8_t>(data[i])];
    }
    return crc;
}
```

**💡 注意：** `static_cast<uint8_t>(data[i])` 这是 C++ 的显式类型转换，比 C 的 `(uint8_t)data[i]` 更安全，编译器能检查转换是否合理。

- [ ] **步骤 3：** 实现 `buildFrame()`：

```cpp
QByteArray buildFrame(uint8_t cmd, const QByteArray &data)
{
    QByteArray frame;
    frame.append(static_cast<char>(FRAME_HEADER1));
    frame.append(static_cast<char>(FRAME_HEADER2));
    frame.append(static_cast<char>(cmd));
    frame.append(static_cast<char>(data.size()));
    frame.append(data);

    // CRC 计算范围：CMD + LEN + DATA
    QByteArray crcInput;
    crcInput.append(static_cast<char>(cmd));
    crcInput.append(static_cast<char>(data.size()));
    crcInput.append(data);
    frame.append(static_cast<char>(crc8(crcInput)));

    return frame;
}
```

- [ ] **步骤 4：** 实现 `parseFrame()`。这个函数从字节缓冲区里找帧头，验证 CRC，返回解析结果：

```cpp
ParsedFrame parseFrame(const QByteArray &buffer, int *bytesConsumed)
{
    *bytesConsumed = 0;
    ParsedFrame result{0, {}, false};

    // 最短帧长度：帧头(2) + CMD(1) + LEN(1) + CRC(1) = 5 字节
    const int minFrameLen = 5;

    for (int i = 0; i <= buffer.size() - minFrameLen; ++i) {
        // 寻找帧头
        if (static_cast<uint8_t>(buffer[i])   != FRAME_HEADER1 ||
            static_cast<uint8_t>(buffer[i+1]) != FRAME_HEADER2) {
            continue;
        }

        uint8_t cmd = static_cast<uint8_t>(buffer[i+2]);
        uint8_t len = static_cast<uint8_t>(buffer[i+3]);

        // 检查缓冲区里有没有完整的帧
        int frameEnd = i + minFrameLen + len;  // 帧尾位置（不含）
        if (frameEnd > buffer.size()) {
            break;  // 数据还没收完，等下一次
        }

        QByteArray data = buffer.mid(i + 4, len);
        uint8_t receivedCrc = static_cast<uint8_t>(buffer[i + 4 + len]);

        // 验证 CRC
        QByteArray crcInput;
        crcInput.append(static_cast<char>(cmd));
        crcInput.append(static_cast<char>(len));
        crcInput.append(data);

        result.cmd   = cmd;
        result.data  = data;
        result.valid = (crc8(crcInput) == receivedCrc);

        *bytesConsumed = frameEnd;
        return result;
    }

    return result;
}
```

- [ ] **步骤 5：** 保存两个文件，在 Qt Creator 里尝试编译，确认 protocol 层没有语法错误。

---

## Task 4：验证协议层 —— 手动在 main.cpp 里测试

**文件：**
- 临时修改：`main.cpp`

**📖 C++ 知识点：**
- `qDebug()` 是 Qt 的调试输出，相当于 C 的 `printf`，用 `<<` 操作符连接内容
- `QByteArray::toHex(' ')` 把字节数组转成十六进制字符串，空格分隔，方便肉眼看

- [ ] **步骤 1：** 临时在 `main.cpp` 里加入测试代码（在 `QApplication` 创建之后、`w.show()` 之前）：

```cpp
#include "protocol.h"
#include <QDebug>

// 在 main() 里添加：
QByteArray data;
data.append(static_cast<char>(0x00));  // rpm 低字节
data.append(static_cast<char>(0x00));
data.append(static_cast<char>(0x03));  // rpm = 0x03E8 = 1000
data.append(static_cast<char>(0xE8));

QByteArray frame = buildFrame(CMD_SET_RPM, data);
qDebug() << "打包帧:" << frame.toHex(' ');

// 再解析回来
int consumed = 0;
ParsedFrame parsed = parseFrame(frame, &consumed);
qDebug() << "解析结果: valid=" << parsed.valid
         << "cmd=" << Qt::hex << parsed.cmd
         << "data=" << parsed.data.toHex(' ');
```

- [ ] **步骤 2：** 运行程序，在 Qt Creator 的「应用程序输出」窗口查看 qDebug 输出。

预期输出类似：
```
打包帧: "aa 55 01 04 00 00 03 e8 XX"   （XX 是 CRC 值）
解析结果: valid= true cmd= 1 data= "00 00 03 e8"
```

- [ ] **步骤 3：** 确认输出正确后，删除 main.cpp 里刚加的测试代码，恢复原样。

---

## Task 5：创建 serialworker.h —— Qt 信号槽初体验

**文件：**
- 新建：`serialworker.h`

**📖 C++ 知识点 —— Qt 信号与槽：**

这是 Qt 最核心的概念，先理解再写代码。

在 C 里，你用函数指针做回调：
```c
void on_data_received(uint8_t *data, int len);
register_callback(on_data_received);
```

Qt 用信号槽替代这个机制：
- **信号（signal）**：某件事发生时"广播"一条消息，比如"串口收到数据了"
- **槽（slot）**：响应信号的普通函数，比如"把数据显示到文本框"
- **connect()**：把信号和槽连起来，类似"订阅"

好处：发送方不需要知道谁在监听，解耦彻底。

`Q_OBJECT` 宏是必须写的，它告诉 Qt 的元对象系统（moc）：这个类有信号/槽，需要生成额外的代码。

- [ ] **步骤 1：** 新建 `serialworker.h`，敲入以下内容：

```cpp
#pragma once

#include <QObject>
#include <QSerialPort>
#include "protocol.h"

class SerialWorker : public QObject
{
    Q_OBJECT  // 必须写，启用信号槽机制

public:
    explicit SerialWorker(QObject *parent = nullptr);
    ~SerialWorker() override;

    bool open(const QString &portName, int baudRate);
    void close();
    bool isOpen() const;
    void sendFrame(uint8_t cmd, const QByteArray &data);

signals:
    // 信号：成功解析到一帧时发出
    void frameReceived(const ParsedFrame &frame);
    // 信号：发生错误时发出
    void errorOccurred(const QString &message);

private slots:
    // 内部槽：串口有数据到来时自动调用
    void onReadyRead();
    void onErrorOccurred(QSerialPort::SerialPortError error);

private:
    QSerialPort *m_serial;
    QByteArray   m_rxBuffer;  // 接收缓冲区，积累字节等待完整帧
};
```

**💡 命名约定：** Qt 项目常见私有成员变量加 `m_` 前缀（member 的意思），这是一种帮助区分局部变量和成员变量的惯例。

- [ ] **步骤 2：** 保存。

---

## Task 6：实现 serialworker.cpp

**文件：**
- 新建：`serialworker.cpp`

**📖 C++ 知识点：**
- `QObject` 的构造函数接受 `parent` 参数，Qt 用这个建立父子关系。子对象会在父对象析构时自动删除，不需要你手动 `delete`。这是 Qt 的内存管理方式，叫**对象树**。
- `new QSerialPort(this)` 中的 `this` 就是把 `m_serial` 的 parent 设为当前对象，析构时自动清理。
- `connect(sender, signal, receiver, slot)` 是 Qt 信号槽连接的标准写法。

- [ ] **步骤 1：** 新建 `serialworker.cpp`，写构造函数和析构函数：

```cpp
#include "serialworker.h"
#include <QDebug>

SerialWorker::SerialWorker(QObject *parent)
    : QObject(parent)
    , m_serial(new QSerialPort(this))  // parent = this，析构时自动删除
{
    // 把串口的信号连接到我们的槽
    connect(m_serial, &QSerialPort::readyRead,
            this, &SerialWorker::onReadyRead);
    connect(m_serial, &QSerialPort::errorOccurred,
            this, &SerialWorker::onErrorOccurred);
}

SerialWorker::~SerialWorker()
{
    close();
    // m_serial 不需要手动 delete，Qt 对象树会处理
}
```

- [ ] **步骤 2：** 实现 `open()`、`close()`、`isOpen()`：

```cpp
bool SerialWorker::open(const QString &portName, int baudRate)
{
    m_serial->setPortName(portName);
    m_serial->setBaudRate(baudRate);
    m_serial->setDataBits(QSerialPort::Data8);
    m_serial->setParity(QSerialPort::NoParity);
    m_serial->setStopBits(QSerialPort::OneStop);
    m_serial->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serial->open(QIODevice::ReadWrite)) {
        emit errorOccurred(tr("无法打开串口: %1").arg(m_serial->errorString()));
        return false;
    }
    return true;
}

void SerialWorker::close()
{
    if (m_serial->isOpen()) {
        m_serial->close();
    }
    m_rxBuffer.clear();
}

bool SerialWorker::isOpen() const
{
    return m_serial->isOpen();
}
```

**💡 `emit` 关键字：** 发射一个信号就是调用 `emit 信号名(参数)`。所有连接了这个信号的槽都会被调用。

- [ ] **步骤 3：** 实现 `sendFrame()`：

```cpp
void SerialWorker::sendFrame(uint8_t cmd, const QByteArray &data)
{
    if (!m_serial->isOpen()) {
        emit errorOccurred(tr("串口未打开"));
        return;
    }
    QByteArray frame = buildFrame(cmd, data);
    m_serial->write(frame);
}
```

- [ ] **步骤 4：** 实现接收槽 `onReadyRead()`。这里用到了循环解析——一次可能收到多帧：

```cpp
void SerialWorker::onReadyRead()
{
    // 把串口缓冲区里的数据追加到我们的接收缓冲区
    m_rxBuffer.append(m_serial->readAll());

    // 循环解析，直到缓冲区里没有完整的帧
    while (true) {
        int consumed = 0;
        ParsedFrame frame = parseFrame(m_rxBuffer, &consumed);

        if (consumed == 0) {
            break;  // 没有完整帧，等更多数据
        }

        // 移除已经解析的字节
        m_rxBuffer.remove(0, consumed);

        if (frame.valid) {
            emit frameReceived(frame);
        } else {
            emit errorOccurred(tr("CRC 校验失败"));
        }
    }
}
```

- [ ] **步骤 5：** 实现错误槽：

```cpp
void SerialWorker::onErrorOccurred(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError) {
        return;
    }
    emit errorOccurred(tr("串口错误: %1").arg(m_serial->errorString()));
}
```

- [ ] **步骤 6：** 保存并编译，确认无报错。

---

## Task 7：设计 UI —— 在 Qt Designer 里拖控件

**文件：**
- 修改：`mainwindow.ui`

**📖 Qt Designer 操作：** 双击 `mainwindow.ui` 会在 Qt Creator 里打开可视化编辑器，直接拖控件比手写 XML 简单得多。

- [ ] **步骤 1：** 打开 `mainwindow.ui`，设置主窗口标题为 `FOC 电机驱动上位机`。

- [ ] **步骤 2：** 在 centralwidget 上拖入一个 `QHBoxLayout`（水平布局），再在里面放两个区域。左边放 `QVBoxLayout`（垂直布局），右边也放 `QVBoxLayout`（用于“清空日志按钮 + 接收区”）。

- [ ] **步骤 3：** 左侧区域依次添加以下控件（ObjectName 很重要，代码里靠它访问）：

| 控件类型 | ObjectName | 属性设置 |
|---------|-----------|--------|
| QLabel | — | 文本：`端口` |
| QComboBox | `portComboBox` | — |
| QLabel | — | 文本：`波特率` |
| QComboBox | `baudComboBox` | 添加选项：9600, 115200, 230400, 460800；默认选 115200 |
| QPushButton | `openButton` | 文本：`打开串口` |
| QPushButton | `closeButton` | 文本：`关闭串口`；enabled = false |
| QFrame | — | frameShape = HLine（分隔线） |
| QLabel | — | 文本：`CMD (hex)` |
| QLineEdit | `cmdLineEdit` | placeholderText：`01` |
| QLabel | — | 文本：`Data (hex)` |
| QLineEdit | `dataLineEdit` | placeholderText：`00 00 03 E8` |
| QPushButton | `sendButton` | 文本：`发送`；enabled = false |
| QSpacerItem | — | 垂直弹簧，把控件推到顶部 |

- [ ] **步骤 4：** 右侧区域添加以下控件：
    - `QPushButton`：ObjectName=`clearLogButton`，文本=`清空日志`
    - `QTextEdit`：ObjectName=`receiveTextEdit`，`readOnly = true`
    - `receiveTextEdit` 字体改为等宽字体（Consolas 或 Courier New）

- [ ] **步骤 5：** 约定日志显示格式带时间戳，例如：
`[12:34:56.789] [CMD:0x81] Data: 00 11 22 33`

- [ ] **步骤 6：** 保存 UI 文件，编译确认没有 XML 错误。

---

## Task 8：更新 mainwindow.h

**文件：**
- 修改：`mainwindow.h`

- [ ] **步骤 1：** 更新 `mainwindow.h`，加入 SerialWorker 和新槽：

```cpp
#pragma once

#include <QMainWindow>
#include <QSerialPortInfo>
#include "serialworker.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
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
    void on_clearLogButton_clicked();
    void onFrameReceived(const ParsedFrame &frame);
    void onSerialError(const QString &message);

private:
    void refreshPorts();           // 刷新可用端口列表
    void updateUiConnected(bool connected);  // 更新按钮可用状态

    Ui::MainWindow *ui;
    SerialWorker   *m_worker;
};
```

---

## Task 9：实现 mainwindow.cpp —— 串联所有模块

**文件：**
- 修改：`mainwindow.cpp`

**📖 C++ 知识点 —— 初始化列表：**
构造函数里 `: ui(...), m_worker(...)` 这部分叫**成员初始化列表**，是 C++ 特有的语法。
比在函数体里赋值效率更高，也是初始化 `const` 成员的唯一方式。先了解有这个语法，用多了就自然了。

- [ ] **步骤 1：** 重写 `mainwindow.cpp` 的构造函数：

```cpp
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_worker(new SerialWorker(this))
{
    ui->setupUi(this);

    // 连接 SerialWorker 的信号到我们的槽
    connect(m_worker, &SerialWorker::frameReceived,
            this, &MainWindow::onFrameReceived);
    connect(m_worker, &SerialWorker::errorOccurred,
            this, &MainWindow::onSerialError);

    refreshPorts();
    updateUiConnected(false);
}

MainWindow::~MainWindow()
{
    delete ui;
}
```

- [ ] **步骤 2：** 实现辅助函数：

```cpp
void MainWindow::refreshPorts()
{
    ui->portComboBox->clear();
    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : ports) {
        ui->portComboBox->addItem(info.portName());
    }
}

void MainWindow::updateUiConnected(bool connected)
{
    ui->openButton->setEnabled(!connected);
    ui->closeButton->setEnabled(connected);
    ui->sendButton->setEnabled(connected);
    ui->portComboBox->setEnabled(!connected);
    ui->baudComboBox->setEnabled(!connected);

    statusBar()->showMessage(connected ? tr("已连接") : tr("未连接"));
}
```

- [ ] **步骤 3：** 实现按钮槽：

```cpp
void MainWindow::on_openButton_clicked()
{
    QString port = ui->portComboBox->currentText();
    int baud = ui->baudComboBox->currentText().toInt();

    if (m_worker->open(port, baud)) {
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
    if (!ok) {
        statusBar()->showMessage(tr("CMD 格式错误，请输入十六进制数字"));
        return;
    }

    // 解析 Data 输入框里的十六进制字节
    // 支持两种格式："00 00 03 E8" 或 "000003E8"
    QByteArray data;
    QString hexText = ui->dataLineEdit->text();
    hexText.remove(' ');
    hexText.remove('\t');

    if (hexText.size() % 2 != 0) {
        statusBar()->showMessage(tr("Data 格式错误：十六进制字符数必须为偶数"));
        return;
    }

    for (int i = 0; i < hexText.size(); i += 2) {
        const QString byteText = hexText.mid(i, 2);
        uint8_t byte = static_cast<uint8_t>(byteText.toUInt(&ok, 16));
        if (!ok) {
            statusBar()->showMessage(tr("Data 格式错误"));
            return;
        }
        data.append(static_cast<char>(byte));
    }

    m_worker->sendFrame(cmd, data);
}
```

- [ ] **步骤 4：** 实现接收显示槽：

```cpp
#include <QDateTime>

void MainWindow::onFrameReceived(const ParsedFrame &frame)
{
    const QString ts = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    QString line = QString("[%1] [CMD:0x%2] Data: %3")
        .arg(ts)
        .arg(frame.cmd, 2, 16, QChar('0'))
        .arg(QString(frame.data.toHex(' ')));
    ui->receiveTextEdit->append(line);
}

void MainWindow::onSerialError(const QString &message)
{
    const QString ts = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    ui->receiveTextEdit->append(QString("[%1] [错误] %2").arg(ts, message));
    statusBar()->showMessage(message);
}

void MainWindow::on_clearLogButton_clicked()
{
    ui->receiveTextEdit->clear();
}
```

- [ ] **步骤 5：** 编译运行，确认程序能正常启动，UI 控件都显示正确。

---

## Task 10：端到端验证

**无硬件时的验证方法：**

- [ ] **步骤 1：** 安装虚拟串口工具（如 com0com 或 VSPD），创建一对虚拟串口（如 COM10↔COM11）。

- [ ] **步骤 2：** 运行上位机，连接 COM10，115200 波特率。

- [ ] **步骤 3：** 用串口助手打开 COM11，发送一帧正确的二进制数据：
```
AA 55 81 0C [12字节float数据] [CRC]
```

- [ ] **步骤 4：** 确认接收区显示 `[CMD:0x81] Data: ...`。

- [ ] **步骤 5：** 在上位机输入 CMD=`01`，Data=`00 00 03 E8`，点发送，在 COM11 的串口助手里确认收到正确的二进制帧。

- [ ] **步骤 6：** 再用无空格格式验证一次：CMD=`01`，Data=`000003E8`，确认发送结果与步骤 5 完全一致。

---

## 下一阶段（范围之外）

- 实时波形绘图（QChart / QCustomPlot）
- PID 参数调节面板
- 数据记录到文件
