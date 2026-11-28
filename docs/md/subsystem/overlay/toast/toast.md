# Toast

Toast是基于浮层系统的轻量提示控件。默认浮层页面底部包含一个toast容器（`MGL_OVERLAY_ID_TOAST`），`mgl_toast_show()`会更新容器内的文本，显示浮层，并在指定时间后自动隐藏。

## 配置

Toast配置位于`功能模块 → 浮层（Overlay）`。

选项|默认|说明
-|-|-
`MGL_OVERLAY_TOAST`|y|Toast控件开关，控制`mgl_toast.c`和默认浮层中的toast容器

`MGL_OVERLAY_TOAST`依赖`MGL_OVERLAY`和`MGL_TIMER_MAX_ACTIVE>0`。浮层关闭或定时器关闭时，Toast不可用。

## API

```c
bool mgl_toast_show(const char *str,uint32_t duration_ms);
```

`str`为显示文本，`duration_ms`为显示时长（毫秒）。

返回`false`表示浮层未启用、Toast未启用、浮层页面未初始化，或找不到toast容器/文本控件。

编译期判断能力是否可用：

```c
#define MGL_OVERLAY_TOAST_ENABLED (MGL_OVERLAY && MGL_OVERLAY_TOAST)
```

## 示例

在动作处理中显示提示：

```c
MGL_HANDLE_SINGLE_ACTION_BEGIN(on_save,mgl_button_t,MGL_ACTION_CLICK)
    if(!mgl_toast_show("已保存",1000)){
        //浮层或toast不可用
    }
MGL_HANDLE_SINGLE_ACTION_END()
```

需要严格依赖Toast时，也可以使用编译期判断：

```c
#if MGL_OVERLAY_TOAST_ENABLED
    mgl_toast_show("已保存",1000);
#endif
```

## 关闭后的行为

`MGL_OVERLAY_STRICT=n`（默认）时，`mgl_toast_show()`返回`false`，不会显示任何内容。

`MGL_OVERLAY_STRICT=y`时，调用`mgl_toast_show()`会在编译期报错。

## 自定义浮层页面

如果注册了名为`overlay`的自定义页面，默认浮层页面不会被使用。此时需要在该页面中自行放置一个id为`MGL_OVERLAY_ID_TOAST`的容器，并在容器内放置id为`1`的标签控件，否则`mgl_toast_show()`返回`false`。

默认浮层页面的toast容器位于屏幕底部居中，深灰背景、白色文本，圆角10。
