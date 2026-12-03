# 九宫小六壬 (XiaoLiuRen)

小六壬是中国民间流传极广的一种简易占卜术，属于“六壬神课”的民间简化版。因为它不需要罗盘、铜钱等工具，仅靠在手指上掐算，所以又被称为“掌中诀”，民间也常附会为“诸葛马前课”（相传诸葛亮出征前在马前掐指占算）。

本项目是基于 Qt 6 的九宫小六壬占卜工具，支持 `Windows` 和 `Android` 双平台。

当前版本：**v0.2.1**

<p align="center"><img src="icons/app.png" width="128" alt="九宫小六壬图标"></p>

## 功能

- 农历月 / 日 + 十二时辰起卦（大安起正月，月上起初一，日上起子时）
- 九宫结果、综合断语（吉 / 凶 / 平 组合判定）与末宫建议
- 随机起卦、今日运势（自动取农历日期与当前时辰）
- 历史记录（最多 100 条，点击可回看当时的卦象）
- 暗色模式（结果卡片与九宫格随主题重绘）
- Windows / Android 双平台，自带应用图标

## 更新日志

见 [CHANGELOG.md](CHANGELOG.md)。

## 编译（Windows）

1. 安装 Qt 6.11.x（勾选 MinGW 64-bit）
2. 用 Qt Creator 打开 `XiaoLiuRen.pro`，构建 → 运行
3. 发布时用 `windeployqt` 收集依赖，并保留 `translations/qt_zh_CN.qm`；

> 提示：部署目录里建议放一份 `qt.conf`（`Prefix = .`、`Plugins = .`、`Translations = translations`），
> 否则 `QLibraryInfo` 会指向构建机的 Qt 安装路径。

## 编译（Android）

需要：Qt 6.11.x for Android（arm64-v8a）、Android SDK / NDK（r27）、JDK 17+。

```bat
set QT_ANDROID=C:\Qt\6.11.2\android_arm64_v8a
set ANDROID_SDK_ROOT=%LOCALAPPDATA%\Android\Sdk
set JAVA_HOME=C:\Program Files\Java\jdk-21
tools\build_android.cmd
```

- `tools/build_android.cmd` 生成 debug APK；
- 设置 `KS`（keystore）、`PASS`、`ALIAS` 后运行 `tools/build_apk_release.cmd`，
  输出已签名的 release APK 到 `dist\`。

## 数据与算法

- 农历换算内置 1900-2100 年数据表（[lunardate.h](lunardate.h)），
  校对脚本：[tools/validate_lunar.py](tools/validate_lunar.py)。
- 起卦：`初宫 = 月`，`中宫 = 初宫 + (日 - 1)`，`末宫 = 中宫 + (时辰 - 1)`，按九宫循环。
- 农历表与算法已用 2000-2035 年春节、端午、中秋、除夕等日期校验。

## 致谢

- 开发者：Byjsmc
- 数据提供：Adam

## 免责声明

本程序仅为一个数字小游戏，内容仅供娱乐；封建迷信不可取，请相信科学。

## 许可证

MIT License，见 [LICENSE](LICENSE)。
