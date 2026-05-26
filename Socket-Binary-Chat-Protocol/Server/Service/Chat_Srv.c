/**
 * @file Chat_Srv.c
 * @brief 聊天服务实现文件
 * @details 实现了私聊、群聊、文件传输以及离线消息处理等功能
 */

#include <stdio.h>
#include <string.h>
#include <mysql/mysql.h>
#include "./Account_Srv.h"
#include "./Connect.h"
#include "./Chat_Srv.h"
#include "./Group_Srv.h"
#include "../Persistence/Account_Persist.h"
#include "../Persistence/Chat_Persist.h"
#include "../Persistence/Group_Persist.h"
#include "../Common/Common.h"
#include "../Common/List.h"
#include "../Common/BinaryProtocol.h"

#define MSG_LEN 1024  /**< 消息长度常量 */

/**
 * @brief 在线用户列表，外部声明
 * @details 存储所有在线用户的信息，使用链表结构
 */
extern online_t *OnlineList;

/**
 * @brief 处理文件传输请求
 * @param binary_data 二进制文件数据
 * @details 转发文件数据给目标用户
 */
void Chat_Srv_File(const char *binary_data)
{
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)binary_data, &msg);
    
    size_t offset = 0;
    // 跳过from_uid
    unpack_uint32(msg.body, &offset);
    // 获取目标用户id
    int fuid = unpack_uint32(msg.body, &offset);
    
    int f_sock_fd = -1;                // 目标用户的socket描述符
    online_t *o;                       // 遍历在线列表的指针
    
    // 遍历在线列表，查找目标用户
    List_ForEach(OnlineList, o)
    {
        if (o->uid == fuid)
        {
            f_sock_fd = o->sock_fd;
            break;
        }
    }
    
    // 目标用户不在线，直接返回
    if (f_sock_fd == -1)
        return;
    
    // 发送文件数据给目标用户
    if (send(f_sock_fd, binary_data, MSG_LEN, 0) <= 0)
    {
        perror("send");
        return;
    }
    
    return;
}

/**
 * @brief 获取指定用户的socket描述符
 * @param fuid 目标用户ID
 * @return int 成功返回用户的socket描述符，失败返回-1
 * @details 遍历在线用户列表，查找指定用户的socket描述符
 */
int Chat_Srv_GetFriendSock(int fuid)
{
    online_t *curPos;                  // 遍历在线列表的指针
    int to_sock = -1;                  // 目标用户的socket描述符
    
    // 在线列表为空，直接返回
    if (OnlineList == NULL)
    {
        return to_sock;
    }
    
    // 遍历在线列表，查找目标用户
    List_ForEach(OnlineList, curPos)
    {
        if (curPos->uid == fuid)
        {
            to_sock = curPos->sock_fd;
            break; // 找到匹配的uid后立即返回，避免不必要的遍历
        }
    }
    
    return to_sock;
}

/**
 * @brief 处理私聊消息
 * @param sock_fd 发送者的socket描述符
 * @param binary_data 二进制私聊消息数据
 * @return int 成功返回1，接收者不在线返回2，发送失败返回0
 * @details 转发私聊消息给接收者，并将消息存储到数据库
 */
int Chat_Srv_Private(int sock_fd, const char *binary_data)
{
    // 解析客户端发送的消息
    binary_msg_t client_msg;
    parse_binary_msg((uint8_t *)binary_data, &client_msg);
    
    size_t offset = 0;
    // 获取发送者和接收者ID
    int from_uid = unpack_uint32(client_msg.body, &offset);
    int to_uid = unpack_uint32(client_msg.body, &offset);
    char *msg_str = unpack_string(client_msg.body, &offset);
    
    // 获取当前时间
    user_date_t Srvdate = DateNow();
    user_time_t Srvtime = TimeNow();
    char Srvdatetime[25];              // 格式化的日期时间字符串
    sprintf(Srvdatetime, "%04d-%02d-%02d %02d:%02d:%02d",
            Srvdate.year, Srvdate.month, Srvdate.day,
            Srvtime.hour, Srvtime.minute, Srvtime.second);
    
    // 构建转发给接收者的消息
    binary_msg_t forward_msg;
    uint8_t forward_body[MSG_LEN - sizeof(msg_header_t)];
    size_t forward_offset = 0;
    
    // 打包转发消息体：from_uid, msg, time
    pack_uint32(forward_body, from_uid, &forward_offset);
    pack_string(forward_body, msg_str, &forward_offset);
    pack_string(forward_body, Srvdatetime, &forward_offset);
    
    // 构建完整转发消息
    build_binary_msg(&forward_msg, MSG_TYPE_PRIVATE_CHAT, forward_body, forward_offset);
    
    // 构建存储到数据库的消息（与转发消息格式一致）
    binary_msg_t db_msg;
    memcpy(&db_msg, &forward_msg, sizeof(binary_msg_t));
    
    // 获取接收者的socket描述符
    int to_sock = Chat_Srv_GetFriendSock(to_uid);
    
    // 存储消息到数据库，is_offline表示接收者是否离线
    Chat_Perst_Private(from_uid, to_uid, (const char *)&db_msg, (to_sock == -1));
    
    // 释放内存
    free(msg_str);
    
    // 接收者不在线，返回2
    if (to_sock == -1)
        return 2;
    
    // 发送消息给接收者
    if (send(to_sock, &forward_msg, MSG_LEN, 0) <= 0)
    {
        perror("send:");
        return 0;
    }
    
    return 1;  // 成功返回1
}

/**
 * @brief 处理群聊消息
 * @param sock_fd 发送者的socket描述符
 * @param binary_data 二进制群聊消息数据
 * @return int 成功返回1
 * @details 转发群聊消息给所有在线群成员，并将消息存储到数据库
 */
int Chat_Srv_Group(int sock_fd, const char *binary_data)
{
    // 解析客户端发送的消息
    binary_msg_t client_msg;
    parse_binary_msg((uint8_t *)binary_data, &client_msg);
    
    size_t offset = 0;
    // 获取发送者和群组ID
    int from_uid = unpack_uint32(client_msg.body, &offset);
    int to_gid = unpack_uint32(client_msg.body, &offset);
    char *msg_str = unpack_string(client_msg.body, &offset);
    
    // 获取当前时间
    user_date_t Srvdate = DateNow();
    user_time_t Srvtime = TimeNow();
    char Srvdatetime[25];              // 格式化的日期时间字符串
    sprintf(Srvdatetime, "%04d-%02d-%02d %02d:%02d:%02d",
            Srvdate.year, Srvdate.month, Srvdate.day,
            Srvtime.hour, Srvtime.minute, Srvtime.second);
    
    // 获取发送者用户名
    char *from_name = Account_Perst_GetUserNameFromUid(from_uid);
    
    // 构建转发给群成员的消息
    binary_msg_t forward_msg;
    uint8_t forward_body[MSG_LEN - sizeof(msg_header_t)];
    size_t forward_offset = 0;
    
    // 打包转发消息体：from_uid, gid, msg, time, name
    pack_uint32(forward_body, from_uid, &forward_offset);
    pack_uint32(forward_body, to_gid, &forward_offset);
    pack_string(forward_body, msg_str, &forward_offset);
    pack_string(forward_body, Srvdatetime, &forward_offset);
    pack_string(forward_body, from_name, &forward_offset);
    
    // 构建完整转发消息
    build_binary_msg(&forward_msg, MSG_TYPE_GROUP_CHAT, forward_body, forward_offset);
    
    // 构建存储到数据库的消息（与转发消息格式一致）
    binary_msg_t db_msg;
    memcpy(&db_msg, &forward_msg, sizeof(binary_msg_t));
    
    int to_sock;                       // 群成员的socket描述符
    char offlist[100] = ",", str[4];   // 离线群成员列表，格式为",uid1,uid2,"
    group_member_t *GroupMember, *g;   // 群成员列表和遍历指针
    
    // 初始化群成员列表
    List_Init(GroupMember, group_member_t);
    // 获取群成员列表
    Group_Perst_GetGroupMember(GroupMember, to_gid);
    
    // 遍历群成员列表
    List_ForEach(GroupMember, g)
    {
        if (g->user_info.uid == from_uid)
            continue;  // 跳过发送者自己
        
        // 获取群成员的socket描述符
        to_sock = Chat_Srv_GetFriendSock(g->user_info.uid);
        if (to_sock == -1)
        {
            // 成员离线，添加到离线列表
            sprintf(str, "%d,", g->user_info.uid);
            strcat(offlist, str);
            continue;
        }
        
        // 发送消息给在线群成员
        if (send(to_sock, &forward_msg, MSG_LEN, 0) <= 0)
        {
            perror("send:");
            continue;
        }
    }
    
    // 存储群聊消息到数据库
    Chat_Perst_Group(from_uid, to_gid, (const char *)&db_msg, offlist);
    
    // 释放内存
    free(msg_str);
    free(from_name);
    
    return 1;
}

/**
 * @brief 发送离线私聊消息
 * @param uid 用户ID
 * @details 当用户上线时，发送该用户的所有离线私聊消息
 */
void Chat_Srv_SendOfflienPrivateMsg(int uid)
{
    // 获取用户的离线私聊消息
    MYSQL_RES *res = Chat_Perst_GetOfflinePrivateMsg(uid);
    if (res == NULL)
        return;
    
    MYSQL_ROW row;                     // 数据库查询结果行
    int to_sock = Chat_Srv_GetFriendSock(uid);  // 用户的socket描述符
    
    // 遍历并发送所有离线消息
    while ((row = mysql_fetch_row(res)))
    {
        if (send(to_sock, row[0], MSG_LEN, 0) <= 0)
        {
            perror("send:");
            continue;
        }
    }
    
    // 释放数据库查询结果
    mysql_free_result(res);
}

/**
 * @brief 发送私聊历史记录
 * @param sock_fd 用户的socket描述符
 * @param binary_data 二进制请求数据
 * @details 根据用户请求，发送指定好友的私聊历史记录
 */
void Chat_Srv_SendPrivateRes(int sock_fd, const char *binary_data)
{
    // 解析二进制请求消息
    binary_msg_t req_msg;
    parse_binary_msg((uint8_t *)binary_data, &req_msg);
    
    size_t offset = 0;
    // 获取用户ID和好友ID
    int uid = unpack_uint32(req_msg.body, &offset);
    int fuid = unpack_uint32(req_msg.body, &offset);
    
    // 获取私聊历史记录
    MYSQL_RES *res = Chat_Perst_GetPrivateRec(uid, fuid);
    if (res == NULL)
    {
        return;
    }
    
    MYSQL_ROW row;                     // 数据库查询结果行
    
    // 遍历并发送所有历史消息
    while ((row = mysql_fetch_row(res)))
    {
        // 直接发送数据库中的消息，不需要修改
        if (send(sock_fd, row[0], MSG_LEN, 0) <= 0)
        {
            perror("send:");
            continue;
        }
    }
    
    // 释放数据库查询结果
    mysql_free_result(res);
}
