#ifndef _BINARY_PROTOCOL_H
#define _BINARY_PROTOCOL_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MSG_LEN 1024

// 消息类型定义
typedef enum {
    MSG_TYPE_LOGIN = 'L',
    MSG_TYPE_SIGNIN = 'S',
    MSG_TYPE_ADD_FRIEND = 'A',
    MSG_TYPE_DEL_FRIEND = 'D',
    MSG_TYPE_GET_FRIEND_LIST = 'G',
    MSG_TYPE_GET_GROUP_LIST = 'g',
    MSG_TYPE_PRIVATE_CHAT = 'P',
    MSG_TYPE_GROUP_CHAT = 'p',
    MSG_TYPE_FILE_TRANSFER = 'F',
    MSG_TYPE_LOGOUT = 'O',
    MSG_TYPE_FRIEND_APPLY = 'a',
    MSG_TYPE_CREATE_GROUP = 'c',
    MSG_TYPE_ADD_GROUP_MEMBER = 'M',
    MSG_TYPE_GET_GROUP_MEMBERS = 'm',
    MSG_TYPE_REMOVE_GROUP_MEMBER = 'd',
    MSG_TYPE_QUIT_GROUP = 'Q',
    MSG_TYPE_UPDATE_GROUP_NAME = 'N',
    MSG_TYPE_GET_PRIVATE_HISTORY = 'E',
    MSG_TYPE_FRIEND_ONLINE_STATUS = 'I',
    MSG_TYPE_JOIN_GROUP = 'J',
    MSG_TYPE_DELETE_GROUP = 'D',
    MSG_TYPE_RESPONSE = 'R',
    MSG_TYPE_GET_FRIEND_LIST_RESP = 'L',
    MSG_TYPE_GET_GROUP_LIST_RESP = 'l'
} msg_type_t;

// 基础数据类型大小定义
#define UINT8_SIZE 1
#define UINT16_SIZE 2
#define UINT32_SIZE 4
#define UINT64_SIZE 8
#define BOOL_SIZE 1

// 二进制消息头部结构
typedef struct {
    uint8_t type;          // 消息类型
    uint32_t length;       // 消息体长度
    uint16_t checksum;     // 校验和
} msg_header_t;

// 二进制消息结构
typedef struct {
    msg_header_t header;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
} binary_msg_t;

// 校验和计算函数
uint16_t calculate_checksum(const uint8_t *data, size_t length);

// 打包消息头部
void pack_header(msg_header_t *header, uint8_t type, uint32_t body_length);

// 解包消息头部
int unpack_header(msg_header_t *header, const uint8_t *data);

// 打包整数字段
void pack_uint32(uint8_t *buffer, uint32_t value, size_t *offset);
void pack_uint16(uint8_t *buffer, uint16_t value, size_t *offset);
void pack_uint8(uint8_t *buffer, uint8_t value, size_t *offset);

// 解包整数字段
uint32_t unpack_uint32(const uint8_t *buffer, size_t *offset);
uint16_t unpack_uint16(const uint8_t *buffer, size_t *offset);
uint8_t unpack_uint8(const uint8_t *buffer, size_t *offset);

// 打包字符串字段（带长度前缀）
void pack_string(uint8_t *buffer, const char *str, size_t *offset);

// 解包字符串字段（带长度前缀）
char *unpack_string(const uint8_t *buffer, size_t *offset);

// 打包布尔字段
void pack_bool(uint8_t *buffer, int value, size_t *offset);

// 解包布尔字段
int unpack_bool(const uint8_t *buffer, size_t *offset);

// 生成完整的二进制消息
void build_binary_msg(binary_msg_t *msg, uint8_t type, const uint8_t *body, uint32_t body_length);

// 解析二进制消息
int parse_binary_msg(const uint8_t *raw_msg, binary_msg_t *msg);

#endif