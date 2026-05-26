/**
 * @file BinaryProtocol.c
 * @brief 二进制协议处理实现文件
 * @details 实现了聊天室系统使用的二进制通信协议的各种操作函数
 */

#include "BinaryProtocol.h"   // 包含二进制协议头文件

/**
 * @brief 计算数据的校验和
 * @param data 要计算校验和的数据指针
 * @param length 数据长度
 * @return uint16_t 计算得到的校验和
 * @details 采用简单的异或校验算法，将所有字节异或后返回结果，能检测奇数个位错误，但不能检测偶数个位错误，不能检测字节顺序交换错误
 */
uint16_t calculate_checksum(const uint8_t *data, size_t length) {
    uint16_t checksum = 0;  
    for (size_t i = 0; i < length; i++) {
        checksum ^= data[i];  
    }
    return checksum; 
}

/**
 * @brief 打包消息头部
 * @param header 消息头部指针
 * @param type 消息类型
 * @param body_length 消息体长度
 * @details 填充消息头部的各个字段，包括类型、长度和初始校验和
 */
void pack_header(msg_header_t *header, uint8_t type, uint32_t body_length) {
    header->type = type;           
    header->length = body_length;  
    header->checksum = 0;
}

/**
 * @brief 解包消息头部
 * @param header 消息头部指针，用于存储解包结果
 * @param data 包含消息头部的数据指针
 * @return int 成功返回0
 * @details 从原始数据中提取消息头部的各个字段
 */
int unpack_header(msg_header_t *header, const uint8_t *data) {
    header->type = data[0];                          // 第1字节为消息类型
    header->length = *((uint32_t *)(data + 1));      // 第2-5字节为消息体长度
    header->checksum = *((uint16_t *)(data + 5));    // 第6-7字节为校验和
    return 0; 
}

/**
 * @brief 打包uint32_t类型数据
 * @param buffer 目标缓冲区指针
 * @param value 要打包的值
 * @param offset 当前偏移量指针，函数会自动更新
 * @details 将uint32_t类型数据写入缓冲区，并更新偏移量
 */
void pack_uint32(uint8_t *buffer, uint32_t value, size_t *offset) {
    *((uint32_t *)(buffer + *offset)) = value;  // 将值写入缓冲区
    *offset += UINT32_SIZE;                     // 更新偏移量
}

/**
 * @brief 打包uint16_t类型数据
 * @param buffer 目标缓冲区指针
 * @param value 要打包的值
 * @param offset 当前偏移量指针，函数会自动更新
 * @details 将uint16_t类型数据写入缓冲区，并更新偏移量
 */
void pack_uint16(uint8_t *buffer, uint16_t value, size_t *offset) {
    *((uint16_t *)(buffer + *offset)) = value;  // 将值写入缓冲区
    *offset += UINT16_SIZE;                     // 更新偏移量
}

/**
 * @brief 打包uint8_t类型数据
 * @param buffer 目标缓冲区指针
 * @param value 要打包的值
 * @param offset 当前偏移量指针，函数会自动更新
 * @details 将uint8_t类型数据写入缓冲区，并更新偏移量
 */
void pack_uint8(uint8_t *buffer, uint8_t value, size_t *offset) {
    buffer[*offset] = value;  // 将值写入缓冲区
    *offset += UINT8_SIZE;    // 更新偏移量
}

/**
 * @brief 解包uint32_t类型数据
 * @param buffer 源缓冲区指针
 * @param offset 当前偏移量指针，函数会自动更新
 * @return uint32_t 解包后的值
 * @details 从缓冲区中提取uint32_t类型数据，并更新偏移量
 */
uint32_t unpack_uint32(const uint8_t *buffer, size_t *offset) {
    uint32_t value = *((uint32_t *)(buffer + *offset));  // 提取值
    *offset += UINT32_SIZE;                              // 更新偏移量
    return value;  // 返回解包后的值
}

/**
 * @brief 解包uint16_t类型数据
 * @param buffer 源缓冲区指针
 * @param offset 当前偏移量指针，函数会自动更新
 * @return uint16_t 解包后的值
 * @details 从缓冲区中提取uint16_t类型数据，并更新偏移量
 */
uint16_t unpack_uint16(const uint8_t *buffer, size_t *offset) {
    uint16_t value = *((uint16_t *)(buffer + *offset));  // 提取值
    *offset += UINT16_SIZE;                              // 更新偏移量
    return value;  // 返回解包后的值
}

/**
 * @brief 解包uint8_t类型数据
 * @param buffer 源缓冲区指针
 * @param offset 当前偏移量指针，函数会自动更新
 * @return uint8_t 解包后的值
 * @details 从缓冲区中提取uint8_t类型数据，并更新偏移量
 */
uint8_t unpack_uint8(const uint8_t *buffer, size_t *offset) {
    uint8_t value = buffer[*offset];  // 提取值
    *offset += UINT8_SIZE;            // 更新偏移量
    return value;  // 返回解包后的值
}

/**
 * @brief 打包布尔字段
 * @param buffer 目标缓冲区指针
 * @param value 要打包的布尔值
 * @param offset 当前偏移量指针，函数会自动更新
 * @details 将布尔值转换为1字节存储，真为1，假为0
 */
void pack_bool(uint8_t *buffer, int value, size_t *offset) {
    buffer[*offset] = (value) ? 1 : 0;  // 真为1，假为0
    *offset += BOOL_SIZE;               // 更新偏移量
}

/**
 * @brief 解包布尔字段
 * @param buffer 源缓冲区指针
 * @param offset 当前偏移量指针，函数会自动更新
 * @return int 解包后的布尔值，非0表示真，0表示假
 * @details 从缓冲区中提取1字节布尔值
 */
int unpack_bool(const uint8_t *buffer, size_t *offset) {
    int value = (buffer[*offset] != 0) ? 1 : 0;  // 非0为真，0为假
    *offset += BOOL_SIZE;                        // 更新偏移量
    return value;  // 返回解包后的值
}

/**
 * @brief 打包字符串字段
 * @param buffer 目标缓冲区指针
 * @param str 要打包的字符串
 * @param offset 当前偏移量指针，函数会自动更新
 * @details 先打包字符串长度（uint16_t），再打包字符串内容
 */
void pack_string(uint8_t *buffer, const char *str, size_t *offset) {
    if (str == NULL) {  // 如果字符串为NULL，打包长度为0
        pack_uint16(buffer, 0, offset);
        return;
    }
    uint16_t length = strlen(str);  // 获取字符串长度
    pack_uint16(buffer, length, offset);  // 打包长度
    memcpy(buffer + *offset, str, length);  // 打包字符串内容
    *offset += length;  // 更新偏移量
}

/**
 * @brief 解包字符串字段
 * @param buffer 源缓冲区指针
 * @param offset 当前偏移量指针，函数会自动更新
 * @return char* 解包后的字符串，需要手动释放内存
 * @details 先读取字符串长度，再读取字符串内容，返回动态分配的字符串
 */
char *unpack_string(const uint8_t *buffer, size_t *offset) {
    uint16_t length = unpack_uint16(buffer, offset);  // 读取字符串长度
    if (length == 0) {  // 如果长度为0，返回NULL
        return NULL;
    }
    
    char *str = (char *)malloc(length + 1);  // 分配内存，包括结束符
    if (str == NULL) {  // 内存分配失败
        return NULL;
    }
    
    memcpy(str, buffer + *offset, length);  // 复制字符串内容
    str[length] = '\0';  // 添加结束符
    *offset += length;  // 更新偏移量
    
    return str;  // 返回解包后的字符串
}

/**
 * @brief 生成完整的二进制消息
 * @param msg 二进制消息指针，用于存储生成的消息
 * @param type 消息类型
 * @param body 消息体指针
 * @param body_length 消息体长度
 * @details 构建完整的二进制消息，包括头部和消息体，并计算校验和
 */
void build_binary_msg(binary_msg_t *msg, uint8_t type, const uint8_t *body, uint32_t body_length) {
    // 打包消息头部
    pack_header(&msg->header, type, body_length);
    
    // 复制消息体到消息结构中
    if (body != NULL && body_length > 0) {
        memcpy(msg->body, body, body_length);
    }
    
    // 计算校验和（只包含消息体）
    msg->header.checksum = calculate_checksum(msg->body, body_length);
}

/**
 * @brief 解析二进制消息
 * @param raw_msg 原始消息指针
 * @param msg 二进制消息指针，用于存储解析结果
 * @return int 成功返回0，校验和错误返回-1
 * @details 解析原始消息数据，验证校验和并提取消息内容
 */
int parse_binary_msg(const uint8_t *raw_msg, binary_msg_t *msg) {
    // 复制原始消息到二进制消息结构
    memcpy(msg, raw_msg, MSG_LEN);
    
    // 验证校验和
    uint16_t calculated_checksum = calculate_checksum(msg->body, msg->header.length);
    
    if (msg->header.checksum != calculated_checksum) {
        // 校验和错误，消息可能损坏
        return -1;
    }
    
    return 0;  // 解析成功
}