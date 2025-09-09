#include "groupmodel.hpp"

// 创建群组
bool groupmodel::CreateGroup(group &group)
{
  // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "insert into ALLGroup(groupname, groupdesc) values('%s','%s')",
          group.getname().c_str(), group.getdesc().c_str());
  MySQL mysql;
  // 2.连接数据库
  if (mysql.connect())
  {
    if (mysql.update(sql))
    {
      // 3.获取成功插入群组的id
      group.setid(mysql_insert_id(mysql.getConnection()));
      return true;
    }
  }
  return false;
}

// 加入群组
bool groupmodel::JoinGroup(int userid, int groupid, string grouprole)
{
  // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "insert into GroupUser(groupid, userid, grouprole) values('%d','%d','%s')",
          groupid, userid, grouprole.c_str());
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
// 查看群组成员
vector<int> groupmodel::QueryGroupuser(int userid, int groupid)
{
  // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "SELECT userid from GroupUser where groupid = %d and userid != %d", groupid, userid);
  vector<int> idVec;
  MySQL mysql;
  // 2.连接数据库
  vector<int> ans;
  if (mysql.connect())
  {
    MYSQL_RES *res = mysql.query(sql);
    if (res != nullptr)
    {
      MYSQL_ROW row;
      while ((row = mysql_fetch_row(res)) != nullptr)
      {
        ans.push_back(atoi(row[0]));
      }
      mysql_free_result(res);
    }
  }
  return ans;
}

vector<group> groupmodel::QueryGroup(int userid)
{
  // 1.组装sql语句
  char sql[1024] = {0};
  sprintf(sql, "SELECT a.id, a.groupname, a.groupdesc FROM ALLGroup a JOIN GroupUser g ON a.id = g.groupid WHERE g.userid = %d", userid);
  MySQL mysql;
  vector<group> ans;
  
  // 2.连接数据库
  if (mysql.connect())
  {
    MYSQL_RES *res = mysql.query(sql);
    if (res != nullptr)
    {
      MYSQL_ROW row;
      while ((row = mysql_fetch_row(res)) != nullptr)
      {
        group group;
        
        // 如果某个字段为NULL，给它一个默认值（例如：0或空字符串）
        group.setid(row[0] ? std::stoi(row[0]) : 0);  // 检查id字段是否为空
        group.setname(row[1] ? row[1] : "Unknown Group");  // 如果为空，使用默认名称
        group.setdesc(row[2] ? row[2] : "No description");  // 如果为空，使用默认描述
        ans.push_back(group);
      }
      mysql_free_result(res);
    }
  }
  
  // 查询群组的用户信息
  for (group &group : ans)
  {
    sprintf(sql, "SELECT u.id, u.name, u.state, g.grouprole FROM User u JOIN GroupUser g ON u.id = g.userid WHERE g.groupid = %d", group.getid());
    MYSQL_RES *res = mysql.query(sql);
    if (res != nullptr)
    {
      MYSQL_ROW row;
      while ((row = mysql_fetch_row(res)) != nullptr)
      {
        groupuser groupuser;

        // 对用户数据做同样的处理
        groupuser.setID(row[0] ? atoi(row[0]) : 0);  // 检查用户id字段是否为空
        groupuser.setName(row[1] ? row[1] : "Unknown User");  // 如果为空，使用默认名称
        groupuser.setState(row[2] ? row[2] : "Unknown State");  // 如果为空，使用默认状态
        groupuser.setrole(row[3] ? row[3] : "Unknown Role");  // 如果为空，使用默认角色

        group.getUsers().push_back(groupuser);
      }
      mysql_free_result(res);
    }
  }

  return ans;
}


int groupmodel::CheckGroupExist(int groupid)
{
  // 1. 组装 SQL 语句
  char sql[1024] = {0};
  sprintf(sql, "SELECT id FROM ALLGroup WHERE id = %d", groupid);

  MySQL mysql;

  // 2. 连接数据库
  if (mysql.connect())
  {
    // 3. 执行查询
    MYSQL_RES *res = mysql.query(sql);
    if (res != nullptr)
    {
      MYSQL_ROW row;
      // 4. 检查结果
      if ((row = mysql_fetch_row(res)) != nullptr)
      {
        // 找到指定 groupid
        mysql_free_result(res);
        return groupid; // 返回 groupid
      }
      mysql_free_result(res);
    }
  }

  // 5. 如果没有找到 groupid，返回 -1
  return -1;
}