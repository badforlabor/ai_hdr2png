# HDR 转天空盒工具

这个 C++ 项目可以将 HDR 环境贴图转换为天空盒的 6 个 PNG 文件。

## 功能特性

- 读取 HDR 格式的环境贴图文件
- 转换为立方体贴图的 6 个面
- 输出为 PNG 格式
- 使用 stb 库，无需额外依赖
- 支持 Visual Studio 编译和调试

## 项目结构

```
hdr2png/
├── hdr2png.sln              # Visual Studio 解决方案文件
├── hdr2png.vcxproj          # Visual Studio 项目文件
├── hdr2png.vcxproj.filters  # 项目过滤器文件
├── CMakeLists.txt           # CMake 配置文件
├── main.cpp                 # 主程序
├── libs/
│   ├── stb_image.h         # stb 图像加载库
│   └── stb_image_write.h   # stb 图像写入库
├── Resources/               # 资源目录
│   └── skybox.hdr          # HDR 输入文件（需要自行添加）
└── saved/                   # 输出目录
    ├── right.png           # 右面 (+X)
    ├── left.png            # 左面 (-X)
    ├── top.png             # 顶面 (+Y)
    ├── bottom.png          # 底面 (-Y)
    ├── front.png           # 前面 (+Z)
    └── back.png            # 后面 (-Z)
```

## 编译和运行

### 使用 Visual Studio

1. 打开 `hdr2png.sln`
2. 选择配置（Debug 或 Release）
3. 选择平台（Win32 或 x64）
4. 点击"生成" -> "生成解决方案"
5. 运行生成的可执行文件

### 使用 CMake

```bash
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

## 使用方法

1. 将你的 HDR 文件命名为 `skybox.hdr` 并放入 `Resources/` 目录
2. 编译并运行程序
3. 输出的 6 个 PNG 文件将保存在 `saved/` 目录

## 输出文件说明

天空盒包含 6 个面，对应立方体的 6 个面：

- **right.png**: +X 方向（右面）
- **left.png**: -X 方向（左面）
- **top.png**: +Y 方向（顶面）
- **bottom.png**: -Y 方向（底面）
- **front.png**: +Z 方向（前面）
- **back.png**: -Z 方向（后面）

## 技术细节

- 使用 stb_image.h 读取 HDR 文件
- 使用 stb_image_write.h 写入 PNG 文件
- 实现了从球面坐标到立方体贴图的转换
- 包含简单的色调映射和 Gamma 校正
- 支持双线性插值以获得更好的质量

## 注意事项

- 确保 `Resources/skybox.hdr` 文件存在
- 输出图片默认尺寸为 1024x1024 像素
- 程序会自动在输出目录创建 6 个 PNG 文件
- 如果需要修改输出尺寸，可以在 `main.cpp` 中修改 `face_size` 变量

## 依赖项

- 仅依赖 stb 库（已包含在项目中）
- C++17 标准
- Visual Studio 2019 或更新版本