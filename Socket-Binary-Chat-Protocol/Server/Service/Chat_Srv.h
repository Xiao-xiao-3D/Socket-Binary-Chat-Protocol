/**
 * @file Chat_Srv.h
 * @brief 聊天服务头文件
 * @details 提供了私聊、群聊、文件传输以及离线消息处理等功能的声明
 * @author 未知
 * @date 未知
 */

#ifndef _CHAT_SRV_H
#define _CHAT_SRV_H

/**
 * @brief 处理文件传输请求
 * @param msg_data 二进制文件数据
 * @details 转发文件数据给目标用户
 */
void Chat_Srv_File(const char *msg_data);

/**
 * @brief 获取指定用户的socket描述符
 * @param fuid 目标用户ID
 * @return int 成功返回用户的socket描述符，失败返回-1
 * @details 遍历在线用户列表，查找指定用户的socket描述符
 */
int Chat_Srv_GetFriendSock(int fuid);

/**
 * @brief 处理私聊消息
 * @param sock_fd 发送者的socket描述符
 * @param msg_data 二进制私聊消息数据
 * @return int 成功返回1，接收者不在线返回2，发送失败返回0
 * @details 转发私聊消息给接收者，并将消息存储到数据库
 */
int Chat_Srv_Private(int sock_fd ,const char *msg_data);

/**
 * @brief 处理群聊消息
 * @param sock_fd 发送者的socket描述符
 * @param msg_data 二进制群聊消息数据
 * @return int 成功返回1
 * @details 转发群聊消息给所有在线群成员，并将消息存储到数据库
 */
int Chat_Srv_Group(int sock_fd ,const char *msg_data);

/**
 * @brief 发送离线私聊消息
 * @param uid 用户ID
 * @details 当用户上线时，发送该用户的所有离线私聊消息
 */
void Chat_Srv_SendOfflienPrivateMsg(int uid);

/**
 * @brief 发送私聊历史记录
 * @param sock_fd 用户的socket描述符
 * @param msg_data 二进制请求数据
 * @details 根据用户请求，发送指定好友的私聊历史记录
 */
void Chat_Srv_SendPrivateRes(int sock_fd ,const char *msg_data);

#endif
