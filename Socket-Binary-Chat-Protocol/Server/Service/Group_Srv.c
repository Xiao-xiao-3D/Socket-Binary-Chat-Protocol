/**
 * @file Group_Srv.c
 * @brief 群组服务实现文件
 * @details 实现了群聊创建、群成员管理、群信息获取以及群聊解散等功能
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include "./Group_Srv.h"
#include "./Chat_Srv.h"
#include "../Common/List.h"
#include "../Common/BinaryProtocol.h"
#include "../Persistence/Group_Persist.h"
#include "../Persistence/Account_Persist.h"

#define MSG_LEN 1024  /**< 消息长度常量 */

/**
 * @brief 添加群成员
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 处理添加群成员请求，将用户添加到指定群组，并通知被邀请者
 */
int Group_Srv_AddMember(int client_fd, char *binary_data)
{
    int gid, uid;  // 群ID和用户ID
    
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)binary_data, &msg);
    
    size_t offset = 0;
    // 解包群ID和用户ID
    gid = unpack_uint32(msg.body, &offset);
    uid = unpack_uint32(msg.body, &offset);
    
    // 构建响应消息
    binary_msg_t resp_msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    offset = 0;
    
    // 添加群成员到数据库
    if (Group_Perst_AddMember(gid, uid))
    {
        pack_uint32(body, 1, &offset);  // res = 1表示成功
        
        // 将群信息下发给被邀请的用户
        Group_Srv_SendInfo(gid, uid);
    }
    else
    {
        pack_uint32(body, 0, &offset);  // res = 0表示失败
    }
    
    // 构建完整响应消息
    build_binary_msg(&resp_msg, MSG_TYPE_RESPONSE, body, offset);
    
    // 发送响应给客户端
    if (send(client_fd, &resp_msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
        return 0;
    }
    
    return 1;
}

/**
 * @brief 发送群信息给指定用户
 * @param gid 群ID
 * @param uid 用户ID
 * @details 将指定群组的信息发送给特定用户
 */
void Group_Srv_SendInfo(int gid, int uid)
{
    // 获取群信息
    group_t *GroupInfo = Group_Perst_GetInfo(gid);
    if (GroupInfo == NULL)
    {
        return;
    }
    
    // 构建二进制消息
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包群信息：gid, name, owner, num
    pack_uint32(body, GroupInfo->gid, &offset);
    pack_string(body, GroupInfo->name, &offset);
    pack_uint32(body, GroupInfo->owner, &offset);
    pack_uint32(body, GroupInfo->num, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_JOIN_GROUP, body, offset);
    
    // 获取用户的socket描述符
    int f_fd = Chat_Srv_GetFriendSock(uid);
    // 发送群信息给用户
    if (send(f_fd, &msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
    }
    
    // 释放内存
    free(GroupInfo);
}

/**
 * @brief 创建群聊
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 处理创建群聊请求，验证群名称是否已存在，并创建新群组
 */
int Group_Srv_Create(int client_fd, char *binary_data)
{
    char gname[30];  // 群名称缓冲区
    int uid;         // 用户ID
    
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)binary_data, &msg);
    
    size_t offset = 0;
    // 解包群名称
    char *name_str = unpack_string(msg.body, &offset);
    if (name_str == NULL)
    {
        return 0;
    }
    strncpy(gname, name_str, sizeof(gname) - 1);
    gname[sizeof(gname) - 1] = '\0';
    // 释放内存
    free(name_str);
    
    // 解包用户ID
    uid = unpack_uint32(msg.body, &offset);
    
    // 检查群名称是否已存在
    if (Group_Perst_IsGroup(gname))
    {
        // 构建错误响应
        binary_msg_t resp_msg;
        uint8_t body[MSG_LEN - sizeof(msg_header_t)];
        offset = 0;
        
        pack_uint32(body, 0, &offset);  // res = 0表示失败
        pack_string(body, "群名称已存在", &offset);  // reason
        
        // 构建完整响应消息
        build_binary_msg(&resp_msg, MSG_TYPE_RESPONSE, body, offset);
        
        // 发送响应给客户端
        if (send(client_fd, &resp_msg, MSG_LEN, 0) <= 0)
        {
            perror("send");
            return 0;
        }
        
        return 0;
    }
    
    // 创建群聊并发送群信息给用户
    Group_Srv_SendInfo(Group_Perst_Create(uid, gname), uid);
    
    // 构建成功响应
    binary_msg_t resp_msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    offset = 0;
    
    pack_uint32(body, 1, &offset);  // res = 1表示成功
    
    // 构建完整响应消息
    build_binary_msg(&resp_msg, MSG_TYPE_RESPONSE, body, offset);
    
    // 发送响应给客户端
    if (send(client_fd, &resp_msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
        return 0;
    }
    
    return 1;
}

/**
 * @brief 获取用户的群列表
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 获取指定用户加入的所有群组信息，并发送给客户端
 */
int Group_Srv_GetList(int client_fd, char *binary_data)
{
    int uid;  // 用户ID
    
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)binary_data, &msg);
    
    size_t offset = 0;
    // 解包用户ID
    uid = unpack_uint32(msg.body, &offset);
    
    group_t *GroupList = NULL;  // 群组列表指针
    // 初始化群组列表
    List_Init(GroupList, group_t);
    // 从数据库获取用户的群组列表
    Group_Perst_GetMyGroup(GroupList, uid);
    
    group_t *curPos;  // 遍历群组列表的指针
    // 遍历群组列表
    List_ForEach(GroupList, curPos)
    {
        // 构建二进制响应消息
        binary_msg_t resp_msg;
        uint8_t body[MSG_LEN - sizeof(msg_header_t)];
        offset = 0;
        
        // 打包群信息：gid, name, owner, num
        pack_uint32(body, curPos->gid, &offset);
        pack_string(body, curPos->name, &offset);
        pack_uint32(body, curPos->owner, &offset);
        pack_uint32(body, curPos->num, &offset);
        
        // 构建完整响应消息
        build_binary_msg(&resp_msg, MSG_TYPE_GET_GROUP_LIST_RESP, body, offset);
        
        // 发送群信息给客户端
        if (send(client_fd, &resp_msg, MSG_LEN, 0) < 0)
        {
            perror("send 客户端响应失败");
            // 销毁链表，释放内存
            List_Destroy(GroupList, group_t);
            return 0;
        }
    }

    // 发送结束标志（gid为0），告知客户端群列表发送完成
    binary_msg_t end_msg;
    uint8_t end_body[MSG_LEN - sizeof(msg_header_t)];
    offset = 0;
    
    pack_uint32(end_body, 0, &offset);  // gid = 0表示结束
    
    // 构建完整结束消息
    build_binary_msg(&end_msg, MSG_TYPE_GET_GROUP_LIST_RESP, end_body, offset);
    
    // 发送结束标志给客户端
    if (send(client_fd, &end_msg, MSG_LEN, 0) < 0)
    {
        perror("send 客户端响应失败");
        // 销毁链表，释放内存
        List_Destroy(GroupList, group_t);
        return 0;
    }
    
    // 销毁链表，释放内存
    List_Destroy(GroupList, group_t);
    
    // 发送最终响应，告知客户端群列表获取成功
    binary_msg_t final_msg;
    uint8_t final_body[MSG_LEN - sizeof(msg_header_t)];
    offset = 0;
    
    pack_uint32(final_body, 1, &offset);  // res = 1表示成功
    
    // 构建完整最终响应消息
    build_binary_msg(&final_msg, MSG_TYPE_RESPONSE, final_body, offset);
    
    // 发送最终响应给客户端
    if (send(client_fd, &final_msg, MSG_LEN, 0) < 0)
    {
        perror("recv: 客户端响应失败");
        return 0;
    }
    
    return 1;
}

/**
 * @brief 显示群成员列表
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @details 获取指定群组的成员列表，并发送给客户端
 */
void Group_Srv_ShowMember(int client_fd, const char *binary_data)
{
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)binary_data, &msg);
    
    size_t offset = 0;
    // 解包群ID
    int gid = unpack_uint32(msg.body, &offset);
    
    group_member_t *GroupMember;  // 群成员列表指针
    // 初始化群成员列表
    List_Init(GroupMember, group_member_t);
    // 从数据库获取群成员列表
    Group_Perst_GetGroupMember(GroupMember, gid);
    
    group_member_t *m;  // 遍历群成员列表的指针
    // 遍历群成员列表
    List_ForEach(GroupMember, m)
    {
        // 构建二进制响应消息
        binary_msg_t resp_msg;
        uint8_t body[MSG_LEN - sizeof(msg_header_t)];
        offset = 0;
        
        // 打包群成员信息：name, sex, is_online, is_vip, permission
        pack_string(body, m->user_info.name, &offset);
        pack_uint32(body, m->user_info.sex, &offset);
        pack_uint32(body, m->user_info.is_online, &offset);
        pack_uint32(body, m->user_info.is_vip, &offset);
        pack_uint32(body, m->permission, &offset);
        
        // 构建完整响应消息
        build_binary_msg(&resp_msg, MSG_TYPE_GET_GROUP_MEMBERS, body, offset);
        
        // 发送群成员信息给客户端
        if (send(client_fd, &resp_msg, MSG_LEN, 0) < 0)
        {
            perror("recv: 客户端响应失败");
            continue;
        }
    }
    
    // 销毁链表，释放内存
    List_Destroy(GroupMember, group_member_t);
}

/**
 * @brief 退出或解散群聊
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @details 处理退出群聊或解散群聊请求，根据do_type参数执行不同操作
 */
void Group_Srv_Quit(int client_fd, const char *binary_data)
{
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)binary_data, &msg);
    
    size_t offset = 0;
    // 解包群ID和操作类型
    int gid = unpack_uint32(msg.body, &offset);
    int do_type = unpack_uint32(msg.body, &offset);  // 1表示解散，0表示退群
    
    if (do_type == 1)  // 解散群聊
    {
        group_member_t *GroupMember;
        // 初始化群成员列表
        List_Init(GroupMember, group_member_t);
        // 从数据库获取群成员列表
        Group_Perst_GetGroupMember(GroupMember, gid);
        
        // 构建解散通知消息
        binary_msg_t del_msg;
        uint8_t del_body[MSG_LEN - sizeof(msg_header_t)];
        size_t del_offset = 0;
        
        pack_uint32(del_body, gid, &del_offset);  // 群ID
        
        // 构建完整解散通知消息
        build_binary_msg(&del_msg, MSG_TYPE_DELETE_GROUP, del_body, del_offset);
        
        group_member_t *m;  // 遍历群成员列表的指针
        // 遍历群成员列表，发送解散通知
        List_ForEach(GroupMember, m)
        {
            if (m->permission == 2)  // 跳过群主，因为群主发起了解散操作
                continue;
            
            // 获取群成员的socket描述符
            int f_fd = Chat_Srv_GetFriendSock(m->user_info.uid);
            if (f_fd > 0)
            {
                // 发送解散通知给群成员
                if (send(f_fd, &del_msg, MSG_LEN, 0) <= 0)
                {
                    perror("send");
                }
            }
        }
        
        // 删除群聊
        Group_Perst_Delete(gid);
        // 销毁链表，释放内存
        List_Destroy(GroupMember, group_member_t);
    }
    else  // 退出群聊
    {
        // 解包用户ID
        int uid = unpack_uint32(msg.body, &offset);
        // 从群聊中移除用户
        Group_Perst_DeleteMember(gid, uid);
    }
}

/**
 * @brief 移除群成员
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @details 处理移除群成员请求，验证权限并执行移除操作
 */
void Group_Srv_RemoveMember(int client_fd, const char *binary_data)
{
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)binary_data, &msg);
    
    size_t offset = 0;
    // 解包群ID、用户名和请求者ID
    int gid = unpack_uint32(msg.body, &offset);
    char *name_str = unpack_string(msg.body, &offset);
    int owner = unpack_uint32(msg.body, &offset);
    
    // 根据用户名获取用户ID
    int uid = Account_Perst_GetUserUidFromName(name_str);
    int res = 0;  // 结果，0表示失败，1表示成功
    const char *reason = NULL;  // 操作结果说明
    
    // 释放内存
    free(name_str);
    
    // 权限检查和验证
    if (uid == owner)
    {
        reason = "无法删除群主";
        printf("无法删除群主\n");
    }
    else if (!Group_Perst_HavePermission(gid, owner))
    {
        printf("uid=%u\ngid=%d\n", uid, gid);
        reason = "你没有权限";
        printf("你没有权限\n");
    }
    else if (!Group_Perst_FindGroupMember(gid, uid))
    {
        reason = "该用户不存在";
        printf("该用户不存在\n");
    }
    else
    {
        // 执行移除操作
        if (Group_Perst_DeleteMember(gid, uid))
        {
            res = 1;
            reason = "成员删除成功";
            printf("成员删除成功\n");
        }
        else
        {
            reason = "未知错误";
            printf("未知错误\n");
        }
    }
    
    // 构建响应消息
    binary_msg_t resp_msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    offset = 0;
    
    // 打包响应结果：res, reason
    pack_uint32(body, res, &offset);  // res
    pack_string(body, reason, &offset);  // reason
    
    // 构建完整响应消息
    build_binary_msg(&resp_msg, MSG_TYPE_RESPONSE, body, offset);
    
    // 发送响应给客户端
    if (send(client_fd, &resp_msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
        return;
    }
    
    return;
}

/**
 * @brief 修改群聊名称
 * @param client_fd 客户端的socket描述符
 * @param binary_data 二进制请求数据
 * @details 处理修改群名称请求，验证权限并执行修改操作
 */
void Group_Srv_UpdateName(int client_fd, const char *binary_data)
{
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)binary_data, &msg);
    
    size_t offset = 0;
    // 解包群ID、新群名称和请求者ID
    int gid = unpack_uint32(msg.body, &offset);
    char *new_name_str = unpack_string(msg.body, &offset);
    int uid = unpack_uint32(msg.body, &offset);
    
    int res = 0;  // 结果，0表示失败，1表示成功
    const char *reason = NULL;  // 操作结果说明
    
    char new_name[30];  // 新群名称缓冲区
    strncpy(new_name, new_name_str, sizeof(new_name) - 1);
    new_name[sizeof(new_name) - 1] = '\0';
    // 释放内存
    free(new_name_str);
    
    // 检查请求者是否是群主
    group_t *group = Group_Perst_GetInfo(gid);
    if (group == NULL)
    {
        reason = "群组不存在";
    }
    else if (group->owner != uid)
    {
        reason = "只有群主可以修改群名称";
    }
    else if (Group_Perst_UpdateName(gid, new_name))
    {
        res = 1;
        reason = "群名称修改成功";
        // TODO: 通知所有群成员群名称已修改
    }
    else
    {
        reason = "群名称修改失败";
    }
    // 释放内存
    free(group);
    
    // 构建响应消息
    binary_msg_t resp_msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    offset = 0;
    
    // 打包响应结果：res, reason
    pack_uint32(body, res, &offset);  // res
    pack_string(body, reason, &offset);  // reason
    
    // 构建完整响应消息
    build_binary_msg(&resp_msg, MSG_TYPE_RESPONSE, body, offset);
    
    // 发送响应给客户端
    if (send(client_fd, &resp_msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
        return;
    }
    
    return;
}