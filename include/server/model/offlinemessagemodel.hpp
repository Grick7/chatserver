#ifndef OFFLINEMESSAGEMODEL_H
#define OFFLINEMESSAGEMODEL_H
#include <vector>
#include"db.hpp"
using namespace std;
#include <string>
class Offlinemessagemodel
{
public:
  // 查询操作
  vector<string> query(int id);
  // 插入操作
  void insert(int id,string message);
  // 删除操作
  void remove(int id);
private:
  vector<string> _message;

};
#endif