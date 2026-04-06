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


/**
 * @brief 计算 CRC8 校验值（多项式 0x07）
 * @param data 待校验的字节数据
 * @return 校验结果，1 字节
 */
uint8_t crc8(const QByteArray &data);

/**
 * @brief 将命令和数据打包成二进制帧
 *
 * 帧格式：[0xAA][0x55][CMD][LEN][DATA...][CRC8]
 * CRC8 计算范围：CMD + LEN + DATA
 *
 * @param cmd  命令字节，见 CMD_* 常量
 * @param data 数据区内容，长度不超过 255 字节
 * @return 完整的可发送帧
 */
QByteArray buildFrame(uint8_t cmd, const QByteArray &data);

/**
 * @brief 从字节缓冲区中解析一帧数据
 *
 * 在缓冲区中搜索帧头 0xAA 0x55，找到后验证 CRC 并提取字段。
 * 若缓冲区中数据不足一帧，返回 valid=false 且 bytesConsumed=0。
 *
 * @param buffer        待解析的字节缓冲区
 * @param bytesConsumed 输出参数，返回本次解析消耗的字节数；
 *                      为 nullptr 时忽略。
 * @return 解析结果，通过 ParsedFrame::valid 判断是否成功
 */
ParsedFrame parseFrame(const QByteArray &buffer, int *bytesConsumed = nullptr); 