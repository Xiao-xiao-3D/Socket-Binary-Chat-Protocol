
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sys/socket.h>
#include "./Group_Srv.h"
#include "./Friends_Srv.h"
#include "../Common/BinaryProtocol.h"
#include "../Common/Common.h"
#include "../Common/List.h"
#define MSG_LEN 1024

extern int gl_uid;
extern int sock_fd;
extern int my_mutex;
extern char massage[1024];
extern friends_t *FriendsList;
extern group_t *curGroup;
group_t *GroupList;

int Group_Srv_Create(const char *gname)
{
    int rtn = 0;
    
    // 构建二进制消息
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：gname, uid
    pack_string(body, gname, &offset);
    pack_uint32(body, gl_uid, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_CREATE_GROUP, body, offset);
    
    if (send(sock_fd, &msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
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
        printf("群创建成功!");
        getchar();
        rtn = 1;
    }
    else
    {
        char *reason = unpack_string(resp_msg.body, &offset);
        printf("创建失败 :%s ", reason);
        free(reason);
        getchar();
        rtn = 0;
    }
    
    My_Unlock();
    return rtn;
}
int Group_Srv_GetList()
{
    int rtn;
    if (NULL != GroupList)
    {
        List_Destroy(GroupList, group_t);
    }
    List_Init(GroupList, group_t);
    
    // 构建二进制消息
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：uid
    pack_uint32(body, gl_uid, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_GET_GROUP_LIST, body, offset);
    
    if (send(sock_fd, &msg, MSG_LEN, 0) < 0)
    {
        perror("send: 请求服务器失败");
        return 0;
    }
    
    group_t *newNode = NULL;
    while (1)
    {
        // pthread_mutex_lock(&mutex);
        My_Lock();
        
        // 解析二进制消息
        binary_msg_t resp_msg;
        parse_binary_msg((uint8_t *)massage, &resp_msg);
        
        offset = 0;
        int gid = unpack_uint32(resp_msg.body, &offset);
        if (gid == 0)
        {
            My_Unlock();
            // pthread_mutex_unlock(&mutex);
            break;
        }
        
        newNode = (group_t *)malloc(sizeof(group_t));
        newNode->gid = gid;
        
        char *name_str = unpack_string(resp_msg.body, &offset);
        strcpy(newNode->name, name_str);
        free(name_str);
        
        newNode->owner = unpack_uint32(resp_msg.body, &offset);
        newNode->num = unpack_uint32(resp_msg.body, &offset);
        
        newNode->next = NULL;
        List_AddHead(GroupList, newNode);
        My_Unlock();
        // pthread_mutex_unlock(&mutex);
    }
    // pthread_mutex_lock(&mutex);
    My_Lock();
    
    // 解析二进制消息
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
    // pthread_mutex_unlock(&mutex);
    return rtn;
}
int Group_Srv_AddMember(int gid, int uid)
{
    // 构建二进制消息
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：gid, uid
    pack_uint32(body, gid, &offset);
    pack_uint32(body, uid, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_ADD_GROUP_MEMBER, body, offset);
    
    if (send(sock_fd, &msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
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
        printf("邀请成功!");
        getchar();
    }
    else
    {
        printf("邀请失败,该成员已在当前群聊中!");
        getchar();
    }
    
    My_Unlock();
    return 1;
}
void Group_Srv_Join(const char *msg_data)
{
    group_t *newNode =
        (group_t *)malloc(sizeof(group_t));
    
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    size_t offset = 0;
    newNode->gid = unpack_uint32(msg.body, &offset);
    
    char *name_str = unpack_string(msg.body, &offset);
    strcpy(newNode->name, name_str);
    free(name_str);
    
    newNode->owner = unpack_uint32(msg.body, &offset);
    newNode->num = unpack_uint32(msg.body, &offset);
    
    newNode->NewMsgNum = 0;
    newNode->next = NULL;
    List_AddHead(GroupList, newNode);
    if (newNode->owner == gl_uid)
        return;
    friends_t *f;
    List_ForEach(FriendsList, f)
    {
        if (newNode->owner == f->uid)
        {
            printf("\n%s 邀请你加入了群聊 %s\n", f->name, newNode->name);
            return;
        }
    }
}

void Group_Srv_ShowMember(const char *msg_data)
{
    friends_t GroupMember;
    
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    size_t offset = 0;
    
    char *name_str = unpack_string(msg.body, &offset);
    strcpy(GroupMember.name, name_str);
    free(name_str);
    
    GroupMember.sex = unpack_uint32(msg.body, &offset);
    GroupMember.is_online = unpack_uint32(msg.body, &offset);
    GroupMember.is_vip = unpack_uint32(msg.body, &offset);
    int permission = unpack_uint32(msg.body, &offset);
    
    char *is_online[2] = {"●", "\e[32m●\e[0m"};
    char *is_vip[2] = {"", "\e[31m"};
    char *sex[2] = {"\e[35m♀\e[0m", "\e[36m♂\e[0m"};
    char *per[3] = {"", "[\e[32m管理员\e[0m]", "[\e[33m群主\e[0m]"};
    printf("   %s %s%s\e[0m %s %s\n",
           is_online[GroupMember.is_online],
           is_vip[GroupMember.is_vip],
           GroupMember.name, sex[GroupMember.sex],
           per[permission]);
}

void Group_Srv_GetMember(int gid)
{
    // 构建二进制消息
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：gid
    pack_uint32(body, gid, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_GET_GROUP_MEMBERS, body, offset);
    
    if (send(sock_fd, &msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
    }
}

void Group_Srv_Quit(group_t *curGroup)
{
    char choice[5];
    
    if (curGroup->owner == gl_uid)
    {
        // 解散群
        printf("您是群主,确认解散群聊 %s ?[yes/no]", curGroup->name);
    }
    else
    {
        printf("确认要退出群聊 %s ?[yes/no]", curGroup->name);
    }
    
    sgets(choice, 5);
    if (strcmp(choice, "yes") != 0)
    {
        return;
    }
    
    // 构建二进制消息
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：gid, do_type, uid(如果是退群)
    pack_uint32(body, curGroup->gid, &offset);
    
    if (curGroup->owner == gl_uid)
    {
        // 解散群
        pack_uint32(body, 1, &offset); // 1表示解散
    }
    else
    {
        // 退群
        pack_uint32(body, 0, &offset); // 0表示退群
        pack_uint32(body, gl_uid, &offset);
    }
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_QUIT_GROUP, body, offset);
    
    if (send(sock_fd, &msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
    }
    
    List_FreeNode(GroupList, curGroup, group_t);
    printf("操作成功！");
    getchar();
}

void Group_Srv_Delete(const char *msg_data)
{
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    size_t offset = 0;
    int gid = unpack_uint32(msg.body, &offset);
    
    group_t *g;
    List_ForEach(GroupList, g)
    {
        if (g->gid == gid)
        {
            printf("\n群主已将群聊 %s 解散!\n", g->name);
            List_FreeNode(GroupList, g, group_t);
            curGroup = NULL;
            return;
        }
    }
}

void Group_Srv_RemoveMember(group_t *curGroup, char *name)
{
    // 构建二进制消息
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：gid, name, owner
    pack_uint32(body, curGroup->gid, &offset);
    pack_string(body, name, &offset);
    pack_uint32(body, curGroup->owner, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_REMOVE_GROUP_MEMBER, body, offset);
    
    if (send(sock_fd, &msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
        return;
    }
    
    My_Lock();
    
    // 解析二进制响应
    binary_msg_t resp_msg;
    parse_binary_msg((uint8_t *)massage, &resp_msg);
    
    offset = 0;
    int res = unpack_uint32(resp_msg.body, &offset);
    if (res)
    {
        printf("删除成功!\n");
        getchar();
    }
    else
    {
        char *reason = unpack_string(resp_msg.body, &offset);
        printf("删除失败:%s\n", reason);
        free(reason);
        getchar();
    }
    
    My_Unlock();
    return;
}

// 修改群聊名称
int Group_Srv_UpdateName(int gid, const char *new_name)
{
    // 构建二进制消息
    binary_msg_t msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：gid, new_name, uid
    pack_uint32(body, gid, &offset);
    pack_string(body, new_name, &offset);
    pack_uint32(body, gl_uid, &offset);
    
    // 构建完整消息
    build_binary_msg(&msg, MSG_TYPE_UPDATE_GROUP_NAME, body, offset);
    
    if (send(sock_fd, &msg, MSG_LEN, 0) <= 0)
    {
        perror("send");
        return 0;
    }
    
    My_Lock();
    
    // 解析二进制响应
    binary_msg_t resp_msg;
    parse_binary_msg((uint8_t *)massage, &resp_msg);
    
    offset = 0;
    int res = unpack_uint32(resp_msg.body, &offset);
    if (res)
    {
        char *reason = unpack_string(resp_msg.body, &offset);
        printf("%s\n", reason);
        free(reason);
        getchar();
    }
    else
    {
        char *reason = unpack_string(resp_msg.body, &offset);
        printf("修改失败:%s\n", reason);
        free(reason);
        getchar();
    }
    
    My_Unlock();
    return res;
}
