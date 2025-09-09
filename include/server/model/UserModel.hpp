#ifndef USERMODEL_H
#define USERMODEL_H
#include"user.hpp"

//USER表的操作类
class UserModel
{
  public:
  //user表的增加
  bool insert(User &user);

  //User表查询
  User query(int id);

  //User表的更新
  bool updateState(User &user);

  void resetstate();


};
#endif