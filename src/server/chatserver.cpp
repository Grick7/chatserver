#include "chatserver.hpp"
#include <iostream>
#include"json.hpp"
using namespace std;
using namespace placeholders;
using namespace nlohmann;

ChatServer::ChatServer(EventLoop *loop,
                       const InetAddress &listenAddr,
                       const string &nameArg) : _server(loop, listenAddr, nameArg), _loop(loop)
{
  // 设置连接回调函数
  _server.setConnectionCallback(std::bind(&ChatServer::OnConnection, this, _1));

  // 设置消息回调函数
  _server.setMessageCallback(std::bind(&ChatServer::OnMessage, this, _1, _2, _3));

  //设置线程数量
  _server.setThreadNum(4);
}

// 启动服务
void ChatServer::start()
{
  _server.start();
}

// 连接回调函数
void ChatServer::OnConnection(const TcpConnectionPtr &conn)
{
  //断开连接
  if(!conn->connected())
  {
    ChatService::get_instance()->SetStateQuit(conn);
    conn->shutdown();
  }
}
// 消息回调函数
void ChatServer::OnMessage(const TcpConnectionPtr &conn,
                           Buffer *buffer,
                           Timestamp time)
{
  string buf = buffer->retrieveAllAsString();
  json js = json::parse(buf);//json的反序列化
  int msgid = js["msgid"].get<int>();
  auto Handler = ChatService::get_instance()->get_handler(msgid);
  Handler(conn,js,time);
}
