
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "./Friends_Srv.h"
#include <pthread.h>
#include "./Connect.h"
#include "../Common/Common.h"
#include "../Common/List.h"
#include "../Common/BinaryProtocol.h"
#define MSG_LEN 1024
extern int gl_uid;
extern int sock_fd;
// extern pthread_mutex_t mutex;
extern int my_mutex;
// extern int your_mutex;
extern char massage[1024];
friends_t *FriendsList;

int Friends_Srv_GetList()
{
    int rtn;
    if (NULL != FriendsList)
    {
        List_Destroy(FriendsList, friends_t);
    }
    List_Init(FriendsList, friends_t);
    
    // 构建二进制消息
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：uid
    pack_uint32(body, gl_uid, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_GET_FRIEND_LIST, body, offset);
    
    if (send(sock_fd, &msg, MSG_LEN, 0) < 0)
    {
        perror("send: 请求服务器失败");
        return 0;
    }
    
    friends_t *newNode = NULL;
    while (1)
    {
        // pthread_mutex_lock(&mutex);
        My_Lock();
        
        // 解析二进制消息
        binary_msg_t resp_msg;
        parse_binary_msg((uint8_t *)massage, &resp_msg);
        
        offset = 0;
        int uid = unpack_uint32(resp_msg.body, &offset);
        if (uid == 0)
        {
            My_Unlock();
            break;
        }
        
        newNode = (friends_t *)malloc(sizeof(friends_t));
        newNode->uid = uid;
        
        char *name_str = unpack_string(resp_msg.body, &offset);
        strcpy(newNode->name, name_str);
        strcpy(newNode->remark, name_str); // 初始备注为好友原名称
        free(name_str);
        
        newNode->sex = unpack_uint32(resp_msg.body, &offset);
        newNode->is_vip = unpack_uint32(resp_msg.body, &offset);
        newNode->is_follow = unpack_uint32(resp_msg.body, &offset);
        newNode->is_online = unpack_uint32(resp_msg.body, &offset);
        newNode->state = unpack_uint32(resp_msg.body, &offset);
        
        newNode->NewMsgNum = 0;
        newNode->next = NULL;
        List_AddHead(FriendsList, newNode);
        
        My_Unlock();
    }
    
    // pthread_mutex_lock(&mutex);
    My_Lock();
    
    // 解析响应结果
    binary_msg_t resp_msg;
    parse_binary_msg((uint8_t *)massage, &resp_msg);
    
    offset = 0;
    int res = unpack_uint32(resp_msg.body, &offset);
    if (res == 1)
    {
        rtn = 1;
    }
    else
    {
        char *reason = unpack_string(resp_msg.body, &offset);
        printf("请求失败: %s", reason);
        free(reason);
        rtn = 0;
    }
    
    My_Unlock();
    return rtn;
}

int Friends_Srv_SendAdd(const char *fname)
{
    int rtn;
    
    // 构建二进制消息
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：uid, fname
    pack_uint32(body, gl_uid, &offset);
    pack_string(body, fname, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_ADD_FRIEND, body, offset);
    
    if (send(sock_fd, &msg, MSG_LEN, 0) < 0)
    {
        perror("send: 请求服务器失败");
        return 0;
    }
    
    My_Lock();
    
    // 解析二进制消息
    binary_msg_t resp_msg;
    parse_binary_msg((uint8_t *)massage, &resp_msg);
    
    offset = 0;
    int res = unpack_uint32(resp_msg.body, &offset);
    if (res)
    {
        printf("好友请求发送成功!");
        getchar();
        rtn = 1;
    }
    else
    {
        char *reason = unpack_string(resp_msg.body, &offset);
        printf("请求失败: %s", reason);
        free(reason);
        getchar();
        rtn = 0;
    }
    
    My_Unlock();
    return rtn;
}

int Friends_Srv_SendDel(friends_t *f)
{
    int rtn;
    
    // 构建二进制消息
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：uid, fname
    pack_uint32(body, gl_uid, &offset);
    pack_string(body, f->name, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_DEL_FRIEND, body, offset);
    
    if (send(sock_fd, &msg, MSG_LEN, 0) < 0)
    {
        perror("send: 请求服务器失败");
        return 0;
    }
    
    My_Lock();
    
    // 解析二进制消息
    binary_msg_t resp_msg;
    parse_binary_msg((uint8_t *)massage, &resp_msg);
    
    offset = 0;
    int res = unpack_uint32(resp_msg.body, &offset);
    if (res)
    {
        List_FreeNode(FriendsList, f, friends_t)
            printf("好友删除成功!");
        getchar();
        rtn = 1;
    }
    else
    {
        char *reason = unpack_string(resp_msg.body, &offset);
        printf("删除失败: %s", reason);
        free(reason);
        getchar();
        rtn = 0;
    }
    
    My_Unlock();
    return rtn;
}

int Friends_Srv_RecvAdd(const char *msg_data)
{
    friends_t *newNode;
    
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    size_t offset = 0;
    int newUid = unpack_uint32(msg.body, &offset);
    char *name_str = unpack_string(msg.body, &offset);
    int sex = unpack_uint32(msg.body, &offset);
    int is_vip = unpack_uint32(msg.body, &offset);
    int is_follow = unpack_uint32(msg.body, &offset);
    int is_online = unpack_uint32(msg.body, &offset);
    int state = unpack_uint32(msg.body, &offset);
    
    // 确保FriendsList已经初始化
    if (FriendsList == NULL)
    {
        List_Init(FriendsList, friends_t);
    }
    
    // 检查好友列表中是否已存在该用户
    friends_t *curPos;
    List_ForEach(FriendsList, curPos)
    {
        if (curPos->uid == newUid)
        {
            // 好友已存在，更新状态即可
            curPos->is_online = is_online;
            
            // 如果好友状态为1（已同意），则更新状态
            if (state == 1)
            {
                curPos->state = 1;
            }
            
            free(name_str);
            return 1;
        }
    }
    
    // 好友列表中不存在该用户，添加新好友
    newNode = (friends_t *)malloc(sizeof(friends_t));
    newNode->uid = newUid;
    strcpy(newNode->name, name_str);
    strcpy(newNode->remark, name_str); // 初始备注为好友原名称
    free(name_str);
    
    newNode->sex = sex;
    newNode->is_vip = is_vip;
    newNode->is_follow = is_follow;
    newNode->is_online = is_online;
    newNode->state = state;
    
    newNode->NewMsgNum = 0;
    newNode->next = NULL;
    List_AddHead(FriendsList, newNode);
    
    // 只有当状态为0时，才显示好友申请提示
    if (newNode->state == 0)
        printf("\n%s请求添加你为好友\n", newNode->name);
    return 1;
}

int Friends_Srv_Apply(int uid, int fuid, int is_agree)
{
    // 构建二进制消息
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：uid, fuid, is_agree
    pack_uint32(body, uid, &offset);
    pack_uint32(body, fuid, &offset);
    pack_uint32(body, is_agree, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_FRIEND_APPLY, body, offset);
    
    if (send(sock_fd, &msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
        return 0;
    }
    
    return 1;
}

// 处理好友申请的反馈
int Friends_Srv_ApplyRes(const char *msg_data)
{
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    // 检查消息类型
    if (msg.header.type == 'A')
    {
        // 处理好友同意申请的情况
        size_t offset = 0;
        int newUid = unpack_uint32(msg.body, &offset);
        char *name_str = unpack_string(msg.body, &offset);
        
        if (name_str != NULL)
        {
            printf("\n%s 同意了你的好友请求\n", name_str);
            free(name_str);
        }
        
        // 调用Friends_Srv_RecvAdd来添加好友
        Friends_Srv_RecvAdd(msg_data);
        return 1;
    }
    else if (msg.header.type == 'a')
    {
        // 处理拒绝好友申请的情况
        size_t offset = 0;
        char *fname_str = unpack_string(msg.body, &offset);
        if (fname_str != NULL)
        {
            printf("\n%s 拒绝了你的好友请求\n", fname_str);
            free(fname_str);
        }
        return 1;
    }
    
    return 1;
}

// 修改好友备注
int Friends_Srv_UpdateRemark(int uid, const char *remark)
{
    friends_t *curPos;
    List_ForEach(FriendsList, curPos)
    {
        if (curPos->uid == uid)
        {
            strcpy(curPos->remark, remark);
            return 1;
        }
    }
    return 0;
}
