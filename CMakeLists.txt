cmake_minimum_required(VERSION 3.10)

#设置项目名称
project(app)

#设置c标准
set(CMAKE_C_STANDARD 99)
#设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#添加可执行文件
add_executable(app main.cpp)

# 开启所有编译警告（嵌入式开发的好习惯，防止野指针等低级错误）
add_compile_options(-Wall -g)

#链接必要的库
#一般情况下v4l2不需要额外链接库，但是根据系统配置不同，有时候可能需要显示链接libv4l2
target_link_libraries(app PRIVATE v4l2)