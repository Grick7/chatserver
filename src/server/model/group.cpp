#include "group.hpp"

group::group(int groupid, string name, string desc)
{
  _groupid = groupid;
  _groupname = name;
  _groupdesc = desc;
}
string group::getname()
{
  return _groupname;
}

string group::getdesc()
{
  return _groupdesc;
}

int group::getid()
{
  return _groupid;
}

void group::setid(int id)
{
  _groupid = id;
}

void group::setname(string name)
{
  _groupname = name;
}

void group::setdesc(string desc)
{
  _groupdesc = desc;
}

