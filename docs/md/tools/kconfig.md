# 图形化配置
MINGL引入了Kconfiglib实现图形化配置和转义生成配置头文件
## 使用
menuconfig已经被添加到cmake的target中，使用方式如下：
::: code-group

```bash [CMake]
cmake --build build --target menuconfig
```

```bash [Make]
make menuconfig
```

```bash [Python]
python tools/kconfig.py menuconfig
```

:::

![图形化配置界面](/img/menuconfig.png "图形化配置界面")

## 配置档案
仓库中的`configs/*_defconfig`保存可直接复现的配置，例如SDL和imx6ull。

```bash
#CMake目标
cmake --build build --target defconfig_sdl_hello

#Python
python tools/kconfig.py defconfig configs/sdl_hello_defconfig
```

加载defconfig后会重新生成`.config`、`mgl_config_gen.h`和`mgl_config_gen.cmake`，下次构建自动重新配置。

## 配置生效流程
```
menuconfig TUI/defconfig → 写入.config
  → kconfig.py gencmake  → mgl_config_gen.cmake → CMake include（源文件/平台选择）
  → kconfig.py genheader → mgl_config_gen.h → 编译生效
```

CMake会在配置阶段自动执行`gencmake`，并通过`CMAKE_CONFIGURE_DEPENDS`监听`.config`变化，不需要手动同步变量列表。

## 添加新平台
- Kconfig — choice 块中加 config MGL_PLATFORM_XXX
- Kconfig — 平台菜单中加osource "platform/xxx/Kconfig"
- platform/xxx/Kconfig — 平台特有配置
- platform/xxx/CMakeLists.txt — 编译配置
## 添加新配置项
```
Kconfig 中加 config MGL_XXX 定义
mgl_config.h 中通过 #include "mgl_config_gen.h" 自动获得宏定义
CMake可直接使用同名变量（由mgl_config_gen.cmake生成）
```