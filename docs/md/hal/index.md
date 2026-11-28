# 硬件抽象层（HAL）移植指南
硬件抽象层（HAL）是MINGL与具体硬件平台之间的桥梁。通过实现本指南中定义的极简接口，您可以将MINGL移植到任何能点亮一个像素的平台上。
## 核心职责与设计哲学
MINGL的HAL层设计遵循**最小接口原则**，它不关心您用的是什么屏幕，什么触摸芯片，什么操作系统。它只要求您提供最底层的原子操作，例如如何向屏幕写一个像素，如何获取系统时间。所有复杂的图形绘制，裁剪等逻辑，都由MINGL负责。
## 必须实现的函数
### 在指定坐标画一个点
::: warning
请尽可能保证其高效
:::
<<< @/../../src/hal/mgl_hal.h#mgl_hal_set_pixel{c}
### 返回系统上电后的毫秒时间戳
::: tip
用于动画和时间计算
:::
<<< @/../../src/hal/mgl_hal.h#mgl_hal_get_tick_ms{c}
### 将所有绘制内容刷新到物理屏幕上
::: tip
若您使用直接写屏，此函数可以为空；若使用双缓冲/单缓冲，则在此处切换缓冲区或触发DMA传输。

有关更多图形缓冲的信息请访问[图形缓冲](/core/framebuffer)
:::
<<< @/../../src/hal/mgl_hal.h#mgl_hal_flush_display{c}
### 清屏
<<< @/../../src/hal/mgl_hal.h#mgl_hal_clear_screen{c}
### 触摸
::: tip
如果不支持触摸直接返回false即可
:::
<<< @/../../src/hal/mgl_hal.h#mgl_hal_get_touch{c}
## 可选实现函数
### 填充矩形区域
::: tip
如果你有硬件加速实现请将**MGL_HW_ACCEL_FILL_RECT**设置为**1**并且实现该函数

图形化配置路径为`渲染→硬件加速→填充矩形`（仅在帧缓冲模式为无缓冲时可用）
:::
::: tip
默认实现为逐像素填充
:::
::: warning
虽然该函数是可选的，但是作为基础函数的一种还是建议提供硬件加速实现
:::
<<< @/../../src/hal/mgl_hal.h#mgl_hal_fill_rect{c}
### 位图传输
::: tip
如果你有硬件加速实现请将**MGL_HW_ACCEL_BIT_BLT**设置为**1**并且实现该函数

图形化配置路径为`渲染→硬件加速→位图传输`（仅在帧缓冲模式为无缓冲时可用）
:::
::: tip
默认实现为逐像素填充
:::
<<< @/../../src/hal/mgl_hal.h#mgl_hal_bit_blt{c}

### alpha混合
::: tip
如果你有硬件加速实现请将**MGL_HW_ACCEL_ALPHA_BLEND**设置为**1**并且实现以下所有函数

图形化配置路径为`渲染→硬件加速→Alpha 混合`（仅在帧缓冲模式为无缓冲时可用）
:::
::: tip
默认实现为alpha<128不绘制，否则直接绘制
:::
<<< @/../../src/hal/mgl_hal.h#mgl_hal_fill_rect_alpha{c}

<<< @/../../src/hal/mgl_hal.h#mgl_hal_bit_blt_alpha{c}

以下函数为便捷函数：

<<< @/../../src/hal/mgl_hal.h#mgl_hal_set_pixel_alpha{c}



