/**
 * @file Chat_Persist.h
 * @brief 聊天消息持久化操作头文件
 * @details 提供了聊天消息的数据库操作，包括私聊消息、群聊消息的存储和查询功能
 * @author 未知
 * @date 未知
 */

#ifndef _CHAT_PERSIST_H
#define _CHAT_PERSIST_H
#include <mysql/mysql.h>   // MySQL C API头文件

/**
 * @brief 存储私聊消息到数据库
 * @param from_uid 发送者用户ID
 * @param to_uid 接收者用户ID
 * @param msg 消息内容
 * @param is_offline 是否为离线消息，1表示离线，0表示在线
 * @return int 成功返回1，失败返回0
 * @details 将私聊消息插入到数据库中，记录发送者、接收者、消息内容和发送状态
 */
int Chat_Perst_Private(int from_uid ,int to_uid ,const char *msg ,int is_offline);

/**
 * @brief 存储群聊消息到数据库
 * @param uid 发送者用户ID
 * @param gid 群组ID
 * @param msg 消息内容
 * @param offlist 离线成员列表，格式为逗号分隔的用户ID字符串
 * @return int 成功返回1，失败返回0
 * @details 将群聊消息插入到数据库中，记录发送者、群组ID、消息内容和离线成员列表
 */
int Chat_Perst_Group(int uid ,int gid ,const char *msg ,const char *offlist);

/**
 * @brief 获取用户的离线私聊消息
 * @param uid 用户ID
 * @return MYSQL_RES* 成功返回查询结果集指针，失败返回NULL
 * @details 查询数据库中指定用户的所有离线私聊消息
 */
MYSQL_RES* Chat_Perst_GetOfflinePrivateMsg(int uid);

/**
 * @brief 获取两个用户之间的私聊记录
 * @param uid 第一个用户ID
 * @param fuid 第二个用户ID
 * @return MYSQL_RES* 成功返回查询结果集指针，失败返回NULL
 * @details 查询数据库中两个用户之间的历史私聊记录
 */
MYSQL_RES *Chat_Perst_GetPrivateRec(int uid ,int fuid);

#endif /* _CHAT_PERSIST_H */
