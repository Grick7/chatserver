#ifndef GROUPMODEL_H
#define GROUPMODEL_H
#include"group.hpp"
#include"db.hpp"
#include"user.hpp"
#include<vector>
#include"groupuser.hpp"
using namespace std;
class groupmodel{

  public:
      //创建群组
    bool CreateGroup(group& group);
    //查看群组成员,用于群聊
    vector<int> QueryGroupuser(int userid,int groupid);
    //加入群组
    bool JoinGroup(int userid, int groupid ,string grouprole = "normal");
    //查看已加入群组
    vector<group> QueryGroup(int userid);
    //检查指定群组是否存在
    int CheckGroupExist(int groupid);




};
#endif