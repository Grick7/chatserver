#ifndef FRIENDMODEL_H
#define FRIENDMODEL_H
#include<vector>
#include"db.hpp"
#include"user.hpp"
#include"json.hpp"
using namespace nlohmann;
using namespace std;
class friendmodel
{
public:
  // 添加好友业务
  void add_friend(int userid, int friendid);
  //查询好友列表
  vector<string> query_friend(int userid);
};

#endif