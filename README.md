# JiYu Trainer Next

基于 [JiYu Trainer](https://github.com/imengyu/JiYuTrainer) 的 fork，由 zsyn666 维护。

---

<p align="center">
  <a href="#">
    <img alt="JiYu Trainer" src="https://imengyu.top/assets/images/jy/JiYuTrainerLogo256.png" width="128">
  </a>
</p>
<p align="center">
  <img alt="JiYu Trainer Title" src="https://imengyu.top/assets/images/jy/JiYuTrainerTitle.png">
</p>
<p align="center">不再被极域电子教室控制</p>

<p align="center">
  <a href="#"><img src="https://img.shields.io/badge/language-C++-blue.svg"></a>
  <a href="https://github.com/zsyn666/JiYuTrainer_Next/releases"><img src="https://img.shields.io/badge/version-1.7-green.svg"></a>
  <a href="https://github.com/zsyn666/JiYuTrainer_Next/blob/master/LICENSE"><img src="https://img.shields.io/badge/license-MIT-orange.svg"></a>
</p>

---

## 新增功能（相比原版）

- **截图替换**：可选择自定义图片替换屏幕截图，教师端监视/截屏时看到的是你指定的图片而非真实桌面
- **MSVC 编译支持**：提供 `build_msvc.ps1` 脚本，使用 MSVC 2019 BuildTools 直接编译

## 简介

本软件研发目的就是为了对抗极域电子教室，如果您的学校机房使用极域电子教室来控制学生电脑的话，本软件很可能会帮到你。

> 讲师讲课无聊啰嗦缓慢？想自己试试操作，却被该死的全屏广播控制，什么都不能干？拔掉网线后虽然自由了但是又看不到老师的演示了？

如果你被以上问题困扰，本软件可能是您非常想要的。

这是一个可以使 **极域电子教室全屏广播失效** 的软件，也就是说，在被老师全屏广播时，会将其自动调整为窗口模式，你不仅可以自由操作电脑，也还可以看老师的演示，自由+学习两不误，这不是很爽的事情吗？其还可以防止被老师控制（有点狠），以及自动关闭 "**黑屏安静**" 这种东西；由于本软件是将全屏调整为窗口，因此老师并不会发现你断线或是进行了非法操作。

## 功能

* 在不影响极域正常运行的情况下将 全屏的广播 转为 窗口广播 模式，您不仅可自己操作，也可看老师讲解课程。
* 内置强杀、启停极域 StudentMain.exe 进程功能，无需依赖其他软件。
* 内置破解极域解锁卸载密码功能，支持新版极域。
* 反监视功能，经测试，开启反监视，教师端就无法监视您所用的电脑。
* **截图替换功能**：选择一张图片，教师端截屏/监视时看到的就是这张图片。
* 防控制功能，防止教师通过极域控制您所用的电脑。
* 监控极域远程执行命令，您可以自由选择是否允许教师端远程执行的命令。
* 通过极域电子教室对同学的电脑远程发送信息或远程执行命令。

## 下载

* [下载最新编译版本](https://github.com/zsyn666/JiYuTrainer_Next/releases)

提示：**由于本软件会对极域电子教室进行必要的操作（远程注入、替换模块），某些杀毒软件可能会报毒，您可能需要关闭杀毒软件或添加白名单**。

## 操作方法

本软件专为小白设计，默认情况下，您不需要修改任何参数，直接运行exe，并最小化即可，软件会自动进行操作。

> 附加说明：本软件不依赖任何运行库，您只需复制一个 **JiYuTrainer.exe** 至目标电脑即可运行，本软件已将需要的DLL打包，它会自动进行安装。

## 编译以及生成

| 支持的编译工具：||
|:-|:-:|
| [Visual Studio](https://www.visualstudio.com/) 2019 BuildTools | (推荐) |
| [MSVC Build Script](build_msvc.ps1) | `powershell -ExecutionPolicy Bypass -File build_msvc.ps1` |

### 使用 MSVC 命令行编译（推荐）

1. 安装 [Visual Studio 2019 BuildTools](https://visualstudio.microsoft.com/)，勾选"C++ 桌面开发"工作负载
2. 打开 PowerShell，运行：
   ```
   powershell -ExecutionPolicy Bypass -File build_msvc.ps1
   ```
3. 编译完成后，`Release/` 目录下有 `JiYuTrainer.exe` 和 `JiYuTrainerHooks.dll`

### 使用 Visual Studio IDE 编译

1. 使用 Visual Studio 打开项目 JiYuTrainer.sln
2. 在顶部工具栏选择配置为 Release，平台为 x86
3. 在解决方案资源管理器中右键"JiYuTrainer"项目，点击"生成"
4. 等待生成完毕。不用理会 JiYuTrainerDriver 的编译错误，因为无须生成驱动，源码里已经有生成好的驱动了
5. 在项目目录/Release 下就有构建完成的程序了

## 持续集成与发布

- 推送代码或提交 Pull Request 时，GitHub Actions 会构建 Release x86 版本、校验内嵌的 Hook/驱动/Sciter 资源，并上传测试产物。
- 推送 `v*` 标签时，工作流会检查标签与 `CURRENT_VERSION` 一致，并把 exe 和 SHA-256 文件上传到 GitHub Releases。
- 工作流文件：`.github/workflows/ci.yml`；产物校验脚本：`tests/verify-release.ps1`。

## 使用的第三方库

*第三方库已经包含在项目中，不需要您自己安装*

- [Jiyu_udp_attack](https://github.com/ht0Ruial/Jiyu_udp_attack) (由ht0Ruial大佬提供UDP攻击的原理代码)
- [curl](https://github.com/curl/curl) (用于自动更新模块)
- [mhook](https://github.com/martona/mhook) (用于 JiYu HOOKER 模块)
- [MemoryModule](https://github.com/fancycode/MemoryModule)
- [XZip-XUnZip](https://github.com/yuanjia1011/XZip-XUnZip)

## 致谢

- 原作者 [imengyu](https://github.com/imengyu)（快乐的梦鱼）开发了 JiYu Trainer

## 许可

[MIT License](https://github.com/zsyn666/JiYuTrainer_Next/blob/master/LICENSE) (free, open source)
