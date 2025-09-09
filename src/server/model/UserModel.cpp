#include "UserModel.hpp"
#include "db.hpp"
#include <iostream>
using namespace std;
// user表的增加
bool UserModel::insert(User &user)
{
  // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "insert into User(name, password, state) values('%s','%s','%s')",
          user.getName().c_str(), user.getPwd().c_str(), user.getState().c_str());
  MySQL mysql;
  // 2.连接数据库
  if (mysql.connect())
  {
    if (mysql.update(sql))
    {
      // 3.获取成功插入用户的id
      user.setID(mysql_insert_id(mysql.getConnection()));
      return true;
    }
  }
  return false;
}

// User表查询
User UserModel::query(int id)
{
  // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "select * from User where id = %d",
          id);
  MySQL mysql;
  // 2.连接数据库
  if (mysql.connect())
  {
    MYSQL_RES *res = mysql.query(sql);
    if (res != nullptr)
    {
      MYSQL_ROW row = mysql_fetch_row(res);
      if (row != nullptr)
      {
        User user;
        user.setID(atoi(row[0]));
        user.setName(row[1]);
        user.setPwd(row[2]);
        user.setState(row[3]);
        return user;
      }
      mysql_free_result(res);
    }
  }
  return User();
}

// User表的更新
bool UserModel::updateState(User &user)
{
  // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "update User set state = '%s' where id = %d",
          user.getState().c_str(), user.getID());
  MySQL mysql;
  // 2.连接数据库
  if (mysql.connect())
  {
    if (mysql.update(sql))
    {
      return true;
    }
  }
  return false;
}

void UserModel::resetstate()
{
    // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "update User set state = 'offline' where state = 'online' ");
    MySQL mysql;
  // 2.连接数据库
  if (mysql.connect())
  {
    mysql.update(sql);
  }

}