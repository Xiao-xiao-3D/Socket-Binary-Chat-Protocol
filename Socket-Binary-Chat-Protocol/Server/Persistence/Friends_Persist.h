/**
 * @file Friends_Persist.h
 * @brief 好友关系持久化操作头文件
 * @details 提供了好友关系的数据库操作，包括添加好友、删除好友、处理好友请求等功能
 * @author 未知
 * @date 未知
 */

#ifndef _FRIENDS_PERSIST_H
#define _FRIENDS_PERSIST_H

#include "../Service/Friends_Srv.h"   // 包含好友服务头文件
#include <mysql/mysql.h>   // MySQL C API头文件

/**
 * @brief 添加好友信息到数据库
 * @param uid 用户ID
 * @param fuid 好友用户ID
 * @return int 成功返回1，失败返回0
 * @details 将好友关系插入到数据库中
 */
int Friends_Perst_Add(int uid, int fuid);

/**
 * @brief 删除好友关系
 * @param uid 用户ID
 * @param fuid 好友用户ID
 * @return int 成功返回1，失败返回0
 * @details 从数据库中删除好友关系
 */
int Friends_Perst_Del(int uid, int fuid);

/**
 * @brief 处理好友请求
 * @param uid 请求发起者用户ID
 * @param fuid 请求接收者用户ID
 * @param is_argee 是否同意请求，1表示同意，0表示拒绝
 * @return int 成功返回1，失败返回0
 * @details 更新数据库中好友请求的状态
 */
int Friends_Perst_Apply(int uid, int fuid, int is_argee);

/**
 * @brief 获取用户的好友列表
 * @param FriendsList 好友列表结构体指针
 * @param uid 用户ID
 * @return int 成功返回好友数量，失败返回0
 * @details 从数据库中查询用户的所有好友信息，并填充到好友列表结构体中
 */
int Friends_Perst_GetList(friends_t *FriendsList, int uid);

/**
 * @brief 填充好友结构体中的详细信息
 * @param Node 好友结构体指针
 * @return int 成功返回1，失败返回0
 * @details 根据好友结构体中的基本信息，从数据库中查询并填充详细信息
 */
int Friends_Perst_GetFriendInfo(friends_t *Node);

#endif /* _FRIENDS_PERSIST_H */
