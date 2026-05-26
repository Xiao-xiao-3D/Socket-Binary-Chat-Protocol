/**
 * @file Friends_Srv.h
 * @brief 好友服务头文件
 * @details 提供了好友列表、好友添加、好友申请处理以及好友删除等功能的声明
 * @author 未知
 * @date 未知
 */

#ifndef _FRIENDS_SRV_H
#define _FRIENDS_SRV_H

#include "./Connect.h"

/**
 * @struct friends_t
 * @brief 好友信息结构体
 * @details 存储好友的详细信息，采用链表结构组织
 */
typedef struct friends
{
    int uid;             /**< 好友ID */
    char name[30];       /**< 好友用户名 */
    int sex;             /**< 好友性别，1表示男，0表示女 */
    int is_vip;          /**< 是否是会员，1表示是，0表示否 */
    int is_online;       /**< 是否在线，1表示在线，0表示离线 */
    int is_follow;       /**< 是否为特别关心，1表示是，0表示否 */
    int state;           /**< 好友状态，0表示请求中，1表示已成为好友 */
    struct friends *next;/**< 指向下一个好友节点的指针 */
} friends_t;

/**
 * @brief 获取好友列表
 * @param sock_fd 用户的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 获取指定用户的好友列表，并将好友信息发送给客户端
 */
int Friends_Srv_GetList(int sock_fd, const char *binary_data);

/**
 * @brief 添加好友
 * @param sock_fd 用户的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 处理用户的添加好友请求，验证用户名，并通知对方
 */
int Friends_Srv_Add(int sock_fd, const char *binary_data);

/**
 * @brief 发送好友请求或同意通知
 * @param uid 发起请求的用户ID
 * @param fuid 接收请求的用户ID
 * @param type 通知类型，'A'表示好友请求，'a'表示同意好友请求
 * @return int 成功返回1
 * @details 根据类型发送不同的好友通知
 */
int Friends_Srv_SendAdd(int uid, int fuid, char *type);

/**
 * @brief 删除好友
 * @param sock_fd 用户的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 处理用户的删除好友请求
 */
int Friends_Srv_Del(int sock_fd, const char *binary_data);

/**
 * @brief 发送删除好友通知
 * @param uid 发起删除的用户ID
 * @param fuid 被删除的用户ID
 * @param type 通知类型
 * @return int 成功返回1
 * @details 向被删除者发送好友删除通知
 */
int Friends_Srv_SendDel(int uid, int fuid, char *type);

/**
 * @brief 处理好友申请
 * @param sock_fd 用户的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 处理用户的好友申请同意或拒绝请求
 */
int Friends_Srv_Apply(int sock_fd, const char *binary_data);

#endif
