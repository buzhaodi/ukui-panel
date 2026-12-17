# 银河麒麟 UKUI 任务栏替代版

基于 openKylin UKUI Panel 的 `openkylin/yangtze` 分支提交
`97b15a9dd93fb3dd8800f4f58913adec4a2e6a11`。上游版权和许可证见 COPYING 及各源码文件。
目标系统为银河麒麟 V10 SP1 2403、ARM64、UKUI Wayland 和系统自带的 Qt 5。

## 安装、试用和切换

解压 `ukui-panel-replacement-arm64.tar.gz`，进入解压目录并执行 `./panelctl install`。
随本机编译的安装包固定安装到 `/home/cmcc/.local/opt/ukui-panel-replacement`。
其他账号可从源码重新构建，使用自己的安装前缀。

```bash
~/.local/opt/ukui-panel-replacement/panelctl preview
~/.local/opt/ukui-panel-replacement/panelctl enable
~/.local/opt/ukui-panel-replacement/panelctl rollback
```

- `preview` 在屏幕顶部打开预览。按 Ctrl+C 关闭。可在命令前加 `UKUI_PANEL_OUTPUT=DP-1` 试用另一块输出。
- `enable` 在 `~/.local/bin/ukui-panel` 创建用户级启动链接，下次重新登录时切换。本机 UKUI 将 `ukui-panel` 作为必需组件启动，会话的 PATH 优先搜索此目录。脚本会删除旧版脚本创建的启动覆盖，遇到手工配置的同名入口会保留它并退出。
- `rollback` 移除替代版创建的启动链接，下次重新登录时恢复系统任务栏。
- 保留系统的 `ukui-panel` 包。替代版沿用其中启动的 `panel-daemon`、`panel-remote`、托盘守护程序以及桌面会话集成。本机的 APT 卸载模拟显示，删除该包会连带移除麒麟播放器和两个桌面元包。

首次启用会将现有面板配置复制到 `~/.config/ukui-panel-replacement/session.conf`。
之后保存的固定应用读写该配置。可以在面板段（默认 `[panel1]`）加一行 `output=DP-1` 并重新登录，将面板放在指定显示器。输出不可用时回到主屏。
可从 `kscreen-doctor -o` 查看输出名称。会话日志位于
`~/.local/state/ukui-panel-replacement/session.log`。使用 XDG 自定义目录时，配置和日志分别服从 `XDG_CONFIG_HOME` 和 `XDG_STATE_HOME`。

## 从源码构建

在目标版本的 ARM64 麒麟上使用 Qt 5 开发库、Wayland、KDE Frameworks 5、麒麟 SDK，以及 `debian/control` 中的其余编译依赖。Plasma Wayland Protocols 使用 KDE 提交
`78fc6ee77334a147986f01c6d3c6e1b99af1a333`（v1.10.0）。
KDE 协议 XML 使用 `zkde-screencast-unstable-v1.xml`。下载依赖时可以在下载命令前设置
`https_proxy=http://127.0.0.1:10808` 或 `http_proxy=http://127.0.0.1:10808`。

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_INSTALL_PREFIX="$HOME/.local/opt/ukui-panel-replacement"
cmake --build build --parallel 6
./replacement/package.sh build .
```

`package.sh` 先以 DESTDIR 暂存上游安装产物，再把面板、插件和 QML 模块打包。安装包使用目标系统已有的运行库和 UKUI 服务。
本机以普通用户解包 APT 开发包到项目临时目录后编译。无需安装新的系统运行包。

## 修改及回归点

- 窗口应用归属查询分两级异步执行，每级最多等待 750 毫秒。移除窗口时取消其待提交的查询结果。
- 托盘属性异步查询等待一秒，启动器和开始菜单调用不阻塞主线程。缩略图改为跟踪当前串流，切换目标或销毁视图时关闭旧串流。
- 使用 Wayland 的本机 SDK 跟踪屏幕位置变化。面板检测到事件循环延迟超过 1.5 秒时记录日志。
- `fullscreen-smoke.cpp` 用于在第二屏短时反复切换全屏。以 `QT_QPA_PLATFORM=wayland` 和 `QT_QPA_PLATFORM=xcb` 分别运行。
  `tray-timeout.cpp` 可注册短时托盘测试项并模拟属性不回包。开启 `UKUI_PANEL_DIAGNOSTICS=1` 后，预览每 500 毫秒记录可见性及窗口几何位置。

## 自定义开始菜单图标

右键点击任务栏最左侧的开始按钮，点击「更换开始菜单图标」，可选择 PNG、JPG、WebP 或 SVG 图片。替代版将图片缩放并保存为用户配置目录下的 PNG，两块屏幕自动同步更新。右键点击「恢复默认开始菜单图标」即可恢复 UKUI 的主题图标。

## 日历放假和补班数据

任务栏日历用「休」标记放假日，用「班」标记调休补班日。系统已有的年份仍可读取，随安装包提供的年份使用安装包中的数据。数据文件为 `plugin-calendar/html/jiejiari.json`，`2` 表示放假、`1` 表示补班。当前随包提供 2026 和 2027 年安排。

- [国务院办公厅 2026 年放假安排，国办发明电〔2025〕7号](https://www.gov.cn/gongbao/2025/issue_12406/material/gwygb202532.pdf#page=19)
- [国务院办公厅 2027 年放假安排，国办发明电〔2026〕10号](https://www.gov.cn/zhengce/content/202611/content_7085101.htm)
