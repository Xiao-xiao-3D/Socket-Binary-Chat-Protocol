
#include <stdio.h>
#include "Friends_UI.h"
#include "./Account_UI.h"
#include "../Service/Friends_Srv.h"
#include "../Common/List.h"

extern friends_t *FriendsList;
extern int PriMsgNum;
extern int gl_uid;
int f_num = 0, online_num = 0, a_num = 0;
void Friends_UI_ShowList()
{
    friends_t *curPos = NULL;
    printf("\e[33m▶ 好友列表(%d/%d)\e[0m\n", online_num, f_num);
    f_num = online_num = 0;
    char *is_online[2] = {"\e[37m●\e[0m", "\e[33m●\e[0m"};
    char *is_vip[2] = {"", "\e[33m"};
    char *sex[2] = {"\e[37m♀\e[0m", "\e[37m♂\e[0m"};
    char *is_follow[2] = {"", "\e[33m♥\e[0m"};
    char is_msg[2][20] = {"", ""};
    List_ForEach(FriendsList, curPos)
    {
        if (curPos->state != 1)
        {
            a_num++;
            continue;
        }
        f_num++;
        if (curPos->is_online)
            online_num++;
        // 如果备注和原名称不同，则在括号里显示原名称
        char original_name[40] = "";
        if (strcmp(curPos->remark, curPos->name) != 0)
        {
            sprintf(original_name, " (%s)", curPos->name);
        }
        sprintf(is_msg[0], "(\e[31m%d\e[0m)", curPos->NewMsgNum);
        printf("   %s %s%s%s\e[0m %s %s %s\n",
               is_online[curPos->is_online],
               is_vip[curPos->is_vip],
               curPos->remark, original_name,
               sex[curPos->sex],
               is_follow[curPos->is_follow],
               is_msg[(curPos->NewMsgNum == 0)]);
    }
}
void Friends_UI_ShowApply()
{
    // 打印群聊列表
    printf("\e[33m▶ 申请列表(%d)\e[0m\n", a_num);
    a_num = 0;
    friends_t *curPos;
    List_ForEach(FriendsList, curPos)
    {
        if (curPos->state != 0 || curPos->uid == gl_uid)
            continue;
        printf("   \e[37m%s\e[0m 申请加你为好友\n", curPos->name);
    }
}

void Friends_UI_Add()
{
    char fname[30];
    printf("\e[33m请输入待添加的好友名:\e[0m");
    scanf("%30s", fname);
    ffflush();
    friends_t *f;
    List_ForEach(FriendsList, f)
    {
        if (strcmp(f->name, fname) == 0)
        {
            printf("\e[37m%s 已经是你的好友了.\e[0m", fname);
            getchar();
            return;
        }
    }
    Friends_Srv_SendAdd(fname);
}

void Friends_UI_Del()
{
    char fname[30];
    printf("\e[33m请输入待删除的好友名:\e[0m");
    scanf("%30s", fname);
    ffflush();
    friends_t *f;
    List_ForEach(FriendsList, f)
    {
        if (strcmp(f->name, fname) == 0)
        {
            Friends_Srv_SendDel(f);
            return;
        }
    }
    printf("\e[37m该用户不是你的好友!\e[0m\n");
}

void Friends_UI_Apply()
{
    friends_t *f, *next_f;
    char choice;
    
    // 遍历申请列表
    f = FriendsList->next;
    while (f != NULL)
    {
        next_f = f->next; // 保存下一个节点，因为当前节点可能会被删除
        
        if (f->state != 0)
        {
            f = next_f;
            continue;
        }
        
        printf("\e[33m是否同意 %s 的好友请求?\n请输入:(y/n 其他返回)\e[0m", f->name);
        scanf(" %c", &choice); // 注意：在%c前加空格，跳过前导空白字符
        ffflush();
        
        if (choice == 'y')
        {
            // 同意好友请求
            Friends_Srv_Apply(f->uid, gl_uid, 1);
            // 将好友状态更新为1，这样它就不会再出现在申请列表中
            f->state = 1;
        }
        else if (choice == 'n')
        {
            // 拒绝好友请求
            Friends_Srv_Apply(f->uid, gl_uid, 0);
            // 从好友列表中删除该申请记录
            List_FreeNode(FriendsList, f, friends_t);
        }
        
        f = next_f;
    }
}

// 修改好友备注
void Friends_UI_UpdateRemark()
{
    char choice[10];
    int index = 0;
    int target_index = 0;
    friends_t *curPos = NULL;
    friends_t *target_friend = NULL;
    char new_remark[30];
    
    // 显示好友列表，让用户选择要修改备注的好友
    printf("\n\e[33m请选择要修改备注的好友：\e[0m\n");
    index = 1;
    List_ForEach(FriendsList, curPos)
    {
        if (curPos->state != 1)
            continue;
        printf("\e[37m%d. %s\e[0m\n", index, curPos->remark);
        index++;
    }
    
    // 输入选择
    printf("\n\e[33m请输入好友编号：\e[0m");
    scanf("%s", choice);
    target_index = atoi(choice);
    
    // 查找目标好友
    index = 1;
    List_ForEach(FriendsList, curPos)
    {
        if (curPos->state != 1)
            continue;
        if (index == target_index)
        {
            target_friend = curPos;
            break;
        }
        index++;
    }
    
    if (target_friend == NULL)
    {
        printf("\n\e[37m好友不存在！\e[0m\n");
        getchar();
        return;
    }
    
    // 输入新的备注
    printf("\n\e[33m请输入新的备注：\e[0m");
    scanf("%30s", new_remark);
    ffflush();
    
    // 修改备注
    if (Friends_Srv_UpdateRemark(target_friend->uid, new_remark))
    {
        printf("\n\e[33m备注修改成功！\e[0m\n");
        getchar();
    }
    else
    {
        printf("\n\e[31m备注修改失败！\e[0m\n");
        getchar();
    }
}
