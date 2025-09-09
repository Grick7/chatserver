#ifndef GROUPUSER_H
#define GROUPUSER_H
#include"user.hpp"
class groupuser : public User
{
  public:
    void setrole(string grouprole);
    string getRole();
  private:
    string grouprole;

};
#endif