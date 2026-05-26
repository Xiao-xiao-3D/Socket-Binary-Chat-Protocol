
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <libgen.h>
#include <sys/stat.h>
#include "./Connect.h"
#include "./Chat_Srv.h"
#include "../Common/BinaryProtocol.h"
#include "../Common/List.h"
#include "../Service/Friends_Srv.h"
#include "../Service/Group_Srv.h"
#define MSG_LEN 1024
extern int gl_uid;
extern int sock_fd;
extern friends_t *FriendsList;
extern group_t *GroupList;
private_msg_t *PriMsgList;
group_msg_t *GroMsgList;
int Chat_Srv_RecvFile(const char *msg_data)
{
    char code_out[650], buf[900];
    memset(buf, 0, sizeof(buf));
    char filename[100] = "RecvFile/";
    
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    size_t offset = 0;
    int uid = unpack_uint32(msg.body, &offset);
    int fuid = unpack_uint32(msg.body, &offset);
    char *filename_str = unpack_string(msg.body, &offset);
    int size = unpack_uint32(msg.body, &offset);
    char *con_str = unpack_string(msg.body, &offset);
    
    strcat(filename, filename_str);
    free(filename_str);
    
    int fd = open(filename, O_WRONLY | O_CREAT | O_APPEND, S_IRUSR | S_IWUSR);
    if (fd == -1)
    {
        perror("open");
        free(con_str);
        return 0;
    }
    
    strcat(buf, con_str);
    free(con_str);
    
    // base64解码并写入缓冲区
    base64_decodestate state_in;
    base64_init_decodestate(&state_in);
    base64_decode_block(buf, strlen(buf), code_out, &state_in);
    if (write(fd, code_out, size) != size)
    {
        perror("write");
        close(fd);
        return 0;
    }
    if (size < 650 - 2)
    {
        friends_t *f;
        List_ForEach(FriendsList, f)
        {
            if (f->uid == uid)
            {
                printf("\n%s 发来一个文件,已保存至./RecvFile/%s\n",
                       f->name, basename(filename));
                break;
            }
        }
    }
    close(fd);
    return 0;
}
int Chat_Srv_SendFile(const char *filename, int fuid)
{
    char buf[650], code_out[900], code_end[5];
    int fd, size;
    base64_encodestate state_in;
    if ((fd = open(filename, O_RDONLY)) == -1)
    {
        printf("文件不存在或无读取权限");
        return 0;
    }
    while (1)
    {
        memset(buf, 0, sizeof(buf));
        size = read(fd, buf, sizeof(buf) - 2);
        // 650 - 2 刚好是24的整数倍 转码清晰
        base64_init_encodestate(&state_in);
        memset(code_out, 0, sizeof(code_out));
        base64_encode_block(buf, size, code_out, &state_in);
        if (state_in.step != step_A)
        {
            // 如果不是base64编码
            memset(code_end, 0, sizeof(code_end));
            base64_encode_blockend(code_end, &state_in);
            strcat(code_out, code_end);
        }
        // step_A代表刚好转成base64时不需要补位
        
        // 构建二进制消息
        binary_msg_t msg;
        uint8_t body[MSG_LEN - sizeof(msg_header_t)];
        size_t offset = 0;
        
        // 打包消息体：uid, fuid, filename, size, con
        pack_uint32(body, gl_uid, &offset);
        pack_uint32(body, fuid, &offset);
        pack_string(body, basename((char *)filename), &offset);
        pack_uint32(body, size, &offset);
        pack_string(body, code_out, &offset);
        
        // 构建完整消息
        build_binary_msg(&msg, MSG_TYPE_FILE_TRANSFER, body, offset);
        
        int ret;
        if ((ret = send(sock_fd, &msg, MSG_LEN, 0)) <= 0)
        {
            perror("send");
            return 0;
        }
        if (size < (int)sizeof(buf) - 2)
            break;
    }
    close(fd);
    return 1;
}
void Chat_Srv_InitList()
{
    List_Init(PriMsgList, private_msg_t);
    List_Init(GroMsgList, group_msg_t);
}
void Chat_Srv_RecvPrivate(const char *msg_data)
{
    private_msg_t *NewMsg = (private_msg_t *)malloc(sizeof(private_msg_t));
    
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    size_t offset = 0;
    NewMsg->from_uid = unpack_uint32(msg.body, &offset);
    char *msg_str = unpack_string(msg.body, &offset);
    char *time_str = unpack_string(msg.body, &offset);
    
    strcpy(NewMsg->msg, msg_str);
    strcpy(NewMsg->time, time_str);
    
    free(msg_str);
    free(time_str);
    
    friends_t *f;
    List_ForEach(FriendsList, f)
    {
        if (f->uid == NewMsg->from_uid)
        {
            // 使用好友的备注而不是原名称
            strcpy(NewMsg->name, f->remark);
            (f->NewMsgNum)++;
        }
    }
    NewMsg->next = NULL;
    
    private_msg_t *curPos;
    List_AddTail(PriMsgList, curPos, NewMsg);
    printf("\n%s 发来一条消息\n", NewMsg->name);
}

void Chat_Srv_RecvGroup(const char *msg_data)
{
    group_msg_t *NewMsg = 
        (group_msg_t *)malloc(sizeof(group_msg_t));
    
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    size_t offset = 0;
    NewMsg->from_uid = unpack_uint32(msg.body, &offset);
    NewMsg->gid = unpack_uint32(msg.body, &offset);
    char *msg_str = unpack_string(msg.body, &offset);
    char *time_str = unpack_string(msg.body, &offset);
    char *uname_str = unpack_string(msg.body, &offset);
    
    strcpy(NewMsg->msg, msg_str);
    strcpy(NewMsg->time, time_str);
    strcpy(NewMsg->uname, uname_str);
    
    free(msg_str);
    free(time_str);
    free(uname_str);
    
    group_t *g;
    List_ForEach(GroupList, g)
    {
        if (g->gid == NewMsg->gid)
        {
            strcpy(NewMsg->gname, g->name);
            (g->NewMsgNum)++;
        }
    }
    NewMsg->next = NULL;
    
    group_msg_t *curPos;
    List_AddTail(GroMsgList, curPos, NewMsg);
    printf("\n群聊 %s 有一条新消息\n", NewMsg->gname);
}

int Chat_Srv_SendPrivate(int to_uid, const char *msg)
{
    int rtn = 1;
    private_msg_t *NewMsg = 
        (private_msg_t *)malloc(sizeof(private_msg_t));
    user_date_t Srvdate = DateNow();
    user_time_t Srvtime = TimeNow();
    char Srvdatetime[25];
    sprintf(Srvdatetime, "%04d-%02d-%02d %02d:%02d:%02d",
            Srvdate.year, Srvdate.month, Srvdate.day,
            Srvtime.hour, Srvtime.minute, Srvtime.second);
    strcpy(NewMsg->time, Srvdatetime);
    NewMsg->from_uid = gl_uid;
    strcpy(NewMsg->msg, msg);
    NewMsg->next = NULL;
    private_msg_t *m;
    List_AddTail(PriMsgList, m, NewMsg);
    
    // 构建二进制消息
    binary_msg_t binary_msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：from_uid, to_uid, msg
    pack_uint32(body, gl_uid, &offset);
    pack_uint32(body, to_uid, &offset);
    pack_string(body, msg, &offset);
    
    // 构建完整消息
    build_binary_msg(&binary_msg, MSG_TYPE_PRIVATE_CHAT, body, offset);
    
    if (send(sock_fd, &binary_msg, MSG_LEN, 0) <= 0)
    {
        printf("服务器失去响应\n");
        rtn = 0;
    }
    
    return rtn;
}
int Chat_Srv_SendGroup(int to_gid, const char *msg)
{
    int rtn = 1;
    group_msg_t *NewMsg = 
        (group_msg_t *)malloc(sizeof(group_msg_t));
    NewMsg->gid = to_gid;
    user_date_t Srvdate = DateNow();
    user_time_t Srvtime = TimeNow();
    char Srvdatetime[25];
    sprintf(Srvdatetime, "%04d-%02d-%02d %02d:%02d:%02d",
            Srvdate.year, Srvdate.month, Srvdate.day,
            Srvtime.hour, Srvtime.minute, Srvtime.second);
    strcpy(NewMsg->time, Srvdatetime);
    NewMsg->from_uid = gl_uid;
    strcpy(NewMsg->msg, msg);
    NewMsg->next = NULL;
    group_msg_t *m;
    List_AddTail(GroMsgList, m, NewMsg);
    
    // 构建二进制消息
    binary_msg_t binary_msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：from_uid, to_gid, msg
    pack_uint32(body, gl_uid, &offset);
    pack_uint32(body, to_gid, &offset);
    pack_string(body, msg, &offset);
    
    // 构建完整消息
    build_binary_msg(&binary_msg, MSG_TYPE_GROUP_CHAT, body, offset);
    
    if (send(sock_fd, &binary_msg, MSG_LEN, 0) <= 0)
    {
        printf("服务器失去响应\n");
        rtn = 0;
    }
    
    return rtn;
}
void Chat_Srv_ShowPrivateRec(const char *msg_data)
{
    private_msg_t *NewMsg = (private_msg_t *)malloc(sizeof(private_msg_t));
    
    // 解析二进制消息
    binary_msg_t msg;
    parse_binary_msg((uint8_t *)msg_data, &msg);
    
    size_t offset = 0;
    NewMsg->from_uid = unpack_uint32(msg.body, &offset);
    char *msg_str = unpack_string(msg.body, &offset);
    char *time_str = unpack_string(msg.body, &offset);
    
    strcpy(NewMsg->msg, msg_str);
    strcpy(NewMsg->time, time_str);
    
    free(msg_str);
    free(time_str);
    
    friends_t *f;
    List_ForEach(FriendsList, f)
    {
        if (f->uid == NewMsg->from_uid)
        {
            // 使用好友的备注而不是原名称
            strcpy(NewMsg->name, f->remark);
            (f->NewMsgNum)++;
        }
    }
    NewMsg->next = NULL;
    
    if (NewMsg->from_uid == gl_uid)
    {
        printf("\t\e[32m%s\e[0m ", NewMsg->time);
        printf("我\n");
        printf("\t  \e[1m%s\e[0m\n", NewMsg->msg);
    }
    else
    {
        printf("\t\e[31m%s\e[0m ", NewMsg->time);
        printf("%s\n", NewMsg->name);
        printf("\t  \e[1m%s\e[0m\n", NewMsg->msg);
    }
}
void Chat_Srv_GetPrivateRec(int fuid)
{
    // 构建二进制消息
    binary_msg_t binary_msg;
    uint8_t body[MSG_LEN - sizeof(msg_header_t)];
    size_t offset = 0;
    
    // 打包消息体：uid, fuid
    pack_uint32(body, gl_uid, &offset);
    pack_uint32(body, fuid, &offset);
    
    // 构建完整消息
    build_binary_msg(&binary_msg, MSG_TYPE_GET_PRIVATE_HISTORY, body, offset);
    
    if (send(sock_fd, &binary_msg, MSG_LEN, 0) <= 0)
    {
        printf("服务器失去响应\n");
    }
    
    system("clear");
    sleep(1);
}
