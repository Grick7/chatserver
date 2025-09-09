# src/client/CMakeLists.txt
aux_source_directory(. SRC_LIST)
aux_source_directory(../server/model MODEL_LIST)
aux_source_directory(../server/db DB_LIST)

add_executable(ChatClient ${SRC_LIST} ${MODEL_LIST} ${DB_LIST})

# 链接所需的库文件，包括 MySQL 和 pthread
target_link_libraries(ChatClient
    pthread
    mysqlclient
    muduo_net
    muduo_base
)

