# 中国象棋

基于 Qt6 + CMake 实现的桌面中国象棋项目，支持双人对战和人机对战。

## 功能特性

- 标准棋盘与棋子绘制
- 基本走子规则校验
- 将军/将杀检测
- 人机对战（Easy/Medium/Hard）
- 悔棋功能
- 对局保存与加载

## 构建说明

```bash
cmake -B build
cmake --build build
./build/chinese_chess
```

## 运行测试

```bash
cmake --build build --target test_integration
./build/test_integration
```

## 项目结构

- `src/model`：棋盘、规则、AI 逻辑
- `src/view`：Qt 界面绘制与交互
- `src/controller`：游戏流程控制
- `src/tests`：集成测试

## 协议

详见 [LICENSE](LICENSE) 文件。
