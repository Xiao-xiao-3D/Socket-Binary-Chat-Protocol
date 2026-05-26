/**
 * @file Connect.c
 * @brief 连接管理实现文件
 * @details 实现了服务器的socket连接管理，包括连接初始化、客户端连接处理和消息分发
 */

#include <stdio.h>      
#include <stdlib.h>     
#include <string.h>     
#include <pthread.h>   
#include <unistd.h>     
#include "./Connect.h"    
#include "./Account_Srv.h"  
#include "./Friends_Srv.h" 
#include "./Chat_Srv.h"     
#include "./Group_Srv.h"    
#include "../Common/BinaryProtocol.h" 
#include "../Common/List.h"      
#include "../Persistence/Friends_Persist.h"  

#define LISTEN_NUM 12   // 连接请求队列长度
#define MSG_LEN 1024     // 消息长度

/**
 * @brief 在线用户列表
 * @details 存储所有在线用户的信息，使用链表结构
 */
online_t *OnlineList = NULL;

/**
 * @brief 客户端线程处理函数
 * @param arg 客户端文件描述符，作为void*传递
 * @return void* 线程返回值，始终为NULL
 * @details 处理客户端连接，接收并分发消息
 */
void *thread(void *arg)
{
    char buf[MSG_LEN];          
    int ret, recv_len;          
    binary_msg_t msg;          
    int client_fd = (int)(long)arg;  
    
    while (1)  
    {
        recv_len = 0;  
        
        // 循环接收完整消息，直到接收满MSG_LEN字节
        while (recv_len < MSG_LEN)
        {
            ret = 0; 
            if ((ret = recv(client_fd, buf + recv_len, MSG_LEN - recv_len, 0)) <= 0)
            {
                // 接收失败或客户端断开连接
                int uid = Account_Srv_ChIsOnline(-1, 0, client_fd);  // 查找断开连接的用户ID
                if (uid != -1)
                {
                    Account_Srv_SendIsOnline(uid, 0);  // 发送用户下线通知
                }
                perror("recv");  
                return NULL;  // 退出线程
            }
          
            recv_len += ret;
        }
        
        // 解析二进制消息，验证校验和
        if (parse_binary_msg((uint8_t *)buf, &msg) < 0) {
            printf("消息校验失败\n");  
            continue;
        }
        
        // 根据消息类型分发到不同的服务处理函数
        switch (msg.header.type)
        {
        case 'L':
            // 登录消息
            Account_Srv_Login(client_fd, buf);
            break;
        case 'S':
            // 注册消息
            Account_Srv_SignIn(client_fd, buf);
            break;
        case 'A':
            // 添加好友消息
            Friends_Srv_Add(client_fd, buf);
            break;
        case 'D':
            // 删除好友消息
            Friends_Srv_Del(client_fd, buf);
            break;
        case 'G':
            // 获取好友列表消息
            Friends_Srv_GetList(client_fd, buf);
            break;
        case 'g':
            // 获取群列表消息
            Group_Srv_GetList(client_fd, buf);
            break;
        case 'P':
            // 好友私聊消息
            Chat_Srv_Private(client_fd, buf);
            break;
        case 'p':
            // 群组群聊消息
            Chat_Srv_Group(client_fd, buf);
            break;
        case 'F':
            // 文件传输消息
            Chat_Srv_File(buf);
            break;
        case 'O':
            // 注销消息
            Account_Srv_Out(client_fd, buf);
            break;
        case 'a':
            // 处理好友申请消息
            Friends_Srv_Apply(client_fd, buf);
            break;
        case 'c':
            // 创建群组消息
            Group_Srv_Create(client_fd, buf);
            break;
        case 'M':
            // 添加群成员消息
            Group_Srv_AddMember(client_fd, buf);
            break;
        case 'm':
            // 获取群成员消息
            Group_Srv_ShowMember(client_fd, buf);
            break;
        case 'd':
            // 移除群成员消息
            Group_Srv_RemoveMember(client_fd, buf);
            break;
        case 'Q':
            // 退群或解散群消息
            Group_Srv_Quit(client_fd, buf);
            break;
        case 'N':
            // 修改群名称消息
            Group_Srv_UpdateName(client_fd, buf);
            break;
        case 'E':
            // 获取私聊历史记录消息
            Chat_Srv_SendPrivateRes(client_fd, buf);
            break;
        }
    }
    return NULL;  // 线程结束（理论上不会执行到这里）
}

/**
 * @brief 创建并保持socket连接
 * @param port 服务器监听端口
 * @return void
 * @details 初始化socket，绑定端口，监听连接请求，并为每个客户端创建新线程处理
 */
void Connect(int port)
{
    int sock_fd;                
    int client_fd;              
    int len;                    
    int optval;                 
    struct sockaddr_in serv_addr, client_addr;  
    List_Init(OnlineList, online_t);  
    
    len = sizeof(struct sockaddr_in);  
    memset(&serv_addr, 0, len);       
    memset(&client_addr, 0, len);      
    
    serv_addr.sin_family = AF_INET;               
    serv_addr.sin_port = htons(port);              
    serv_addr.sin_addr.s_addr = htonl(INADDR_ANY); 
    
    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0)
    {
        perror("socket");  
        exit(0);           
    }
    optval = 1;
    if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, (void *)&optval, sizeof(int)) < 0)
    {
        perror("socksetopt");  
        exit(0);              
    }
    
    if (bind(sock_fd, (struct sockaddr *)&serv_addr, len) < 0)
    {
        perror("bind");  
        exit(0);         
    }
    
    if (listen(sock_fd, LISTEN_NUM) < 0)
    {
        perror("listen"); 
        exit(0);         
    }
    
    printf("服务器启动成功！\n");  
    
    while (1)  
    {
        
        client_fd = accept(sock_fd, (struct sockaddr *)&client_addr, (socklen_t *)&len);
        if (client_fd < 0)
        {
            perror("accept");  
            exit(0);          
        }
        
        pthread_t thid; 

        pthread_create(&thid, NULL, thread, (void *)(long)client_fd);
    }
}
