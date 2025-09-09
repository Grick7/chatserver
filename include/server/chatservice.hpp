#ifndef CHATSERVICE_H
#include <unordered_map>
#include <functional>
#include <muduo/net/TcpServer.h>
#include "public.hpp"
#include "json.hpp"
#include "UserModel.hpp"
#include <mutex>
#include "offlinemessagemodel.hpp"
#include "friendmodel.hpp"
#include "groupmodel.hpp"
#include "redis.hpp"
using namespace nlohmann;
using namespace muduo::net;
using namespace muduo;
using handler = std::function<void(const TcpConnectionPtr &, json &, Timestamp)>;

class ChatService
{
public:
  // 获取单例对象的接口函数
  static ChatService *get_instance();
  // 注册业务
  void reg(const TcpConnectionPtr &conn, json &js, Timestamp timestamp);
  // 登录业务
  void login(const TcpConnectionPtr &conn, json &js, Timestamp timestamp);
  // 退出登录业务
  void login_out(const TcpConnectionPtr &conn, json &js, Timestamp timestamp);
  // 一对一聊天业务
  void OneChat(const TcpConnectionPtr &conn, json &js, Timestamp timestamp);
  // 异常断开连接业务
  void SetStateQuit(const TcpConnectionPtr &conn);
  // 服务器异常断开连接业务
  void resetstate();
  // 添加好友业务
  void add_friend(const TcpConnectionPtr &conn, json &js, Timestamp timestamp);
  // 创建群组业务
  void create_group(const TcpConnectionPtr &conn, json &js, Timestamp timestamp);
  // 加入群组业务
  void add_group(const TcpConnectionPtr &conn, json &js, Timestamp timestamp);
  // 群组聊天业务
  void group_chat(const TcpConnectionPtr &conn, json &js, Timestamp timestamp);
  // 处理Redis通道消息函数
  void redischannelmessage(int channel,string message);
  // 获取对应消息的处理
  handler get_handler(int msgid);

private:
  ChatService();
  std::unordered_map<int, handler> _handlermap;
  // 记录用户与其连接
  std::unordered_map<int, TcpConnectionPtr> _userconnectionmap;
  // 控制连接表的锁
  std::mutex _mutex;
  UserModel _usermodel;
  Offlinemessagemodel _offmessagemodel_;
  friendmodel _friendmodel;
  groupmodel _groupmodel;
  Redis _redismodel;
};

#define CHATSERVICE_H
#endif
