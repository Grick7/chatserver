#include "offlinemessagemodel.hpp"

// 查询操作
vector<string> Offlinemessagemodel::query(int id)
{
  // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "select * from OfflineMessage where userid = %d",
          id);
  MySQL mysql;
  vector<string> offmessage;
  // 2.连接数据库
  if (mysql.connect())
  {
    MYSQL_RES *res = mysql.query(sql);
    if (res != nullptr)
    {
      MYSQL_ROW row;
      while ((row = mysql_fetch_row(res)) != nullptr)
      {
        offmessage.push_back(row[1]);
      }
      mysql_free_result(res);
    }
  }
  return offmessage;
}

// 插入操作
void Offlinemessagemodel::insert(int id, string message)
{
  // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "INSERT INTO OfflineMessage VALUES (%d, '%s')",
          id, message.c_str());
  MySQL mysql;
  // 2.连接数据库
  if (mysql.connect())
  {
    mysql.update(sql);
  }

}
// 删除操作
void Offlinemessagemodel::remove(int id)
{
  // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "delete from OfflineMessage where userid = %d",
          id);
  MySQL mysql;
  // 2.连接数据库
  if (mysql.connect())
  {
    mysql.update(sql);
  }
}