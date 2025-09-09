#include"chatserver.hpp"
#include"chatservice.hpp"
#include<signal.h>
#include <iostream>
void handle (int )
{
  ChatService::get_instance()->resetstate();
  exit(0);
}
int main(int argc, char**argv)
{
  if(argc<3)
  {
    cerr<<"command-invalid! example: ./ChatServer 127.0.0.1 6000"<<endl;
    exit(-1);
  }
  char *ip = argv[1];
  uint16_t port = atoi(argv[2]);
  signal(SIGINT,handle);
  InetAddress addr(ip,port);
  EventLoop loop;
  ChatServer server(&loop,addr,"ChatServer");
  server.start();
  loop.loop();
  
  return 0;
}