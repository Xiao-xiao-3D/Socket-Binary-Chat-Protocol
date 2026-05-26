
#include <stdio.h>
#include "Account_Srv.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include "./Connect.h"
#include "./Friends_Srv.h"
#include "../Common/List.h"
#include "../Common/BinaryProtocol.h"

extern int sock_fd;
// extern pthread_mutex_t mutex;
// extern pthread_cond_t cond;
extern int my_mutex;
extern char massage[1024];
extern friends_t *FriendsList;
extern int gl_uid;

void Account_Srv_RecvIsOnline(char *msg_data)
{
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    size_t offset = 0;
    int is_online = unpack_uint32(msg.body, &offset);
    int fuid = unpack_uint32(msg.body, &offset);
    
    friends_t *f;
    List_ForEach(FriendsList, f)
    {
        if (f->uid == fuid)
        {
            f->is_online = is_online;
            if (is_online)
                printf("\n%s 上线啦!\n", f->name);
            else
                printf("\n%s 已下线.\n", f->name);
        }
    }
}
/*
 * 注销登录
 */
int Account_Srv_Out()
{
    int rtn;
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体
    pack_uint32(body, gl_uid, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_LOGOUT, body, offset);
    
    // 发送消息
    if (send(sock_fd, &msg, MSG_LEN, 0) <= 0)
    {
        perror("send 请求服务器失败");
        rtn = 0;
    }
    
    gl_uid = 0;
    
    My_Lock();
    
    // 解析响应消息
    binary_msg_t resp_msg;
    parse_binary_msg((uint8_t *)massage, &resp_msg);
    
    offset = 0;
    int res = unpack_uint32(resp_msg.body, &offset);
    
    if (res == 0)
    {
        char *reason = unpack_string(resp_msg.body, &offset);
        printf("注销失败: %s", reason);
        free(reason);
        rtn = 0;
    }
    else
    {
        printf("注销成功,按任意键继续..");
        rtn = 1;
    }
    
    My_Unlock();
    getchar();
    
    return rtn;
}

int Account_Srv_SignIn(const char *name, int sex, const char *password)
{
    int rtn;
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：name, sex, password
    pack_string(body, name, &offset);
    pack_bool(body, sex, &offset);
    pack_string(body, password, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_SIGNIN, body, offset);
    
    // 发送消息
    if (send(sock_fd, &msg, MSG_LEN, 0) < 0)
    {
        perror("send: 请求服务器失败");
        return 0;
    }
    
    My_Lock();
    
    // 解析响应消息
    binary_msg_t resp_msg;
    parse_binary_msg((uint8_t *)massage, &resp_msg);
    
    offset = 0;
    int res = unpack_uint32(resp_msg.body, &offset);
    
    if (res == 1)
    {
        printf("注册成功!按任意键继续");
        getchar();
        rtn = 1;
    }
    else
    {
        char *reason = unpack_string(resp_msg.body, &offset);
        printf("注册失败: %s", reason);
        free(reason);
        getchar();
        rtn = 0;
    }
    
    My_Unlock();
    return rtn;
}
int Account_Srv_Login(const char *name, const char *password)
{
    int rtn;
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：name, password
    pack_string(body, name, &offset);
    pack_string(body, password, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_LOGIN, body, offset);
    
    // 发送消息
    if (send(sock_fd, &msg, MSG_LEN, 0) < 0)
    {
        perror("send: 请求服务器失败");
        return 0;
    }
    
    My_Lock();
    
    // 解析响应消息
    binary_msg_t resp_msg;
    parse_binary_msg((uint8_t *)massage, &resp_msg);
    
    offset = 0;
    int res = unpack_uint32(resp_msg.body, &offset);
    
    if (res == 1)
    {
        rtn = unpack_uint32(resp_msg.body, &offset);
        printf("登录成功!请稍候..");
        fflush(stdout);
    }
    else
    {
        char *reason = unpack_string(resp_msg.body, &offset);
        rtn = 0;
        printf("登录失败: %s", reason);
        free(reason);
        getchar();
    }
    
    My_Unlock();
    return rtn;
}
