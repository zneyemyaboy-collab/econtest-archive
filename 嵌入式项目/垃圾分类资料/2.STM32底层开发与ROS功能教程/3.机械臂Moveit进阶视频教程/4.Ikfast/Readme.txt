本次视频为第四部分，总共分为两个视频，第一个视频讲解Openrave安装以及文件转换，第二个视频讲解生成及使用IKfast

第一个视频涉及Openrave安装，对应的压缩包文件为openrave-installation-master.zip，关于每个脚本内容可详见视频

视频中涉及urdf检查工具使用具体可详见第一部分Urdf视频，联网安装命令为：
sudo apt-get install liburdfdom-tools

视频中涉及lebai机械臂源码可详见lebai-ros-sdk-melodic-dev.zip，可复制解压至相应工作空间并联网安装依赖：
sudo apt install -y ros-melodic-industrial-robot-client ros-melodic-industrial-robot-simulator ros-melodic-grpc 
完成上述步骤方可进行编译使用

第二个视频中提及运行的robot model robot state例子源码解读可详见第三部分Moveit_Config视频，需注意按照视频中同步修改launch文件及src文件并编译，
例程源码压缩包见第三部分提供的moveit_tutorials-melodic-devel.zip

视频中提及的ikfastdemo.cpp可见文件夹内或自行到网站下载

Openrave安装脚本：
https://github.com/crigroup/openrave-installation
Lebai机械臂melodic版本：
https://github.com/lebai-robotics/lebai-ros-sdk/tree/melodic-dev
Ikfastdemo.cpp：
https://github.com/davetcoleman/clam_rosbuild/blob/master/clam_ik/models/ikfastdemo.cpp
