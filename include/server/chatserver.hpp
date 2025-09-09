#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>
#include"chatservice.hpp"
using namespace muduo;
using namespace muduo::net;
class ChatServer
{
public:
  //初始化
  ChatServer(EventLoop *loop,
             const InetAddress &listenAddr,
             const string &nameArg);
  //运行
  void start();


private:
  //连接回调函数
  void OnConnection(const TcpConnectionPtr & conn);
  //消息回调函数
  void OnMessage(const TcpConnectionPtr & conn,
                 Buffer * buffer,
                 Timestamp timestamp);
  TcpServer _server;
  EventLoop* _loop;
};
#endif