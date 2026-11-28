# 浮层系统

浮层（Overlay）是渲染在当前页面之上的独立页面，不进入页面栈，不受`mgl_page_push`/`mgl_page_back`影响。适合实现toast，弹窗，加载遮罩等悬浮内容。

## 配置

浮层配置位于`功能模块 → 浮层（Overlay）`。

选项|默认|说明
-|-|-
`MGL_OVERLAY`|y|浮层总开关，控制浮层页面，渲染集成和`mgl_overlay_show/hide`
`MGL_OVERLAY_STRICT`|n|关闭浮层能力后，调用对应API时编译报错，关闭时退化为返回`false`


## API

```c
bool mgl_overlay_show(mgl_widget_t *w);
bool mgl_overlay_hide(mgl_widget_t *w);
mgl_widget_t *mgl_overlay_find_widget_by_id(uint16_t id);
```

所有show/hide接口返回`bool`。返回`false`表示浮层未启用，浮层页面未初始化，或目标控件不存在。

编译期判断能力是否可用：

```c
#define MGL_OVERLAY_ENABLED (MGL_OVERLAY)
```

示例：

```c
if(!mgl_overlay_show(w)){
    //浮层不可用
}
```

## 关闭后的行为

`MGL_OVERLAY_STRICT=n`（默认）时：

- 不编译`mgl_overlay.c`，`mgl_overlay_default.c`
- `mgl_page_get_overlay()`返回`NULL`
- `mgl_overlay_show/hide()`返回`false`
- 普通页面，页面栈和渲染不受影响

`MGL_OVERLAY_STRICT=y`时：

- 内部使用的`mgl_page_get_overlay/set_overlay`仍然可用，避免框架内部代码被误伤
- 业务代码调用被关闭的`mgl_overlay_show/hide`，`mgl_overlay_find_widget_by_id`会在编译期报错

