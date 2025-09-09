#include "chatservice.hpp"
#include <muduo/base/Logging.h>
using namespace muduo;
#include "UserModel.hpp"
#include <vector>

ChatService::ChatService()
{
  _handlermap.insert({REG_MSG, std::bind(&ChatService::reg, this, _1, _2, _3)});
  _handlermap.insert({LOG_MSG, std::bind(&ChatService::login, this, _1, _2, _3)});
  _handlermap.insert({ONE_CHAT, std::bind(&ChatService::OneChat, this, _1, _2, _3)});
  _handlermap.insert({ADD_FRIEND, std::bind(&ChatService::add_friend, this, _1, _2, _3)});
  _handlermap.insert({GROUP_CREATE, std::bind(&ChatService::create_group, this, _1, _2, _3)});
  _handlermap.insert({GROUP_ADD, std::bind(&ChatService::add_group, this, _1, _2, _3)});
  _handlermap.insert({GROUP_CHAT, std::bind(&ChatService::group_chat, this, _1, _2, _3)});
  _handlermap.insert({LOGIN_OUT, std::bind(&ChatService::login_out, this, _1, _2, _3)});

  // 初始化通道监听回调函数
  if (_redismodel.connect())
  {
    _redismodel.init_notify_handler(std::bind(&ChatService::redischannelmessage, this, _1, _2));
  }
}

// 获取单例对象的接口函数
ChatService *ChatService::get_instance()
{
  static ChatService service;
  return &service;
}

// 注册业务
void ChatService::reg(const TcpConnectionPtr &conn, json &js, Timestamp timestamp)
{
  User user;
  string name = js["name"];
  string password = js["password"];
  user.setName(name);
  user.setPwd(password);
  bool state = _usermodel.insert(user);
  if (state)
  {
    // 注册成功
    json response;
    response["msgid"] = REG_MSG_ACG;
    response["errno"] = 0;
    response["id"] = user.getID();
    conn->send(response.dump());
  }
  else
  {
    // 注册失败
    json response;
    response["msgid"] = REG_MSG_ACG;
    response["errno"] = 1;
    conn->send(response.dump());
  }
}

// 登录业务
void ChatService::login(const TcpConnectionPtr &conn, json &js, Timestamp timestamp)

{
  int id = js["id"];
  User user = _usermodel.query(id);
  if (user.getID() == id && user.getPwd() == js["password"])
  {
    // 1.用户已经登录
    if (user.getState() == "online")
    {
      json response;
      response["msgid"] = LOG_MSG_ACG;
      response["errno"] = 1;
      response["id"] = user.getID();
      response["errmsg"] = "User already login!";
      conn->send(response.dump());
    }
    else
    {
      // 用户登录
      {
        std::lock_guard<mutex> lock(_mutex);
        _userconnectionmap.insert({user.getID(), conn});
      }
      _redismodel.subscribe(id);
      user.setState("online");
      _usermodel.updateState(user);
      json response;
      response["msgid"] = LOG_MSG_ACG;
      response["errno"] = 0;
      response["id"] = user.getID();
      response["name"] = user.getName();
      response["errmsg"] = "login success";
      // 查询是否有离线消息
      vector<string> meg = _offmessagemodel_.query(id);
      if (meg.size() != 0)
      {
        response["offlinemsg"] = meg;
        _offmessagemodel_.remove(id);
      }
      // 输出好友列表
      vector<string> friend_list = _friendmodel.query_friend(id);
      if (friend_list.size() != 0)
      {
        response["friends"] = friend_list;
      }
      // 输出群组列表
      vector<group> gs = _groupmodel.QueryGroup(id);
      if (gs.size() != 0)
      {
        json groups_json = json::array();

        for (auto &i : gs)
        {
          json js;
          js["id"] = i.getid();
          js["name"] = i.getname();
          js["desc"] = i.getdesc();
          json user_array = json::array();
          for (groupuser &user : i.getUsers())
          {
            json js2;
            js2["id"] = user.getID();
            js2["name"] = user.getName();
            js2["state"] = user.getState();
            js2["role"] = user.getRole();
            user_array.push_back(js2);
          }
          js["users"] = user_array;
          groups_json.push_back(js);
        }
        response["groups"] = groups_json;
      }
      conn->send(response.dump());
    }
  }
  else
  {
    json response;
    response["msgid"] = LOG_MSG_ACG;
    response["errno"] = 2;
    response["errmsg"] = "username or password false";
    conn->send(response.dump());
  }
}

// 一对一聊天业务
void ChatService::OneChat(const TcpConnectionPtr &conn, json &js, Timestamp timestamp)
{
  int toid = js["toid"];
  {
    std::lock_guard<std::mutex> lock(_mutex);
    // 找对应连接
    auto to_conn = _userconnectionmap.find(toid);
    if (to_conn != _userconnectionmap.end())
    {
      to_conn->second->send(js.dump());
      return;
    }
  }
  if (_usermodel.query(toid).getState() == "online")
  {
    _redismodel.publish(toid, js.dump());
    return;
  }

  // 对方离线，留言业务
  _offmessagemodel_.insert(toid, js.dump());
  return;
}

// 异常断开连接业务
void ChatService::SetStateQuit(const TcpConnectionPtr &conn)
{
  User user;
  {
    std::lock_guard<mutex> lock(_mutex);
    for (auto it = _userconnectionmap.begin(); it != _userconnectionmap.end(); it++)
    {
      if (it->second == conn)
      {
        // 从表中去除
        user.setID(it->first);
        _userconnectionmap.erase(it->first);
        break;
      }
    }
  }
  _redismodel.unsubscribe(user.getID());
  if (user.getID() != -1)
  {
    user.setState("offline");
    _usermodel.updateState(user);
  }
}
// 获取对应消息的处理
handler ChatService::get_handler(int msgid)
{
  // 记录错误日志，msgid没有对应的处理业务
  auto it = _handlermap.find(msgid);
  if (it == _handlermap.end())
  {
    // 返回一个空操作
    return [=](const TcpConnectionPtr &conn, json &js, Timestamp timestamp)
    {
      LOG_ERROR << "msgid: " << msgid << " Can not found!";
    };
  }
  return _handlermap[msgid];
}

// 服务器异常断开连接业务
void ChatService::resetstate()
{
  _usermodel.resetstate();
}

// 添加好友业务
void ChatService::add_friend(const TcpConnectionPtr &conn, json &js, Timestamp timestamp)
{
  int userid = js["id"];
  int friendid = js["friendid"];
  _friendmodel.add_friend(userid, friendid);
}

// 创建群组业务
void ChatService::create_group(const TcpConnectionPtr &conn, json &js, Timestamp timestamp)
{
  group group;
  group.setname(js["groupname"]);
  group.setdesc(js["groupdesc"]);
  if (_groupmodel.CreateGroup(group))
  {
    json responce;
    responce["groupname"] = group.getname();
    responce["groupid"] = group.getid();
    responce["msg"] = "create success";
    conn->send(responce.dump());
    // 将该用户设置为群组创建者
    _groupmodel.JoinGroup(js["id"].get<int>(), group.getid(), "creator");
  }
}

// 加入群组业务
void ChatService::add_group(const TcpConnectionPtr &conn, json &js, Timestamp timestamp)
{
  int userid = js["id"].get<int>();
  int groupid = js["groupid"].get<int>();
  string role = "normal";
  // 查询groupid是否存在
  if (_groupmodel.CheckGroupExist(groupid))
  {
    if (_groupmodel.JoinGroup(userid, groupid, role))
    {
      json responce;
      responce["id"] = userid;
      responce["msg"] = "Join Group success!";
      conn->send(responce.dump());
    }
  }
  else
  {
    json responce;
    responce["msg"] = "Group not found!";
    conn->send(responce.dump());
  }
}

// 群组聊天业务
void ChatService::group_chat(const TcpConnectionPtr &conn, json &js, Timestamp timestamp)
{
  int userid = js["id"].get<int>();
  int groupid = js["groupid"].get<int>();
  vector<int> users = _groupmodel.QueryGroupuser(userid, groupid);
  {
    std::lock_guard<std::mutex> lock(_mutex);
    // 找对应连接
    for (auto i : users)
    {
      auto to_conn = _userconnectionmap.find(i);
      if (to_conn != _userconnectionmap.end())
      {
        to_conn->second->send(js.dump());
      }
      if (_usermodel.query(i).getState() == "online")
      {
        _redismodel.publish(i, js.dump());
      }
      else
      {
        // 对方离线，留言业务
        _offmessagemodel_.insert(i, js.dump());
      }
    }
  }
}

// 退出登录业务
void ChatService::login_out(const TcpConnectionPtr &conn, json &js, Timestamp timestamp)
{
  int userid = js["id"].get<int>();
  User user;
  {
    std::lock_guard<std::mutex> lock(_mutex);
    auto it = _userconnectionmap.find(userid);
    if (it != _userconnectionmap.end())
    {
      user.setID(it->first);
      _userconnectionmap.erase(it);
    }
  }
  _redismodel.unsubscribe(userid);
  user.setState("offline");
  _usermodel.updateState(user);
}

// 处理Redis通道消息函数
void ChatService::redischannelmessage(int channel, string message)
{
  int userid = channel;
  std::lock_guard<std::mutex> lock(_mutex);
  auto it = _userconnectionmap.find(userid);
  if (it != _userconnectionmap.end())
  {
    it->second->send(message);
    return;
  }
  _offmessagemodel_.insert(userid, message);
}