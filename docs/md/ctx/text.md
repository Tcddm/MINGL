# 绘制文本

## 绘制函数
::: tip 依赖的绘制函数
[mgl_ctx_fill_rect](./base#实心矩形)
:::
### 绘制文本
<<< @/../../src/draw/mgl_draw_ctx_text.h#mgl_ctx_draw_text{c}

### 绘制多行文本
<<< @/../../src/draw/mgl_draw_ctx_text.h#mgl_ctx_draw_text_box{c}

### 文本样式
`mgl_text_style_t`统一描述对齐，行距，自动换行与省略号：

```c
mgl_text_style_t style={
    .align_h=MGL_TEXT_ALIGN_CENTER,
    .align_v=MGL_TEXT_ALIGN_CENTER,
    .wrap=MGL_TEXT_WRAP_WORD,
    .ellipsis=MGL_TEXT_ELLIPSIS_END,
    .line_spacing=2,
};
mgl_ctx_draw_text_box(ctx,&box,&style,text,font,painter);
```

- `MGL_TEXT_WRAP_WORD`：优先在空格，逗号等断点处换行，超长单词退化为按字符换行。
- `MGL_TEXT_ELLIPSIS_END`：横向放不下或纵向超出行数时，在末尾绘制`…`。
- `max_lines` 为0时由盒子高度推导最多显示行数。

## 工具函数
<<< @/../../src/draw/mgl_draw_ctx_text.h#mgl_font_measure_text_box{c}
