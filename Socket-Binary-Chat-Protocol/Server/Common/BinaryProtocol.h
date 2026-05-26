/**
 * @file BinaryProtocol.h
 * @brief 二进制协议定义和处理头文件
 * @details 定义了聊天室系统使用的二进制通信协议，包括消息类型、消息结构和相关操作函数
 */

#ifndef _BINARY_PROTOCOL_H
#define _BINARY_PROTOCOL_H

#include <stdint.h>   // 定义固定宽度整数类型
#include <stdlib.h>   // 标准库，提供内存分配等功能
#include <string.h>   // 字符串处理函数

/**
 * @def MSG_LEN
 * @brief 二进制消息的最大长度
 * @details 定义了单个二进制消息的总长度，包括消息头部和消息体
 */
#define MSG_LEN 1024

/**
 * @enum msg_type_t
 * @brief 消息类型枚举
 * @details 定义了聊天室系统中所有可能的消息类型
 */
typedef enum {
    MSG_TYPE_LOGIN = 'L',                    /**< 登录消息 */
    MSG_TYPE_SIGNIN = 'S',                   /**< 注册消息 */
    MSG_TYPE_ADD_FRIEND = 'A',               /**< 添加好友消息 */
    MSG_TYPE_DEL_FRIEND = 'D',               /**< 删除好友消息 */
    MSG_TYPE_GET_FRIEND_LIST = 'G',          /**< 获取好友列表消息 */
    MSG_TYPE_GET_GROUP_LIST = 'g',           /**< 获取群组列表消息 */
    MSG_TYPE_PRIVATE_CHAT = 'P',             /**< 私聊消息 */
    MSG_TYPE_GROUP_CHAT = 'p',               /**< 群聊消息 */
    MSG_TYPE_FILE_TRANSFER = 'F',            /**< 文件传输消息 */
    MSG_TYPE_LOGOUT = 'O',                   /**< 登出消息 */
    MSG_TYPE_FRIEND_APPLY = 'a',             /**< 好友申请消息 */
    MSG_TYPE_CREATE_GROUP = 'c',             /**< 创建群组消息 */
    MSG_TYPE_ADD_GROUP_MEMBER = 'M',         /**< 添加群成员消息 */
    MSG_TYPE_GET_GROUP_MEMBERS = 'm',        /**< 获取群成员消息 */
    MSG_TYPE_REMOVE_GROUP_MEMBER = 'd',      /**< 移除群成员消息 */
    MSG_TYPE_QUIT_GROUP = 'Q',               /**< 退出群组消息 */
    MSG_TYPE_UPDATE_GROUP_NAME = 'N',        /**< 更新群名称消息 */
    MSG_TYPE_GET_PRIVATE_HISTORY = 'E',      /**< 获取私聊历史消息 */
    MSG_TYPE_FRIEND_ONLINE_STATUS = 'I',     /**< 好友在线状态消息 */
    MSG_TYPE_JOIN_GROUP = 'J',               /**< 加入群组消息 */
    MSG_TYPE_DELETE_GROUP = 'D',             /**< 删除群组消息 */
    MSG_TYPE_RESPONSE = 'R',                 /**< 响应消息 */
    MSG_TYPE_GET_FRIEND_LIST_RESP = 'L',     /**< 获取好友列表响应消息 */
    MSG_TYPE_GET_GROUP_LIST_RESP = 'l'       /**< 获取群组列表响应消息 */
} msg_type_t;

/**
 * @def UINT8_SIZE
 * @brief uint8_t类型的大小（字节）
 */
#define UINT8_SIZE 1

/**
 * @def UINT16_SIZE
 * @brief uint16_t类型的大小（字节）
 */
#define UINT16_SIZE 2

/**
 * @def UINT32_SIZE
 * @brief uint32_t类型的大小（字节）
 */
#define UINT32_SIZE 4

/**
 * @def UINT64_SIZE
 * @brief uint64_t类型的大小（字节）
 */
#define UINT64_SIZE 8

/**
 * @def BOOL_SIZE
 * @brief 布尔类型的大小（字节）
 */
#define BOOL_SIZE 1

/**
 * @struct msg_header_t
 * @brief 二进制消息头部结构
 * @details 定义了二进制消息的头部信息，包括消息类型、消息体长度和校验和
 */
typedef struct {
    uint8_t type;          /**< 消息类型，对应msg_type_t枚举值 */
    uint32_t length;       /**< 消息体长度，不包括头部 */
    uint16_t checksum;     /**< 校验和，用于验证消息完整性 */
} msg_header_t;

/**
 * @struct binary_msg_t
 * @brief 二进制消息结构
 * @details 完整的二进制消息，包括头部和消息体
 */
typedef struct {
    msg_header_t header;                   /**< 消息头部 */
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];  /**< 消息体，大小为总长度减去头部长度 */
} binary_msg_t;

/**
 * @brief 计算数据的校验和
 * @param data 要计算校验和的数据指针
 * @param length 数据长度
 * @return uint16_t 计算得到的校验和
 * @details 采用简单的累加和校验算法
 */
uint16_t calculate_checksum(const uint8_t *data, size_t length);

/**
 * @brief 打包消息头部
 * @param header 消息头部指针
 * @param type 消息类型
 * @param body_length 消息体长度
 * @details 填充消息头部的各个字段，包括类型、长度和校验和
 */
void pack_header(msg_header_t *header, uint8_t type, uint32_t body_length);

/**
 * @brief 解包消息头部
 * @param header 消息头部指针，用于存储解包结果
 * @param data 包含消息头部的数据指针
 * @return int 成功返回1，失败返回0
 * @details 从数据中提取消息头部信息
 */
int unpack_header(msg_header_t *header, const uint8_t *data);

/**
 * @brief 打包uint32_t类型数据
 * @param buffer 目标缓冲区指针
 * @param value 要打包的值
 * @param offset 当前偏移量指针，函数会自动更新
 * @details 将uint32_t类型数据转换为网络字节序并写入缓冲区
 */
void pack_uint32(uint8_t *buffer, uint32_t value, size_t *offset);

/**
 * @brief 打包uint16_t类型数据
 * @param buffer 目标缓冲区指针
 * @param value 要打包的值
 * @param offset 当前偏移量指针，函数会自动更新
 * @details 将uint16_t类型数据转换为网络字节序并写入缓冲区
 */
void pack_uint16(uint8_t *buffer, uint16_t value, size_t *offset);

/**
 * @brief 打包uint8_t类型数据
 * @param buffer 目标缓冲区指针
 * @param value 要打包的值
 * @param offset 当前偏移量指针，函数会自动更新
 * @details 将uint8_t类型数据写入缓冲区
 */
void pack_uint8(uint8_t *buffer, uint8_t value, size_t *offset);

/**
 * @brief 解包uint32_t类型数据
 * @param buffer 源缓冲区指针
 * @param offset 当前偏移量指针，函数会自动更新
 * @return uint32_t 解包后的值
 * @details 从缓冲区中提取uint32_t类型数据并转换为主机字节序
 */
uint32_t unpack_uint32(const uint8_t *buffer, size_t *offset);

/**
 * @brief 解包uint16_t类型数据
 * @param buffer 源缓冲区指针
 * @param offset 当前偏移量指针，函数会自动更新
 * @return uint16_t 解包后的值
 * @details 从缓冲区中提取uint16_t类型数据并转换为主机字节序
 */
uint16_t unpack_uint16(const uint8_t *buffer, size_t *offset);

/**
 * @brief 解包uint8_t类型数据
 * @param buffer 源缓冲区指针
 * @param offset 当前偏移量指针，函数会自动更新
 * @return uint8_t 解包后的值
 * @details 从缓冲区中提取uint8_t类型数据
 */
uint8_t unpack_uint8(const uint8_t *buffer, size_t *offset);

/**
 * @brief 打包字符串字段
 * @param buffer 目标缓冲区指针
 * @param str 要打包的字符串
 * @param offset 当前偏移量指针，函数会自动更新
 * @details 先打包字符串长度，再打包字符串内容
 */
void pack_string(uint8_t *buffer, const char *str, size_t *offset);

/**
 * @brief 解包字符串字段
 * @param buffer 源缓冲区指针
 * @param offset 当前偏移量指针，函数会自动更新
 * @return char* 解包后的字符串，需要手动释放内存
 * @details 先读取字符串长度，再读取字符串内容
 */
char *unpack_string(const uint8_t *buffer, size_t *offset);

/**
 * @brief 打包布尔字段
 * @param buffer 目标缓冲区指针
 * @param value 要打包的布尔值
 * @param offset 当前偏移量指针，函数会自动更新
 * @details 将布尔值转换为1字节存储
 */
void pack_bool(uint8_t *buffer, int value, size_t *offset);

/**
 * @brief 解包布尔字段
 * @param buffer 源缓冲区指针
 * @param offset 当前偏移量指针，函数会自动更新
 * @return int 解包后的布尔值，非0表示真，0表示假
 * @details 从缓冲区中提取1字节布尔值
 */
int unpack_bool(const uint8_t *buffer, size_t *offset);

/**
 * @brief 生成完整的二进制消息
 * @param msg 二进制消息指针，用于存储生成的消息
 * @param type 消息类型
 * @param body 消息体指针
 * @param body_length 消息体长度
 * @details 构建完整的二进制消息，包括头部和消息体
 */
void build_binary_msg(binary_msg_t *msg, uint8_t type, const uint8_t *body, uint32_t body_length);

/**
 * @brief 解析二进制消息
 * @param raw_msg 原始消息指针
 * @param msg 二进制消息指针，用于存储解析结果
 * @return int 成功返回1，失败返回0
 * @details 解析原始消息数据，验证校验和并提取消息内容
 */
int parse_binary_msg(const uint8_t *raw_msg, binary_msg_t *msg);

#endif /* _BINARY_PROTOCOL_H */