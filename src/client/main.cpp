#include "json.hpp"
#include <iostream>
#include <thread>
#include <string>
#include <vector>
#include <chrono>
#include <ctime>
using namespace std;
using json = nlohmann::json;
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <map>
#include "group.hpp"
#include "user.hpp"
#include "public.hpp"

// 记录当前系统登录的用户信息
User g_currentUser;
// 记录当前登录用户的好友列表信息
vector<User> g_currentUserFriendList;
// 记录当前登录用户的群组列表信息
vector<group> g_currentUserGroupList;
// 显示当前登录成功用户的基本信息
void showCurrentUserDate();

// 接受线程
void readTaskHandler(int clientfd);
// 获取系统时间
string getCurrentTime();
// 主聊天页面程序
void mainMenu(int clientfd);
// 控制页面聊天程序
bool ismainMenurunning = false;

// 聊天客户端程序实现，main线程用作发送线程,子线程用作接受线程
int main(int argc, char **argv)
{
  if (argc < 3)
  {
    cerr << "command invalid! example: ./ChatClient 127.0.0.1 8080" << endl;
    exit(-1);
  }

  // 解析通过命令行参数传递的ip和port
  char *ip = argv[1];
  uint16_t port = atoi(argv[2]);

  // 创建client端的socket
  int clientfd = socket(AF_INET, SOCK_STREAM, 0);
  if (-1 == clientfd)
  {
    cerr << "socket create error" << endl;
    exit(-1);
  }

  // 填写client需要连接的server信息ip+port
  sockaddr_in server;
  memset(&server, 0, sizeof(sockaddr_in));

  server.sin_family = AF_INET;
  server.sin_port = htons(port);
  server.sin_addr.s_addr = inet_addr(ip);

  // client和server进行连接
  if (-1 == connect(clientfd, (struct sockaddr *)&server, sizeof(server)))
  {
    perror("connect error"); // 打印详细错误
    close(clientfd);
    exit(-1);
  }

  // main线程用于接受用户输入，负责发送数据
  for (;;)
  {
    // 显示首页页面菜单 登录 注册 退出
    cout << "=============================" << endl;
    cout << "           1. Login          " << endl;
    cout << "          2. register        " << endl;
    cout << "           3. quit           " << endl;
    cout << "=============================" << endl;
    cout << "choice:";
    int choice = 0;
    cin >> choice;
    cin.get(); // 用于读掉缓冲区残留的回车

    switch (choice)
    {
    case 1: // login
    {
      int id = 0;
      char pwd[50] = {0};
      cout << "userid:";
      cin >> id;
      cin.get();
      cout << "userpassword:";
      cin.getline(pwd, 50);

      json js;
      js["msgid"] = LOG_MSG;
      js["id"] = id;
      js["password"] = pwd;
      string request = js.dump();

      int len = send(clientfd, request.c_str(), strlen(request.c_str()) + 1, 0);
      if (len == -1)
      {
        cerr << "send login msg error:" << request << endl;
      }
      else
      {
        char buffer[1024] = {0};
        len = recv(clientfd, buffer, 1024, 0);
        if (-1 == len)
        {
          cerr << "recv login msg error" << endl;
        }
        else
        {
          json responsejs = json::parse(buffer);
          if (0 == responsejs["errno"].get<int>()) // 登录成功
          {
            cerr << responsejs["errmsg"] << endl;
            // 记录当前用户信息
            g_currentUser.setID(id);
            g_currentUser.setName(responsejs["name"]);
            
            // 记录当前用户好友列表信息
            if (responsejs.contains("friends"))
            {
              g_currentUserFriendList.clear();
              for (auto &item : responsejs["friends"])
              {
                json js = json::parse(item.get<std::string>()); // ✅ 先 parse
                User user;
                user.setID(js["id"].get<int>());
                user.setName(js["name"]);
                user.setState(js["state"]);
                g_currentUserFriendList.push_back(user);
              }
            }

            if (responsejs.contains("groups"))
            {
              g_currentUserGroupList.clear();
              for (auto &grpjs : responsejs["groups"])
              {
                group group;

                // 检查 'id' 字段是否存在且不为 null
                if (grpjs.contains("id") && !grpjs["id"].is_null())
                {
                  group.setid(grpjs["id"].get<int>());
                }
                else
                {
                  std::cerr << "Error: 'group id' is missing or null!" << std::endl;
                  continue; // 跳过当前 group
                }

                // 检查 'name' 字段是否存在且不为 null
                if (grpjs.contains("name") && !grpjs["name"].is_null())
                {
                  group.setname(grpjs["name"]);
                }
                else
                {
                  std::cerr << "Error: 'group name' is missing or null!" << std::endl;
                  continue; // 跳过当前 group
                }

                // 检查 'desc' 字段是否存在且不为 null
                if (grpjs.contains("desc") && !grpjs["desc"].is_null())
                {
                  group.setdesc(grpjs["desc"]);
                }
                else
                {
                  std::cerr << "Error: 'group desc' is missing or null!" << std::endl;
                  continue; // 跳过当前 group
                }

                // 处理群组内的用户列表
                for (auto &js : grpjs["users"])
                {
                  groupuser user;

                  // 检查 'id' 字段是否存在且不为 null
                  if (js.contains("id") && !js["id"].is_null())
                  {
                    user.setID(js["id"].get<int>());
                  }
                  else
                  {
                    std::cerr << "Error: 'user id' is missing or null!" << std::endl;
                    continue; // 跳过当前用户
                  }

                  // 检查 'name' 字段是否存在且不为 null
                  if (js.contains("name") && !js["name"].is_null())
                  {
                    user.setName(js["name"]);
                  }
                  else
                  {
                    std::cerr << "Error: 'user name' is missing or null!" << std::endl;
                    continue; // 跳过当前用户
                  }

                  // 检查 'role' 字段是否存在且不为 null
                  if (js.contains("role") && !js["role"].is_null())
                  {
                    user.setrole(js["role"]);
                  }
                  else
                  {
                    std::cerr << "Error: 'user role' is missing or null!" << std::endl;
                    continue; // 跳过当前用户
                  }

                  // 检查 'state' 字段是否存在且不为 null
                  if (js.contains("state") && !js["state"].is_null())
                  {
                    user.setState(js["state"]);
                  }
                  else
                  {
                    std::cerr << "Error: 'user state' is missing or null!" << std::endl;
                    continue; // 跳过当前用户
                  }
                  group.getUsers().push_back(user);
                }
                g_currentUserGroupList.push_back(group);
              }
            }
            // 显示登录用户的基本信息
            showCurrentUserDate();

            // 显示当前用户的离线消息 个人聊天信息或群组消息
            if (responsejs.contains("offlinemsg"))
            {
              vector<string> vec = responsejs["offlinemsg"];
              for (string &str : vec)
              {
                json js = json::parse(str);
                int msgtype = js["msgid"].get<int>();
                if (ONE_CHAT == msgtype)
                {
                  cout << js["time"].get<string>() << " [" << js["id"] << "]" << js["name"].get<string>()
                       << " said: " << js["message"].get<string>() << endl;
                }
                else
                {
                  cout << "群消息[" << js["groupid"] << "]" << js["time"].get<string>() << " [" << js["id"] << "]" << js["name"].get<string>()
                       << " said: " << js["msg"].get<string>() << endl;
                }
              }
            }
            // 登录成功，启动接受线程负责接收数据；只调用一次
            static int threadnum = 0;
            if (threadnum == 0)
            {
              std::thread readTask(readTaskHandler, clientfd);
              readTask.detach();
              threadnum++;
            }

            // 进入聊天主菜单页面
            ismainMenurunning = true;
            mainMenu(clientfd);
          }
          else
          {
            cerr << responsejs["errmsg"] << endl;
          }
        }
      }
    }
    break;
    case 2: // register
    {
      char name[50] = {0};
      char pwd[50] = {0};
      cout << "username:";
      cin.getline(name, 50);
      cout << "password:";
      cin.getline(pwd, 50);

      json js;
      js["msgid"] = REG_MSG;
      js["name"] = name;
      js["password"] = pwd;
      string request = js.dump();

      int len = send(clientfd, request.c_str(), request.size() + 1, 0);
      if (len == -1)
      {
        cerr << "send reg msg error:" << request << endl;
      }
      else
      {
        char buffer[1024] = {0};
        len = recv(clientfd, buffer, 1024, 0);
        if (-1 == len)
        {
          cerr << "recv reg response error" << endl;
        }
        else
        {
          json responsejs = json::parse(buffer);
          if (0 != responsejs["errno"].get<int>()) // 注册失败
          {
            cerr << name << "is already exist, register error" << endl;
          }
          else // 注册成功
          {
            cout << name << "register success, userid is " << responsejs["id"] << ", do not foget it!" << endl;
          }
        }
      }
    }
    break;
    case 3: // quit
      close(clientfd);
      exit(0);
    default:
      cerr << "invalid input!" << endl;
      break;
    }
  }
  return 0;
}

void readTaskHandler(int clientfd)
{
  for (;;)
  {
    char buffer[1024] = {0};
    int len = recv(clientfd, buffer, 1024, 0);
    if (len == -1 || len == 0)
    {
      close(clientfd);
      exit(-1);
    }

    // 打印接收到的原始数据
    cout << "Received data: " << buffer << endl;

    try
    {
      // 尝试解析接收到的 JSON 数据
      json js = json::parse(buffer);

      // 检查是否包含 msgid 字段
      if (js.contains("msgid"))
      {
        int msgtype = js["msgid"].get<int>();

        if (ONE_CHAT == msgtype)
        {
          cout << js["time"].get<string>() << " [" << js["id"] << "]" << js["name"].get<string>()
               << " said: " << js["message"].get<string>() << endl;
        }
        else if (GROUP_CHAT == msgtype)
        {
          cout << "群消息[" << js["groupid"] << "]" << js["time"].get<string>() << " [" << js["id"].get<int>() << "]" << js["name"].get<string>()
               << " said: " << js["message"].get<string>() << endl;
        }
      }
      else
      {
        // 如果没有 msgid 字段，检查是否是群组加入成功的消息
        if (js.contains("msg") && js["msg"] == "Join Group success!")
        {
          cout << "Successfully joined the group!" << endl;
        }
        else
        {
          cerr << "Received unexpected message format!" << endl;
        }
      }
    }
    catch (const json::parse_error &e)
    {
      cerr << "Error parsing JSON: " << e.what() << endl;
      continue; // 解析失败，跳过该消息
    }
  }
}

//"help" command handler
void help(int fd = 0, string str = "");
//"chat"command handler
void chat(int, string);
//"addfriend" command handler
void addfriend(int, string);
//"creategroup"
void creategroup(int, string);
void addgroup(int, string);
void groupchat(int, string);
void loginout(int, string);

// 系统支持的客户端命令列表
unordered_map<string, string> commandMap = {
    {"help", "显示所有支持的命令,格式help"},
    {"chat", "一对一聊天,格式chat:friendid:message"},
    {"addfriend", "添加好友,格式addfriend:friendid"},
    {"creategroup", "创建群组,格式creategroup:groupname:groupdesc"},
    {"addgroup", "加入群组,格式addgroup:groupid"},
    {"groupchat", "群聊,格式groupchat:groupid:message"},
    {"loginout", "注销,格式loginout"}};

// 注册系统支持的客户端命令
unordered_map<string, function<void(int, string)>> commandHandlerMap = {
    {"help", help},
    {"chat", chat},
    {"addfriend", addfriend},
    {"creategroup", creategroup},
    {"addgroup", addgroup},
    {"groupchat", groupchat},
    {"loginout", loginout}};

// 主聊天页面程序
void mainMenu(int clientfd)
{
  help();

  char buffer[1024] = {0};
  while(ismainMenurunning)
  {
    cin.getline(buffer, 1024);
    string commandbuf(buffer);
    string command; // 存储命令
    int idx = commandbuf.find(":");
    if (-1 == idx)
    {
      command = commandbuf;
    }
    else
    {
      command = commandbuf.substr(0, idx);
    }
    auto it = commandHandlerMap.find(command);
    if (it == commandHandlerMap.end())
    {
      cerr << "invalid input command" << endl;
      continue;
    }

    // 调用相应命令的事件处理回调，mainMunu对修改封闭，添加新功能不需要修改次函数
    it->second(clientfd, commandbuf.substr(idx + 1, commandbuf.size() - idx));
  }
}

// 显示当前登录成功用户的基本信息
void showCurrentUserDate()
{
  cout << "======================login user======================" << endl;
  cout << "current login user => id:" << g_currentUser.getID() << " name:" << g_currentUser.getName() << endl;
  cout << "---------------------friend list----------------------" << endl;
  if (!g_currentUserFriendList.empty())
  {
    for (User &user : g_currentUserFriendList)
    {
      cout << user.getID() << " " << user.getName() << " " << user.getState() << endl;
    }
  }
  cout << "----------------------group list----------------------" << endl;
  if (!g_currentUserGroupList.empty())
  {
    for (group &group : g_currentUserGroupList)
    {
      cout << group.getid() << " " << group.getname() << " " << group.getdesc() << endl;
      for (groupuser &user : group.getUsers())
      {
        cout << user.getID() << " " << user.getName() << " " << user.getState()
             << user.getRole() << endl;
      }
    }
  }
  cout << "=======================================================" << endl;
}

void help(int, string)
{
  cout << "show command list" << endl;
  for (auto &p : commandMap)
  {
    cout << p.first << " : " << p.second << endl;
  }
  cout << endl;
}

void addfriend(int clientfd, string str)
{
  int friendid = atoi(str.c_str());
  json js;
  js["msgid"] = ADD_FRIEND;
  js["id"] = g_currentUser.getID();
  js["friendid"] = friendid;
  string buffer = js.dump();

  int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);
  if (len == -1)
  {
    cerr << "send addfriend msg error ->" << buffer << endl;
  }
}

void chat(int clientfd, string str)
{
  int idx = str.find(":"); // friendid:message
  if (-1 == idx)
  {
    cerr << "chat command invalid!" << endl;
    return;
  }
  int friendid = atoi(str.substr(0, idx).c_str());
  string message = str.substr(idx + 1);

  json js;
  js["msgid"] = ONE_CHAT;
  js["id"] = g_currentUser.getID();
  js["name"] = g_currentUser.getName();
  js["toid"] = friendid;
  js["message"] = message;
  js["time"] = getCurrentTime();
  string buffer = js.dump();

  int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);
  if (len == -1)
  {
    cerr << "send chat msg error ->" << buffer << endl;
  }
}

//"creategroup" creategroup:groupname:groupdesc
void creategroup(int clientfd, string str)
{
  int idx = str.find(':');
  if (idx == -1)
  {
    cerr << "creategroup command invalid!" << endl;
    return;
  }
  string groupname = str.substr(0, idx);
  string groupdesc = str.substr(idx + 1);
  json js;
  js["msgid"] = GROUP_CREATE;
  js["groupname"] = groupname;
  js["groupdesc"] = groupdesc;
  js["id"] = g_currentUser.getID();
  string buffer = js.dump();
  int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);
  if (len == -1)
  {
    cerr << "send creategroup msg error ->" << buffer << endl;
  }
}

// 格式addgroup:groupid
void addgroup(int clientfd, string str)
{
  int groupid = std::stoi(str);

  json js;
  js["msgid"] = GROUP_ADD;
  js["id"] = g_currentUser.getID();
  js["groupid"] = groupid;
  string buffer = js.dump();
  int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);
  if (len == -1)
  {
    cerr << "send addgroup msg error ->" << buffer << endl;
  }
}

void groupchat(int clientfd, string str) // 格式groupchat:groupid:message
{
  int idx = str.find(":");
  if (idx == -1)
  {
    cerr << "groupchat command invalid!" << endl;
    return;
  }

  int groupid = atoi(str.substr(0, idx).c_str());
  string message = str.substr(idx + 1);

  json js;
  js["id"] = g_currentUser.getID();
  js["name"] = g_currentUser.getName();
  js["groupid"] = groupid;
  js["message"] = message;
  js["msgid"] = GROUP_CHAT;
  js["time"] = getCurrentTime();
  string buffer = js.dump();

  int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);
  if (len == -1)
  {
    cerr << "send chatgroup msg error ->" << buffer << endl;
  }
}
void loginout(int clientfd, string str)
{
  json js;
  js["msgid"] = LOGIN_OUT;
  js["id"] = g_currentUser.getID();
  string buffer = js.dump();

  int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);
  if (len == -1)
  {
    cerr << "send loginout msg error ->" << buffer << endl;
  }
  else
  {
    ismainMenurunning = false;
  }
}

string getCurrentTime()
{
  auto now = std::chrono::system_clock::now();               // 获取当前系统时间
  std::time_t t = std::chrono::system_clock::to_time_t(now); // 转换为 time_t 类型
  std::tm *now_tm = std::localtime(&t);                      // 转换为 tm 结构体（本地时间）

  std::ostringstream oss;
  oss << std::put_time(now_tm, "%Y-%m-%d %H:%M:%S"); // 格式化时间字符串
  return oss.str();                                  // 返回格式化后的时间
}