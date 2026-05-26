/**
 * @file Group_Srv.h
 * @brief 群组服务头文件
 * @details 提供了群聊创建、群成员管理、群信息获取以及群聊解散等功能的声明
 * @author 未知
 * @date 未知
 */

#ifndef _GROUP_SRV_H
#define _GROUP_SRV_H
#include "./Friends_Srv.h"

/**
 * @struct group_t
 * @brief 群组信息结构体
 * @details 存储群组的详细信息，采用链表结构组织
 */
typedef struct group_t
{
    int gid;                /**< 群ID */
    char name[50];          /**< 群名称 */
    int owner;              /**< 群主用户ID */
    int num;                /**< 群成员数量 */
    struct group_t *next;   /**< 指向下一个群组节点的指针 */
} group_t;

/**
 * @struct group_member_t
 * @brief 群成员信息结构体
 * @details 存储群成员的详细信息，包括用户基本信息和在群中的权限，采用链表结构组织
 */
typedef struct group_member
{
    int gid;                /**< 群ID */
    friends_t user_info;    /**< 用户基本信息 */
    int permission;         /**< 群权限，0表示普通成员，1表示管理员，2表示群主 */
    struct group_member *next; /**< 指向下一个群成员节点的指针 */
} group_member_t;

/**
 * @brief 邀请好友加群
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 处理添加群成员请求，将用户添加到指定群组，并通知被邀请者
 */
int Group_Srv_AddMember(int client_fd, char *binary_data);

/**
 * @brief 创建群聊
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 处理创建群聊请求，验证群名称是否已存在，并创建新群组
 */
int Group_Srv_Create(int client_fd, char *binary_data);

/**
 * @brief 获取用户的群列表
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 获取指定用户加入的所有群组信息，并发送给客户端
 */
int Group_Srv_GetList(int client_fd, char *binary_data);

/**
 * @brief 发送群信息给指定用户
 * @param gid 群ID
 * @param uid 用户ID
 * @details 将指定群组的信息发送给特定用户
 */
void Group_Srv_SendInfo(int gid, int uid);

/**
 * @brief 获取群成员列表
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @details 获取指定群组的成员列表，并发送给客户端
 */
void Group_Srv_ShowMember(int client_fd, const char *binary_data);

/**
 * @brief 移除群成员
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @details 处理移除群成员请求，验证权限并执行移除操作
 */
void Group_Srv_RemoveMember(int client_fd, const char *binary_data);

/**
 * @brief 退出或解散群聊
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @details 处理退出群聊或解散群聊请求，根据do_type参数执行不同操作
 */
void Group_Srv_Quit(int client_fd, const char *binary_data);

/**
 * @brief 修改群聊名称
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @details 处理修改群名称请求，验证权限并执行修改操作
 */
void Group_Srv_UpdateName(int client_fd, const char *binary_data);

#endif
