/**
 * @file Connect.h
 * @brief 连接管理头文件
 * @details 提供了socket连接的创建和管理功能，以及消息结构体的定义
 * @author 未知
 * @date 未知
 */

#ifndef _CONNECT_H
#define _CONNECT_H

#include <string.h>     // 字符串处理函数
#include <stdlib.h>     // 标准库，提供内存分配等功能
#include <sys/socket.h> // socket编程头文件
#include <sys/types.h>  // 系统数据类型定义
#include <netinet/in.h> // 网络协议相关定义

/**
 * @struct msg_t
 * @brief socket消息结构体
 * @details 定义了socket通信中使用的消息格式
 */
typedef struct {
    char type;          /**< 消息类型
                         * - L: 登录消息
                         * - S: 注册消息
                         * - C: 聊天消息
                         * - F: 文件传输消息
                         */
    char msg[1023];     /**< 消息内容，最大长度为1023字节 */
} msg_t;

/**
 * @brief 创建并保持socket连接
 * @param port 服务器监听端口
 * @return void
 * @details 初始化socket，绑定端口，监听连接请求，并处理客户端连接
 */
void Connect(int port);

/**
 * @brief 处理二进制消息
 * @details 此函数声明已被注释，可能是未完成的功能
 */
//int process_binary_msg();

#endif /* _CONNECT_H */
