# 设备蓝牙名称

CH-SYSTEM-005，Figma 80:1237。31字节 UTF-8 名称，关闭保留自定义值，恢复清除。当前名称从蓝牙适配器读取，与系统关于页独立。

Apache-2.0。使用主仓 sdk/include/cube_plugin.h。主机检查命令为 `clang -Wall -Wextra -Werror -I../../sdk/include tests.c -o /tmp/bluetooth_name && /tmp/bluetooth_name`。

开发中，仅主机模型测试。缺少已核验的目标适配器，构建器禁止打包。
