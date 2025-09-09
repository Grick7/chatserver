#ifndef PUBLIC_H
#define PUBLIC_H

enum PublicMsgType{

  REG_MSG =1,  //注册信息
  REG_MSG_ACG,//注册响应消息
  LOGIN_OUT,  //退出登录信息
  LOG_MSG,    //登录信息
  LOG_MSG_ACG,//登录响应消息
  ONE_CHAT,//一对一聊天信息
  ADD_FRIEND, //添加好友信息
  GROUP_CREATE,//创建群组信息
  GROUP_ADD,//加入群组信息
  GROUP_CHAT//群组聊天的信心
};
#endif