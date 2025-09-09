#include "friendmodel.hpp"
using namespace std;
#include <iostream>

// 添加好友业务
void friendmodel::add_friend(int userid, int friendid)
{
  // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "INSERT INTO Friend (userid, friendid) VALUES (%d, %d) ", userid, friendid);
  MySQL mysql;
  // 2.连接数据库
  if (mysql.connect())
  {
    mysql.update(sql);
  }
}

// 查询好友列表
vector<string> friendmodel::query_friend(int userid)
{
  // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "SELECT u.id, u.name, u.state FROM Friend f JOIN User u ON f.friendid = u.id WHERE f.userid = %d;", userid);
  MySQL mysql;
  // 2.连接数据库
  vector<string> ans;
  if (mysql.connect())
  {
    MYSQL_RES *res = mysql.query(sql);
    if (res != nullptr)
    {
      MYSQL_ROW row;
      while ((row = mysql_fetch_row(res)) != nullptr)
      {
        json js;
        js["id"]  = std::stoi(row[0]);
        js["name"] = row[1];
        js["state"] = row[2];
        ans.push_back(js.dump());
      }
      mysql_free_result(res);
    }
    return ans;
  }
  return ans;
}