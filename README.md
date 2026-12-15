# 设备蓝牙名称

CH-SYSTEM-005，Figma 80:1237。31字节 UTF-8 名称，关闭保留自定义值，恢复清除。当前名称从蓝牙适配器读取，与系统关于页独立。

Apache-2.0。使用主仓 sdk/include/cube_plugin.h。主机检查命令为 `clang -Wall -Wextra -Werror -I../../sdk/include tests.c -o /tmp/bluetooth_name && /tmp/bluetooth_name`。

仅面向小米手环 10 Pro（P67 3.101.043 和 4.103.053），各固件需配套 Core。9 Pro 不可用。改名在单独的任务执行，当前名称显示固件回读值，点击可重试。保存的是期望名称。停用、关闭或恢复时回到本次覆盖前的蓝牙名称，若系统或其他应用已改名，则保留外部修改。重启后重新激活时补发。3.101.043 已检查固件指令与主机模型。两版均待真机验证。
