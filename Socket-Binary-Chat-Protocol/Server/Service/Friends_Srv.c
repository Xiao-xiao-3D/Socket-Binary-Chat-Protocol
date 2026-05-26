/**
 * @file Friends_Srv.c
 * @brief 好友服务实现文件
 * @details 实现了好友列表获取、好友添加、好友申请处理以及好友删除等功能
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "Account_Srv.h"
#include "Friends_Srv.h"
#include "Chat_Srv.h"
#include "../Persistence/Friends_Persist.h"
#include "../Persistence/Account_Persist.h"
#include "../Common/BinaryProtocol.h"
#include "../Common/List.h"

#define MSG_LEN 1024  /**< 消息长度常量 */

/**
 * @brief 在线用户列表，外部声明
 * @details 存储所有在线用户的信息，使用链表结构
 */
extern online_t *OnlineList;

/**
 * @brief 获取好友列表
 * @param sock_fd 用户的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 获取指定用户的好友列表，并将好友信息发送给客户端
 */
int Friends_Srv_GetList(int sock_fd, const char *binary_data)
{
    int uid;  
    
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)binary_data, &msg);
    
    size_t offset = 0;
    // 解包用户ID
    uid = unpack_uint32(msg.body, &offset);
    
    friends_t *FriendsList = NULL;  // 好友列表指针
    // 初始化好友列表
    List_Init(FriendsList, friends_t);
    // 从数据库获取好友列表
    Friends_Perst_GetList(FriendsList, uid);
    
    friends_t *curPos;  // 遍历好友列表的指针
    // 遍历好友列表
    List_ForEach(FriendsList, curPos)
    {
        // 构建二进制响应消息
        binary_msg_t resp_msg;
        uint8_t body[MSG_LEN - sizeof(msg_header_t)];
        offset = 0;
        
        // 打包好友信息
        pack_uint32(body, curPos->uid, &offset);
        pack_string(body, curPos->name, &offset);
        pack_uint32(body, curPos->sex, &offset);
        pack_uint32(body, curPos->is_online, &offset);
        pack_uint32(body, curPos->state, &offset);
        
        // 构建完整消息
        build_binary_msg(&resp_msg, MSG_TYPE_GET_FRIEND_LIST_RESP, body, offset);
        
        // 发送好友信息给客户端
        if (send(sock_fd, &resp_msg, MSG_LEN, 0) < 0)
        {
            perror("send 客户端响应失败");
            // 销毁链表，释放内存
            List_Destroy(FriendsList, friends_t);
            return 0;
        }
    }
    
    // 发送结束标志（uid为0），告知客户端好友列表发送完成
    binary_msg_t end_msg;
    uint8_t end_body[MSG_LEN - sizeof(msg_header_t)];
    offset = 0;
    
    pack_uint32(end_body, 0, &offset);  // uid = 0表示结束
    
    // 构建完整结束消息
    build_binary_msg(&end_msg, MSG_TYPE_GET_FRIEND_LIST_RESP, end_body, offset);
    
    // 发送结束标志
    if (send(sock_fd, &end_msg, MSG_LEN, 0) < 0)
    {
        perror("send 客户端响应失败");
        // 销毁链表，释放内存
        List_Destroy(FriendsList, friends_t);
        return 0;
    }
    
    // 通知该用户的所有好友，该用户已上线
    Account_Srv_SendIsOnline(uid, 1);
    
    // 销毁链表，释放内存
    List_Destroy(FriendsList, friends_t);
    
    // 发送最终响应，告知客户端好友列表获取成功
    binary_msg_t final_msg;
    uint8_t final_body[MSG_LEN - sizeof(msg_header_t)];
    offset = 0;
    
    pack_uint32(final_body, 1, &offset);  // res = 1表示成功
    
    // 构建完整最终响应消息
    build_binary_msg(&final_msg, MSG_TYPE_RESPONSE, final_body, offset);
    
    // 发送最终响应
    if (send(sock_fd, &final_msg, MSG_LEN, 0) < 0)
    {
        perror("recv: 客户端响应失败");
        return 0;
    }
    
    // 推送离线消息给该用户
    Chat_Srv_SendOfflienPrivateMsg(uid);
    return 1;
}

/**
 * @brief 添加好友
 * @param sock_fd 用户的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 处理用户的添加好友请求，验证用户名，并通知对方
 */
int Friends_Srv_Add(int sock_fd, const char *binary_data)
{
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)binary_data, &msg);
    
    size_t offset = 0;
    // 解包用户ID和好友用户名
    int uid = unpack_uint32(msg.body, &offset);
    char *fname_str = unpack_string(msg.body, &offset);
    
    // 根据用户名获取好友ID
    int fuid = Account_Perst_IsUserName(fname_str);
    // 释放内存
    free(fname_str);
    
    // 构建响应消息
    binary_msg_t resp_msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    offset = 0;
    
    // 打包响应结果：res, reason
    pack_uint32(body, (fuid != 0), &offset);  // res = 1表示用户名存在，0表示不存在
    if (fuid == 0)
    {
        pack_string(body, "用户名不存在", &offset);  // reason
    }
    
    // 构建完整响应消息
    build_binary_msg(&resp_msg, MSG_TYPE_RESPONSE, body, offset);
    
    // 发送响应给客户端
    if (send(sock_fd, &resp_msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
        return 0;
    }
    
    // 添加好友关系到数据库
    if (Friends_Perst_Add(uid, fuid) == 0)
    {
        printf("数据库添加好友关系失败\n");
        return 0;
    }
    
    // 发送好友请求通知给接收方，'A'表示好友请求
    Friends_Srv_SendAdd(uid, fuid, "A");
    return 1;
}

/**
 * @brief 发送好友请求或同意通知
 * @param uid 发起请求的用户ID
 * @param fuid 接收请求的用户ID
 * @param type 通知类型，'A'表示好友请求，'a'表示同意好友请求
 * @return int 成功返回1
 * @details 根据类型发送不同的好友通知
 */
int Friends_Srv_SendAdd(int uid, int fuid, char *type)
{
    // 创建要发送的用户信息结构体
    friends_t *NewFriends = (friends_t *)malloc(sizeof(friends_t));
    
    if (*type == 'A') {  // 好友请求
        // 好友请求：发送请求方(uid)的信息给接收方(fuid)
        NewFriends->uid = uid;
        // 获取请求方的详细信息
        Friends_Perst_GetFriendInfo(NewFriends);
        NewFriends->state = 0; // 好友请求状态为0
        
        // 构建二进制消息
        binary_msg_t msg;
        uint8_t body[MSG_LEN - sizeof(msg_header_t)];
        size_t offset = 0;
        
        // 打包用户信息
        pack_uint32(body, NewFriends->uid, &offset);
        pack_string(body, NewFriends->name, &offset);
        pack_uint32(body, NewFriends->sex, &offset);
        pack_uint32(body, NewFriends->is_online, &offset);
        pack_uint32(body, NewFriends->state, &offset);
        
        // 构建完整消息
        build_binary_msg(&msg, MSG_TYPE_FRIEND_APPLY, body, offset);
        
        // 获取接收方的socket描述符
        int f_sock_fd = Chat_Srv_GetFriendSock(fuid);
        if (f_sock_fd != -1)
        {
            // 发送好友请求给接收方
            if (send(f_sock_fd, &msg, MSG_LEN, 0) < 0)
            {
                perror("send to fuid failed");
            }
        }
    } 
    else if (*type == 'a') {  
        // 同意好友请求：需要同时发送通知给双方
        // 参数说明：uid是发起请求的用户（用户1），fuid是同意请求的用户（用户2）
        
        // 1. 发送同意请求的用户(fuid)的信息给发起请求的用户(uid) - 用户2的信息发给用户1
        NewFriends->uid = fuid;
        // 获取用户2的详细信息
        Friends_Perst_GetFriendInfo(NewFriends);
        NewFriends->state = 1; // 同意后状态为1
        
        // 构建二进制消息
        binary_msg_t initiator_msg;
        uint8_t initiator_body[MSG_LEN - sizeof(msg_header_t)];
        size_t offset = 0;
        
        // 打包用户信息
        pack_uint32(initiator_body, NewFriends->uid, &offset);
        pack_string(initiator_body, NewFriends->name, &offset);
        pack_uint32(initiator_body, NewFriends->sex, &offset);
        pack_uint32(initiator_body, NewFriends->is_online, &offset);
        pack_uint32(initiator_body, NewFriends->state, &offset);
        
        // 构建完整消息
        build_binary_msg(&initiator_msg, MSG_TYPE_ADD_FRIEND, initiator_body, offset);
        
        // 获取发起请求用户(用户1)的socket
        int initiator_sock = Chat_Srv_GetFriendSock(uid);
        if (initiator_sock != -1)
        {
            // 发送同意通知给用户1
            if (send(initiator_sock, &initiator_msg, MSG_LEN, 0) < 0)
            {
                perror("send to initiator failed");
            }
        }
        
        // 2. 发送发起请求的用户(uid)的信息给同意请求的用户(fuid) - 用户1的信息发给用户2
        NewFriends->uid = uid;
        // 获取用户1的详细信息
        Friends_Perst_GetFriendInfo(NewFriends);
        NewFriends->state = 1; // 同意后状态为1
        
        // 构建二进制消息
        binary_msg_t acceptor_msg;
        uint8_t acceptor_body[MSG_LEN - sizeof(msg_header_t)];
        offset = 0;
        
        // 打包用户信息：uid, name, sex, is_vip, is_follow, is_online, state
        pack_uint32(acceptor_body, NewFriends->uid, &offset);
        pack_string(acceptor_body, NewFriends->name, &offset);
        pack_uint32(acceptor_body, NewFriends->sex, &offset);
        pack_uint32(acceptor_body, NewFriends->is_vip, &offset);
        pack_uint32(acceptor_body, NewFriends->is_follow, &offset);
        pack_uint32(acceptor_body, NewFriends->is_online, &offset);
        pack_uint32(acceptor_body, NewFriends->state, &offset);
        
        // 构建完整消息
        build_binary_msg(&acceptor_msg, MSG_TYPE_FRIEND_APPLY, acceptor_body, offset);
        
        // 获取同意请求用户(用户2)的socket
        int acceptor_sock = Chat_Srv_GetFriendSock(fuid);
        if (acceptor_sock != -1)
        {
            // 发送同意通知给用户2
            if (send(acceptor_sock, &acceptor_msg, MSG_LEN, 0) < 0)
            {
                perror("send to acceptor failed");
            }
        }
    }
    
    // 释放资源
    free(NewFriends);
    return 1;
}

/**
 * @brief 处理好友申请
 * @param sock_fd 用户的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 处理用户的好友申请同意或拒绝请求
 */
int Friends_Srv_Apply(int sock_fd, const char *binary_data)
{
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)binary_data, &msg);
    
    size_t offset = 0;
    // 解包申请人UID、被申请人UID和是否同意
    int uid = unpack_uint32(msg.body, &offset); // 申请人UID
    int fuid = unpack_uint32(msg.body, &offset); // 被申请人UID
    int is_agree = unpack_uint32(msg.body, &offset); // 是否同意
    
    // 获取申请人的socket描述符
    int f_sock_fd = Chat_Srv_GetFriendSock(uid);
    
    // 处理好友申请（更新数据库）
    Friends_Perst_Apply(uid, fuid, is_agree);
    
    if (is_agree)
    {
        // 用户2同意了用户1的好友申请，发送同意通知给双方
        Friends_Srv_SendAdd(uid, fuid, "a");
    }
    else
    {
        // 拒绝好友请求，发送通知给申请人
        friends_t *NewFriends = (friends_t *)malloc(sizeof(friends_t));
        NewFriends->uid = fuid;
        // 获取被申请人的详细信息
        Friends_Perst_GetFriendInfo(NewFriends);
        
        // 构建二进制响应消息
        binary_msg_t resp_msg;
        uint8_t body[MSG_LEN - sizeof(msg_header_t)];
        offset = 0;
        
        // 打包拒绝通知：name
        pack_string(body, NewFriends->name, &offset);
        
        // 构建完整消息
        build_binary_msg(&resp_msg, MSG_TYPE_FRIEND_APPLY, body, offset);
        
        // 发送拒绝通知给申请人
        if (send(f_sock_fd, &resp_msg, MSG_LEN, 0) <= 0)
        {
            perror("send");
            // 释放内存
            free(NewFriends);
            return 0;
        }
        
        // 释放内存
        free(NewFriends);
    }
    return 1;
}

/**
 * @brief 删除好友
 * @param sock_fd 用户的socket描述符
 * @param binary_data 二进制请求数据
 * @return int 成功返回1，失败返回0
 * @details 处理用户的删除好友请求
 */
int Friends_Srv_Del(int sock_fd, const char *binary_data)
{
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)binary_data, &msg);
    
    size_t offset = 0;
    // 解包用户ID和好友用户名
    int uid = unpack_uint32(msg.body, &offset);
    char *fname_str = unpack_string(msg.body, &offset);
    
    // 根据用户名获取好友ID
    int fuid = Account_Perst_IsUserName(fname_str);
    // 释放内存
    free(fname_str);
    
    // 构建响应消息
    binary_msg_t resp_msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    offset = 0;
    
    // 打包响应结果：res, reason
    pack_uint32(body, (fuid != 0), &offset);  // res = 1表示用户名存在，0表示不存在
    if (fuid == 0)
    {
        pack_string(body, "用户名不存在", &offset);  // reason
    }
    
    // 构建完整响应消息
    build_binary_msg(&resp_msg, MSG_TYPE_RESPONSE, body, offset);
    
    // 发送响应给客户端
    if (send(sock_fd, &resp_msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
        return 0;
    }
    
    // 从数据库删除好友关系
    Friends_Perst_Del(uid, fuid);
    return 1;
}
