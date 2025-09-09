# src/server/CMakeLists.txt

aux_source_directory(. SRC_LIST)
aux_source_directory(./db DB_LIST)   # 确保 db.cpp 被包括进来
aux_source_directory(./model MODEL_LIST)
aux_source_directory(./redis REDIS_LIST)
# 指定生成可执行文件，包含所有源文件
add_executable(ChatServer ${SRC_LIST} ${DB_LIST} ${MODEL_LIST} ${REDIS_LIST})

# 链接所需的库文件
target_link_libraries(ChatServer muduo_net muduo_base mysqlclient hiredis pthread)

