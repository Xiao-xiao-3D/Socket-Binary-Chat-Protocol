/**
 * @file Account_Srv.c
 * @brief 账户服务实现文件
 * @details 实现了用户登录、注册、注销以及在线状态管理等功能
 */

#include <stdio.h>      
#include <string.h>     
#include <sys/socket.h> 
#include <sys/types.h>  
#include <netinet/in.h> 
#include <unistd.h>     
#include "./Account_Srv.h"     // 包含账户服务头文件
#include "./Chat_Srv.h"        // 包含聊天服务头文件
#include "./Friends_Srv.h"     // 包含好友服务头文件
#include "../Persistence/Account_Persist.h"  // 包含账户持久化头文件
#include "../Persistence/Friends_Persist.h"  // 包含好友持久化头文件
#include "../Common/BinaryProtocol.h"  // 包含二进制协议头文件
#include "../Common/List.h"       // 包含链表操作头文件

#define MSG_LEN 1024     // 消息长度

/**
 * @brief 在线用户列表，外部声明
 * @details 存储所有在线用户的信息，使用链表结构
 */
extern online_t *OnlineList;

/**
 * @brief 向用户的所有好友发送上下线提示
 * @param uid 用户ID
 * @param is_online 在线状态，1表示上线，0表示下线
 * @return int 成功返回1，失败返回0
 * @details 通知指定用户的所有在线好友，该用户的上下线状态
 */
int Account_Srv_SendIsOnline(int uid, int is_online)
{
    int f_sock_fd;                // 好友的socket描述符
    friends_t *FriendsList, *f;   // 好友列表和遍历指针
    
    List_Init(FriendsList, friends_t);  // 初始化好友列表
    Friends_Perst_GetList(FriendsList, uid);  // 获取用户的好友列表
    
    // 遍历好友列表
    List_ForEach(FriendsList, f)
    {
        if (f->is_online)  // 如果好友在线
        {
            // 获取好友的socket描述符
            f_sock_fd = Chat_Srv_GetFriendSock(f->uid);
            if (f_sock_fd == -1)
                continue;  // 跳过不在线的好友，继续处理其他好友
            
            binary_msg_t msg;  // 二进制消息结构体
            uint8_t body[MSG_LEN - sizeof(msg_header_t)];  // 消息体缓冲区
            size_t offset = 0;  // 偏移量
            
            // 打包消息体：fuid, is_online
            pack_uint32(body, uid, &offset);
            pack_uint32(body, is_online, &offset);
            
            // 构建完整消息
            build_binary_msg(&msg, MSG_TYPE_FRIEND_ONLINE_STATUS, body, offset);
            
            // 发送消息给好友
            if (send(f_sock_fd, &msg, MSG_LEN, 0) <= 0)
            {
                perror("send 客户端响应失败");
                continue;  // 发送失败，继续处理其他好友
            }
        }
    }
    
    List_Destroy(FriendsList, friends_t);  // 销毁好友列表，释放内存
    return 1;  
}

/**
 * @brief 改变用户登录状态
 * @param uid 用户ID，当is_online为0时可以取任意值
 * @param is_online 在线状态，1表示上线，0表示下线
 * @param sock_fd 用户对应的socket描述符
 * @return int 上线成功返回1，失败返回0；下线成功返回用户ID，失败返回0
 * @details 从在线链表和数据库两方面改变用户的在线状态
 */
int Account_Srv_ChIsOnline(int uid, int is_online, int sock_fd)
{
    online_t *curPos;  // 遍历在线列表的指针
    int rtn = 0;       // 返回值
    
    // 检查OnlineList是否为NULL
    if (OnlineList == NULL)
    {
        printf("OnlineList未初始化\n");
        return 0;
    }
    
    if (is_online)  // 用户上线
    {
        // 遍历在线列表，检查用户是否已在线
        online_t *prev = OnlineList;
        curPos = OnlineList->next;
        while (curPos != NULL)
        {
            if (curPos->uid == uid)  // 用户已在线
            {
                // 更新socket描述符
                close(curPos->sock_fd);  // 关闭旧的socket
                curPos->sock_fd = sock_fd;  // 设置新的socket
                rtn = 1;  // 上线成功
                goto per;  // 跳转到数据库更新
            }
            prev = curPos;
            curPos = curPos->next;
        }
        
        // 用户未在线，添加到在线列表
        curPos = (online_t *)malloc(sizeof(online_t));
        if (curPos == NULL)
        {
            printf("内存分配失败\n");
            return 0;
        }
        curPos->uid = uid;  // 设置用户ID
        curPos->sock_fd = sock_fd;  // 设置socket描述符
        curPos->next = NULL;  // 初始化next指针
        
        // 使用头插法添加到在线列表
        curPos->next = OnlineList->next;
        OnlineList->next = curPos;
        rtn = 1;  // 上线成功
    }
    else  // 用户下线
    {
        // 从在线列表中移除用户
        online_t *prev = OnlineList;
        curPos = OnlineList->next;
        while (curPos != NULL)
        {
            if (curPos->sock_fd == sock_fd)  // 找到对应的socket
            {
                // 保存用户ID
                uid = rtn = curPos->uid;
                // 从链表中移除节点
                prev->next = curPos->next;
                free(curPos);  // 释放内存
                break;
            }
            prev = curPos;
            curPos = curPos->next;
        }
    }
    
    if (uid == -1)  // 无效的用户ID
        return 0;
    
per:  // 数据库更新标签
    // 更新数据库中的在线状态
    if (Account_Perst_ChIsOnline(uid, is_online) == 0)
        rtn = 0;  // 数据库更新失败
    
    return rtn;  // 返回结果
}

/**
 * @brief 处理用户注销登录
 * @param sock_fd 用户对应的socket描述符
 * @param msg_data 注销消息数据
 * @return int 成功返回用户ID，失败返回0
 * @details 处理用户的注销请求，更新在线状态，并通知好友
 */
int Account_Srv_Out(int sock_fd, char *msg_data)
{
    int uid;  // 用户ID
    int rtn;  // 返回值
    
    // 解析客户端消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    size_t offset = 0;
    uid = unpack_uint32(msg.body, &offset);  // 解包用户ID
    
    // 更新用户在线状态为离线
    rtn = Account_Srv_ChIsOnline(uid, 0, sock_fd);
    if (rtn != -1)
    {
        Account_Srv_SendIsOnline(uid, 0);  // 向在线好友发送下线通知
    }
    
    // 构建响应消息
    binary_msg_t resp_msg;  // 响应消息结构体
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];  // 响应体缓冲区
    offset = 0;
    
    // 打包响应体：res, reason
    pack_uint32(body, (rtn > 0) ? 1 : 0, &offset);  // 结果
    pack_string(body, "服务器异常", &offset);  // 原因（此消息可能有误，实际应为注销成功）
    
    // 构建完整消息
    build_binary_msg(&resp_msg, MSG_TYPE_RESPONSE, body, offset);
    
    // 发送响应消息给客户端
    if (send(sock_fd, &resp_msg, MSG_LEN, 0) <= 0)
    {
        rtn = 0;  // 发送失败
    }
    
    return rtn;  // 返回结果
}

/**
 * @brief 处理用户注册
 * @param sock_fd 用户对应的socket描述符
 * @param msg_data 注册消息数据
 * @return int 成功返回1，失败返回0
 * @details 处理新用户注册请求，将用户信息保存到数据库
 */
int Account_Srv_SignIn(int sock_fd, char *msg_data)
{
    char name[30], password[30];  
    int sex;  

    // 解析客户端消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    size_t offset = 0;
    
    // 解包用户名
    char *name_str = unpack_string(msg.body, &offset);
    if (name_str == NULL) {
        printf("注册请求缺少有效的name字段\n");
        return 0;
    }
    // 把 name_str 的内容复制到 name 数组中，最多复制 sizeof(name) - 1 个字符
    strncpy(name, name_str, sizeof(name) - 1);
    name[sizeof(name) - 1] = '\0';
    free(name_str);  // 释放内存
    
    // 解包性别
    sex = unpack_bool(msg.body, &offset);
    
    // 解包密码
    char *password_str = unpack_string(msg.body, &offset);
    if (password_str == NULL) {
        printf("注册请求缺少有效的password字段\n");
        return 0;
    }
    strncpy(password, password_str, sizeof(password) - 1);
    password[sizeof(password) - 1] = '\0';
    free(password_str);  // 释放内存
    
    // 构建响应消息
    binary_msg_t resp_msg;  // 响应消息结构体
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];  // 响应体缓冲区
    offset = 0;
    
    if (Account_Perst_IsUserName(name))  // 用户名已存在
    {
        pack_uint32(body, 0, &offset);  // 结果：失败
        pack_string(body, "用户名已存在", &offset);  // 原因
    }
    else
    {
        // 用户名不存在，添加新用户
        if (Account_Perst_AddUser(name, sex, password))
        {
            // 注册成功
            pack_uint32(body, 1, &offset);  
        }
        else
        {
            // 服务器异常
            pack_uint32(body, 0, &offset);  // 结果：失败
            pack_string(body, "服务器异常", &offset);  // 原因
        }
    }
    
    // 构建完整消息
    build_binary_msg(&resp_msg, MSG_TYPE_RESPONSE, body, offset);
    
    // 发送响应消息给客户端
    if (send(sock_fd, &resp_msg, MSG_LEN, 0) < 0)
    {
        // 出错 日志处理
    }
    
    return 1;  // 成功返回1
}

/**
 * @brief 处理用户登录
 * @param sock_fd 用户对应的socket描述符
 * @param msg_data 登录消息数据
 * @return int 成功返回1，失败返回0
 * @details 处理用户登录请求，验证用户名和密码，并更新在线状态
 */
int Account_Srv_Login(int sock_fd, char *msg_data)
{
    char name[30], password[30];  
    int uid;  
    
    // 解析客户端消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    size_t offset = 0;
    
    // 解包用户名
    char *name_str = unpack_string(msg.body, &offset);
    if (name_str == NULL) {
        printf("登录请求缺少有效的name字段\n");
        return 0;
    }
    strncpy(name, name_str, sizeof(name) - 1);
    name[sizeof(name) - 1] = '\0';
    free(name_str);  // 释放内存
    
    // 解包密码
    char *password_str = unpack_string(msg.body, &offset);
    if (password_str == NULL) {
        printf("登录请求缺少有效的password字段\n");
        return 0;
    }
    strncpy(password, password_str, sizeof(password) - 1);
    password[sizeof(password) - 1] = '\0';
    free(password_str);  // 释放内存
    
    // 构建响应消息
    binary_msg_t resp_msg;  // 响应消息结构体
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];  // 响应体缓冲区
    offset = 0;
    
    // 检查用户名是否存在
    if ((uid = Account_Perst_IsUserName(name)) == 0)
    {
        // 用户名不存在
        pack_uint32(body, 0, &offset);  
        pack_string(body, "用户名不存在", &offset);  // 原因
    }
    else
    {
        // 用户名存在，验证密码
        if (Account_Perst_MatchUserAndPassword(uid, password))
        {
            // 密码正确，更新在线状态
            Account_Srv_ChIsOnline(uid, 1, sock_fd);
            
            // 打包响应体：res, uid
            pack_uint32(body, 1, &offset);  // 结果：成功
            pack_uint32(body, uid, &offset);  // 用户ID
        }
        else
        {
            // 密码错误
            pack_uint32(body, 0, &offset);  // 结果：失败
            pack_string(body, "用户名密码不匹配", &offset);  // 原因
        }
    }
    
    // 构建完整消息
    build_binary_msg(&resp_msg, MSG_TYPE_RESPONSE, body, offset);
    
    // 发送响应消息给客户端
    if (send(sock_fd, &resp_msg, MSG_LEN, 0) < 0)
    {
        // 出错 日志处理
    }
    
    return 1;  
}
