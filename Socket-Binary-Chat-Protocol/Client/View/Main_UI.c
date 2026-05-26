
#include <stdio.h>
#include "./Main_UI.h"
#include "./Account_UI.h"
#include "./Friends_UI.h"
#include "./Chat_UI.h"
#include "./Group_UI.h"
#include "../Service/Account_Srv.h"
#include "../Service/Friends_Srv.h"
#include "../Service/Chat_Srv.h"
#include "../Service/Group_Srv.h"
extern int gl_uid;
char login_name[30]; // 登录用户名
void Main_UI_Hello()
{
    int choice;
    do
    {
        if (gl_uid > 0)
        {
            Main_UI_Menu();
        }
        system("clear");
        printf(
            "\e[33m==============================\e[0m\n"
            "\e[33m*********LYX网络聊天室********\e[0m\n"
            "\e[33m==============================\e[0m\n");
    printf(
        "\e[37m请选择您要进行的操作:\e[0m\n"
        "\t\e[33m1.登录账户\e[0m\n"
        "\t\e[33m2.注册账户\e[0m\n"
        "\t\e[33m3.退出系统\e[0m\n"
        "\e[37m请输入操作序号:\e[0m");
        
        scanf("%d", &choice);
        ffflush();
        switch (choice)
        {
        case 1:
            gl_uid = Account_UI_Login();
            break;
        case 2:
            Account_UI_SignIn();
            break;
        case 3:
            Account_UI_Exit();
            return;
            break;
        default:
            printf("\e[31m请输入正确的操作序号！\e[0m\n");
            break;
        }
    } while (1);
}

void Main_UI_Menu()
{
    Chat_Srv_InitList();
    Friends_Srv_GetList();
    Group_Srv_GetList();
    char choice;
    do
    {
        system("clear");
        printf("\e[33m当前用户：%s\e[0m\n", login_name);
        Friends_UI_ShowList();
        Group_UI_ShowList();
        Friends_UI_ShowApply();
        printf("\e[33m------------------会话管理-----------------\e[0m\n");
        printf("\e[37m1.私聊会话|2.群聊会话|6.创建群聊|8.注销登录\e[0m\n");
        printf("\e[33m------------------好友管理-----------------\e[0m\n");
        printf("\e[37m3.处理申请|4.添加好友|5.删除好友|7.备注好友\e[0m\n");
        printf("\e[33m-------------------------------------------\e[0m\n"
               "\e[33m请选择操作:\e[0m");
        
        scanf("%c", &choice);
        if (choice == '\n')
            continue;
        ffflush();
        switch (choice)
        {
        case '1':
            Chat_UI_Private();
            break;
        case '2':
            Chat_UI_Group();
            break;
        case '3':
            Friends_UI_Apply();
            break;
        case '4':
            Friends_UI_Add();
            break;
        case '5':
            Friends_UI_Del();
            break;
        case '6':
            Group_UI_Create();
            break;
        case '7':
            Friends_UI_UpdateRemark();
            break;
        case '8':
            Account_Srv_Out();
            break;
        }
    } while (choice != '8');
}
