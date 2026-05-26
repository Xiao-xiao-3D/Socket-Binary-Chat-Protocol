#include "BinaryProtocol.h"

// 计算校验和（简单的异或校验）
uint16_t calculate_checksum(const uint8_t *data, size_t length) {
    uint16_t checksum = 0;
    for (size_t i = 0; i < length; i++) {
        checksum ^= data[i];
    }
    return checksum;
}

// 打包消息头部
void pack_header(msg_header_t *header, uint8_t type, uint32_t body_length) {
    header->type = type;
    header->length = body_length;
    // 初始校验和设为0，后续会重新计算
    header->checksum = 0;
}

// 解包消息头部
int unpack_header(msg_header_t *header, const uint8_t *data) {
    header->type = data[0];
    header->length = *((uint32_t *)(data + 1));
    header->checksum = *((uint16_t *)(data + 5));
    return 0;
}

// 打包整数字段
void pack_uint32(uint8_t *buffer, uint32_t value, size_t *offset) {
    *((uint32_t *)(buffer + *offset)) = value;
    *offset += UINT32_SIZE;
}

void pack_uint16(uint8_t *buffer, uint16_t value, size_t *offset) {
    *((uint16_t *)(buffer + *offset)) = value;
    *offset += UINT16_SIZE;
}

void pack_uint8(uint8_t *buffer, uint8_t value, size_t *offset) {
    buffer[*offset] = value;
    *offset += UINT8_SIZE;
}

// 解包整数字段
uint32_t unpack_uint32(const uint8_t *buffer, size_t *offset) {
    uint32_t value = *((uint32_t *)(buffer + *offset));
    *offset += UINT32_SIZE;
    return value;
}

uint16_t unpack_uint16(const uint8_t *buffer, size_t *offset) {
    uint16_t value = *((uint16_t *)(buffer + *offset));
    *offset += UINT16_SIZE;
    return value;
}

uint8_t unpack_uint8(const uint8_t *buffer, size_t *offset) {
    uint8_t value = buffer[*offset];
    *offset += UINT8_SIZE;
    return value;
}

// 打包布尔字段
void pack_bool(uint8_t *buffer, int value, size_t *offset) {
    buffer[*offset] = (value) ? 1 : 0;
    *offset += BOOL_SIZE;
}

// 解包布尔字段
int unpack_bool(const uint8_t *buffer, size_t *offset) {
    int value = (buffer[*offset] != 0) ? 1 : 0;
    *offset += BOOL_SIZE;
    return value;
}

// 打包字符串字段（带长度前缀）
void pack_string(uint8_t *buffer, const char *str, size_t *offset) {
    if (str == NULL) {
        pack_uint16(buffer, 0, offset);
        return;
    }
    uint16_t length = strlen(str);
    pack_uint16(buffer, length, offset);
    memcpy(buffer + *offset, str, length);
    *offset += length;
}

// 解包字符串字段（带长度前缀）
char *unpack_string(const uint8_t *buffer, size_t *offset) {
    uint16_t length = unpack_uint16(buffer, offset);
    if (length == 0) {
        return NULL;
    }
    
    char *str = (char *)malloc(length + 1);
    if (str == NULL) {
        return NULL;
    }
    
    memcpy(str, buffer + *offset, length);
    str[length] = '\0';
    *offset += length;
    
    return str;
}

// 生成完整的二进制消息
void build_binary_msg(binary_msg_t *msg, uint8_t type, const uint8_t *body, uint32_t body_length) {
    // 打包消息头部
    pack_header(&msg->header, type, body_length);
    
    // 复制消息体
    if (body != NULL && body_length > 0) {
        memcpy(msg->body, body, body_length);
    }
    
    // 计算校验和（只包含消息体）
    msg->header.checksum = calculate_checksum(msg->body, body_length);
}

// 解析二进制消息
int parse_binary_msg(const uint8_t *raw_msg, binary_msg_t *msg) {
    // 复制原始消息到二进制消息结构
    memcpy(msg, raw_msg, MSG_LEN);
    
    // 验证校验和
    uint16_t calculated_checksum = calculate_checksum(msg->body, msg->header.length);
    
    if (msg->header.checksum != calculated_checksum) {
        // 校验和错误
        return -1;
    }
    
    return 0;
}