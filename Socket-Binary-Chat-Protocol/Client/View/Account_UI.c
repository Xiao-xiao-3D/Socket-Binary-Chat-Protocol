
#include <stdio.h>
#include "./Account_UI.h"
#include "../Common/Common.h"
#include "../Service/Account_Srv.h"

extern char login_name[30];
int Account_UI_SignIn()
{
    printf(
        "\e[33m==============================\e[0m\n"
        "\e[33m*********注册新的账户*********\e[0m\n"
        "\e[33m==============================\e[0m\n");
    char name[30], password[30];
    int sex;
    printf("\e[33m请输入要注册的昵称:\e[0m");
    scanf("%30s", name);
    ffflush();
    while (1)
    {
        printf("\e[33m请输入性别男/女(0/1):\e[0m");
        scanf("%30s", password); // 暂借password数组
        ffflush();
        if (strcmp(password, "0") == 0)
        {
            sex = 0; // 0代表女
            break;
        }
        else if (strcmp(password, "1") == 0)
        {
            sex = 1; // 1代表男
            break;
        }
        else
        {
            printf("\e[31m请输入正确的性别(0/1)\e[0m\n");
        }
    }
    printf("\e[33m请输入密码:\e[0m");
    scanf("%s", password);
    ffflush();
    return Account_Srv_SignIn(name, sex, password);
}

int Account_UI_Login()
{
    printf(
        "\e[33m==============================\e[0m\n"
        "\e[33m*********登录已有账户*********\e[0m\n"
        "\e[33m==============================\e[0m\n");
    char name[30], password[30];
    printf("\e[33m请输入昵称:\e[0m");
    scanf("%s", name);
    ffflush();
    printf("\e[33m请输入密码:\e[0m");
    scanf("%s", password);
    ffflush();
    strcpy(login_name, name);
    return Account_Srv_Login(name, password);
}

void Account_UI_Exit()
{
    printf("\e[33m期待您的再次使用\e[0m\n");
}
