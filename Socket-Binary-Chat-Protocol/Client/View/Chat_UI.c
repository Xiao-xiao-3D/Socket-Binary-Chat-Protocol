
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "./Group_UI.h"
#include "../Common/Common.h"
#include "../Common/List.h"
#include "../Service/Friends_Srv.h"
#include "../Service/Chat_Srv.h"
#include "../Service/Group_Srv.h"
extern int gl_uid;
extern friends_t *FriendsList;
extern group_t *GroupList;
extern private_msg_t *PriMsgList;
extern group_msg_t *GroMsgList;
group_t *curGroup = NULL;
void Chat_UI_Private()
{
    friends_t *curFriend = NULL;
    char msg[1000];
    char fname[30];
    friends_t *f;
    while (1)
    {
        printf("请输入好友用户名或备注:");
        scanf("%30s", fname);
        ffflush();
        List_ForEach(FriendsList, f)
        {
            // 匹配好友的原用户名或备注
            if (strcmp(f->name, fname) == 0 || strcmp(f->remark, fname) == 0)
            {
                curFriend = f;
            }
        }
        if (curFriend == NULL)
        {
            printf("%s 不是你的好友.", fname);
            getchar();
            return;
        }
        else
        {
            break;
        }
    }
    int this_msg_num;
    private_msg_t *m;
    do
    {
        system("clear");
        // 显示备注(原用户名)的格式
        char name_display[60];
        if (strcmp(curFriend->remark, curFriend->name) != 0) {
            // 如果备注和原用户名不同，显示"备注(原用户名)"
            sprintf(name_display, "%s(%s)", curFriend->remark, curFriend->name);
        } else {
            // 如果备注和原用户名相同，只显示备注
            strcpy(name_display, curFriend->remark);
        }
        printf("\e[33m---------------------------------------\e[0m\n"
               "\e[33m -                %s               -\e[0m\n"
               "\e[33m---------------------------------------\e[0m\n",
               name_display);
        this_msg_num = 0;
        List_ForEach(PriMsgList, m)
        {
            if (m->from_uid == curFriend->uid || m->from_uid == gl_uid)
            {
                this_msg_num++;
            }
        }

        List_ForEach(PriMsgList, m)
        {
            if (m->from_uid == curFriend->uid)
            {
                if (this_msg_num > 10)
                {
                    List_FreeNode(PriMsgList, m, private_msg_t);
                    this_msg_num--;
                }
                else
                {
                    printf("\t\e[33m%s\e[0m ", m->time);
                printf("\e[37m%s\e[0m\n", m->name);
                printf("\t  \e[37m%s\e[0m\n", m->msg);
                }
            }
            else if (m->from_uid == gl_uid)
            {
                if (this_msg_num > 10)
                {
                    List_FreeNode(PriMsgList, m, private_msg_t);
                    this_msg_num--;
                }
                else
                {
                    printf("\t\e[33m%s\e[0m ", m->time);
                printf("\e[37m我\e[0m\n");
                printf("\t  \e[37m%s\e[0m\n", m->msg);
                }
            }
        }
        printf("\e[33m---------------------------------------\e[0m\n"
               "\e[37m/r 返回上级| /f 发送文件| 回车 发送/刷新\e[0m\n"
               "\e[33m---------------------------------------\e[0m\n");
        printf("\e[33m发送消息/选择功能:\e[0m");
        sgets(msg, 1000);
        if (*msg == '\0')
            continue;
        else if (strcmp(msg, "/r") == 0)
        {
            curFriend->NewMsgNum = 0;
            return;
        }
        else if (strcmp(msg, "/f") == 0)
        {
            if (curFriend->is_online == 0)
            {
                printf("当前好友不在线,无法发送文件\n");
                getchar();
                continue;
            }
            char filename[100];
            while (1)
            {
                printf("请输入文件路径:");
                sgets(filename, 100);
                if (*filename == '\0')
                {
                    break;
                }
                if (Chat_Srv_SendFile(filename, curFriend->uid))
                {
                    printf("文件发送成功");
                }
                getchar();
                break;
            }
        }
        else if (strcmp(msg, "/m") == 0)
        {
            Chat_Srv_GetPrivateRec(curFriend->uid);
            getchar();
        }
        else
        {
            Chat_Srv_SendPrivate(curFriend->uid, msg);
        }
    } while (1);
}

void Chat_UI_Group()
{
    group_t *g = NULL;
    char msg[1000];
    char gname[30];
    while (1)
    {
        printf("请输群名称:");
        scanf("%s", gname);
        ffflush();
        List_ForEach(GroupList, g)
        {
            if (strcmp(g->name, gname) == 0)
            {
                curGroup = g;
            }
        }
        if (curGroup == NULL)
        {
            printf("你不在群聊 %s 中", gname);
            getchar();
            return;
        }
        else
        {
            break;
        }
    }
    int this_msg_num;
    group_msg_t *m;
    do
    {
        if (curGroup == NULL)
            return;
        system("clear");
        printf("\e[33m---------------------------------------\e[0m\n"
               "\e[33m -                %s               -\e[0m\n"
               "\e[33m---------------------------------------\e[0m\n",
               curGroup->name);
        this_msg_num = 0;
        List_ForEach(GroMsgList, m)
        {
            if (m->gid == curGroup->gid || m->from_uid == gl_uid)
            {
                this_msg_num++;
            }
        }

        List_ForEach(GroMsgList, m)
        {
            if (m->gid == curGroup->gid)
            {
                if (this_msg_num > 10)
                {
                    List_FreeNode(GroMsgList, m, group_msg_t);
                    this_msg_num--;
                }
                else
                {
                    if (m->from_uid == gl_uid)
                    {
                        printf("\t\e[33m%s\e[0m ", m->time);
                        printf("\e[37m我\e[0m\n");
                        printf("\t  \e[37m%s\e[0m\n", m->msg);
                    }
                    else
                    {
                        printf("\t\e[33m%s\e[0m ", m->time);
                        printf("\e[37m%s\e[0m\n", m->uname);
                        printf("\t  \e[37m%s\e[0m\n", m->msg);
                    }
                }
            }
        }
        printf("\e[33m---------------------------------------\e[0m\n"
               "\e[37m/r 返回上级| /m  聊天记录| /l 查看群成员\e[0m\n"
               "\e[37m/a 邀请好友| /q 退/解散群| /d 删除群成员\e[0m\n"
               "\e[37m/n 修改群名称| 回车 发送/刷新\e[0m\n"
               "\e[33m---------------------------------------\e[0m\n");
        printf("\e[33m发送消息/选择功能:\e[0m");
        sgets(msg, 1000);
        if (*msg == '\0')
            continue;
        else if (strcmp(msg, "/r") == 0)
        {
            curGroup->NewMsgNum = 0;
            return;
        }
        else if (strcmp(msg, "/m") == 0)
        {
            // 查看聊天记录
        }
        else if (strcmp(msg, "/l") == 0)
        {
            system("clear");
            printf("群成员列表(%s):\n", curGroup->name);
            Group_Srv_GetMember(curGroup->gid);
            // 查看群成员
            sleep(1);
            getchar();
        }
        else if (strcmp(msg, "/a") == 0)
        {
            // 邀请好友
            Group_UI_AddMember(curGroup->gid);
        }
        else if (strcmp(msg, "/q") == 0)
        {
            // 退群或解散群
            Group_Srv_Quit(curGroup);
            curGroup = NULL;
        }
        else if (strcmp(msg, "/d") == 0)
        {
            char name[30];
            printf("请输入要删除的成员名称:");
            scanf("%30s", name);
            ffflush();
            Group_Srv_RemoveMember(curGroup, name);
        }
        else if (strcmp(msg, "/n") == 0)
        {
            // 修改群名称
            if (curGroup->owner != gl_uid)
            {
                printf("只有群主可以修改群名称\n");
                getchar();
                continue;
            }
            char new_name[30];
            printf("请输入新的群名称:");
            sgets(new_name, 30);
            if (Group_Srv_UpdateName(curGroup->gid, new_name))
            {
                // 更新本地群名称
                strcpy(curGroup->name, new_name);
            }
        }
        else
        {
            Chat_Srv_SendGroup(curGroup->gid, msg);
        }
    } while (1);
}
