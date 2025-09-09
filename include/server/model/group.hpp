#ifndef GROUP_H
#define GROUP_H
#include<string>
#include"groupuser.hpp"
#include<vector>
using namespace std;

class group
{
  public:
    group(int groupid = -1,string name = "",string desc = "");
    string getname();
    string getdesc();
    int getid();
    void setid(int id);
    void setname(string name);
    void setdesc(string desc);
    vector<groupuser> &getUsers(){return this->_users;}
  private:
    int _groupid;
    string _groupname;
    string _groupdesc;
    vector<groupuser> _users;
};
#endif