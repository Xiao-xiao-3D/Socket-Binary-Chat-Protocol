/**
 * @file Account_Srv.h
 * @brief 账户服务头文件
 * @details 提供了用户登录、注册、注销以及在线状态管理等功能
 * @author 未知
 * @date 未知
 */

#ifndef _ACCOUNT_SER_H
#define _ACCOUNT_SER_H

#include "./Friends_Srv.h"   // 包含好友服务头文件

/**
 * @struct online_t
 * @brief 在线用户结构体
 * @details 存储在线用户的用户ID和对应的socket描述符，采用带头结点的单链表结构
 */
typedef struct online
{
	int uid;              /**< 用户ID */
	int sock_fd;          /**< 对应的socket描述符 */
	struct online *next;  /**< 指向下一个在线用户节点的指针 */
} online_t;

/**
 * @brief 改变用户登录状态
 * @param uid 用户ID，当is_online为0时可以取任意值
 * @param is_online 在线状态，1表示上线，0表示下线
 * @param sock_fd 用户对应的socket描述符
 * @return int 上线成功返回1，失败返回0；下线成功返回用户ID，失败返回0
 * @details 从在线链表和数据库两方面改变用户的在线状态
 */
int Account_Srv_ChIsOnline(int uid, int is_online, int sock_fd);

/**
 * @brief 向用户的所有好友发送上下线提示
 * @param uid 用户ID
 * @param is_online 在线状态，1表示上线，0表示下线
 * @return int 成功返回1，失败返回0
 * @details 通知指定用户的所有在线好友，该用户的上下线状态
 */
int Account_Srv_SendIsOnline(int uid, int is_online);

/**
 * @brief 处理用户注销登录
 * @param sock_fd 用户对应的socket描述符
 * @param msg_data 注销消息数据
 * @return int 成功返回1，失败返回0
 * @details 处理用户的注销请求，更新在线状态
 */
int Account_Srv_Out(int sock_fd, char *msg_data);

/**
 * @brief 处理用户注册
 * @param sock_fd 用户对应的socket描述符
 * @param msg_data 注册消息数据
 * @return int 成功返回1，失败返回0
 * @details 处理新用户注册请求，将用户信息保存到数据库
 */
int Account_Srv_SignIn(int sock_fd, char *msg_data);

/**
 * @brief 处理用户登录
 * @param sock_fd 用户对应的socket描述符
 * @param msg_data 登录消息数据
 * @return int 成功返回1，失败返回0
 * @details 处理用户登录请求，验证用户名和密码，并更新在线状态
 */
int Account_Srv_Login(int sock_fd, char *msg_data);

#endif /* _ACCOUNT_SER_H */
