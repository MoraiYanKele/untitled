#pragma once

#include <QByteArray>
#include <cstdint>

// 帧头常量
constexpr uint8_t FRAME_HEADER1 = 0xAA;  // 固定帧头1
constexpr uint8_t FRAME_HEADER2 = 0x55;  // 固定帧头2   

// 命令字节定义
constexpr uint8_t CMD_SET_RPM     = 0x01; // 设置目标转速
constexpr uint8_t CMD_SET_TORQUE  = 0x02; // 设置目标扭矩
constexpr uint8_t CMD_ENABLE      = 0x03; // 使能/禁用电机
constexpr uint8_t CMD_READ_PARAM  = 0x10; // 读取参数
constexpr uint8_t CMD_WRITE_PARAM = 0x11; // 写入参数
constexpr uint8_t CMD_STATUS      = 0x81; // 状态上报（设备 -> 上位机）
constexpr uint8_t CMD_PARAM_REPLY = 0x82; // 参数读取应答（设备 -> 上位机）
constexpr uint8_t CMD_FAULT       = 0xFF; // 故障报告

struct ParsedFrame
{
    uint8_t cmd;
    QByteArray data;
    bool valid; // 是否成功解析
};


// CRC8校验函数，输入数据，返回CRC8校验值
uint8_t crc8(const QByteArray &data);

// 构建函数，输入命令字和数据，返回完整帧数据
QByteArray buildFrame(uint8_t cmd, const QByteArray &data); 

// 解析函数，返回ParsedFrame结构体，包含命令字、数据和有效性标志
ParsedFrame parseFrame(const QByteArray &buffer, int *bytesConsumed = nullptr); 