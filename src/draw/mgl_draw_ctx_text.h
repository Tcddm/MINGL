#ifndef MGL_DRAW_CTX_TEXT_H
#define MGL_DRAW_CTX_TEXT_H

#include "mgl_draw_ctx.h"
#include "font/mgl_font.h"
#include "core/mgl_math.h"

#ifdef __cplusplus
extern "C"{
#endif

// #region mgl_text_align_t
/**
 * @brief 文本对齐方式（水平与垂直共用）
 */
typedef enum{
    MGL_TEXT_ALIGN_START=0,
    MGL_TEXT_ALIGN_CENTER,
    MGL_TEXT_ALIGN_END
} mgl_text_align_t;
// #endregion

// #region mgl_text_wrap_t
/**
 * @brief 自动换行方式
 * @note WORD为优先在断点字符处换行，超长单词退化为按字符换行
 */
typedef enum{
    MGL_TEXT_WRAP_NONE=0, ///< 不按宽度换行，只响应\n
    MGL_TEXT_WRAP_CHAR,   ///< 按字符换行，适合中英文混排
    MGL_TEXT_WRAP_WORD    ///< 优先按断点字符换行，超长单词退化为按字符
} mgl_text_wrap_t;
// #endregion

// #region mgl_text_ellipsis_t
/**
 * @brief 文本放不下时的省略方式
 */
typedef enum{
    MGL_TEXT_ELLIPSIS_NONE=0, ///< 不绘制省略号
    MGL_TEXT_ELLIPSIS_END     ///< 在末尾绘制省略号
} mgl_text_ellipsis_t;
// #endregion

// #region mgl_text_style_t
/**
 * @brief 文本绘制样式
 */
typedef struct{
    mgl_text_align_t align_h;      ///< 水平对齐
    mgl_text_align_t align_v;      ///< 垂直对齐
    mgl_text_wrap_t wrap;          ///< 自动换行方式
    mgl_text_ellipsis_t ellipsis;  ///< 放不下时是否绘制省略号
    mgl_coord_t line_spacing;      ///< 行间距（额外像素）
    mgl_coord_t max_lines;         ///< 最多显示行数，0表示由盒子高度决定
    uint8_t flags;                 ///< 文本样式（暂不支持）
} mgl_text_style_t;
// #endregion

// #region MGL_WIDGET_TEXT_STYLE_FIELD
/**
 * @brief 文本类控件可复用的样式字段与处理宏
 * @note 字段默认值为0，即左对齐，不换行，不绘制省略号
 */
#define MGL_WIDGET_TEXT_STYLE_ARGS_FIELD \
    mgl_text_align_t text_align_h; \
    mgl_text_align_t text_align_v; \
    mgl_text_wrap_t text_wrap; \
    mgl_text_ellipsis_t text_ellipsis; \
    mgl_coord_t line_spacing; \
    mgl_coord_t max_lines;

#define MGL_WIDGET_TEXT_WRAP_ARGS_FIELD \
    mgl_text_wrap_t text_wrap; \
    mgl_text_ellipsis_t text_ellipsis; \
    mgl_coord_t max_lines;

#define MGL_WIDGET_TEXT_STYLE_FIELD \
    mgl_text_style_t text_style;

#define MGL_WIDGET_TEXT_STYLE_FIELD_HANDLE(custom_widget,custom_widget_args) \
    do{ \
        custom_widget->text_style.align_h=custom_widget_args->text_align_h; \
        custom_widget->text_style.align_v=custom_widget_args->text_align_v; \
        custom_widget->text_style.wrap=custom_widget_args->text_wrap; \
        custom_widget->text_style.ellipsis=custom_widget_args->text_ellipsis; \
        custom_widget->text_style.line_spacing=custom_widget_args->line_spacing; \
        custom_widget->text_style.max_lines=custom_widget_args->max_lines; \
        custom_widget->text_style.flags=0; \
    }while(0)

#define MGL_WIDGET_TEXT_WRAP_FIELD_HANDLE(custom_widget,custom_widget_args) \
    do{ \
        custom_widget->text_style.wrap=custom_widget_args->text_wrap; \
        custom_widget->text_style.ellipsis=custom_widget_args->text_ellipsis; \
        custom_widget->text_style.max_lines=custom_widget_args->max_lines; \
    }while(0)
// #endregion

// #region mgl_ctx_draw_text
/**
 * @brief 在绘图上下文中绘制文本
 *
 * @param ctx 绘图上下文指针
 * @param x X坐标
 * @param y Y坐标（首行基线）
 * @param flags 文本样式（暂不支持）
 * @param str 文本指针（支持\n换行；左对齐、行高为font_size）
 * @param font 字体指针
 * @param painter 画笔指针
 * @note 目前只支持1bpp。需要对齐/行距/自动换行请使用mgl_ctx_draw_text_box
 */
void mgl_ctx_draw_text(mgl_draw_ctx_t *ctx,mgl_coord_t x,mgl_coord_t y,uint8_t flags,const char *str,const mgl_font_t *font,const mgl_painter_t *painter);
// #endregion

// #region mgl_ctx_draw_text_box
/**
 * @brief 在盒子里绘制文本，支持自动换行，对齐与省略号
 *
 * @param ctx 绘图上下文指针
 * @param box 目标盒子（决定边界，换行宽度与对齐参考尺寸）
 * @param style 文本样式
 * @param str 文本指针（支持\n换行\r忽略）
 * @param font 字体指针
 * @param painter 画笔指针
 * @note 文本块的偏移会被钳制到0，不会向上/向左溢出盒子
 */
void mgl_ctx_draw_text_box(mgl_draw_ctx_t *ctx,const mgl_rect_t *box,
                           const mgl_text_style_t *style,
                           const char *str,const mgl_font_t *font,
                           const mgl_painter_t *painter);
// #endregion

// #region mgl_font_measure_text_box
/**
 * @brief 获取文本在指定样式与可用宽度下所需的尺寸
 *
 * @param font 字体指针
 * @param text 文本指针（支持\n换行，\r忽略）
 * @param style 文本样式
 * @param max_w 可用宽度，换行时按此宽度断行
 * @param[out] out_w 宽度
 * @param[out] out_h 高度（首行为font_size，其余每行为font_size+line_spacing）
 * @note style 为NULL时使用默认样式（不换行，不省略）
 */
void mgl_font_measure_text_box(const mgl_font_t *font,const char *text,
                               const mgl_text_style_t *style,
                               mgl_coord_t max_w,
                               mgl_coord_t *out_w,mgl_coord_t *out_h);
// #endregion

#ifdef __cplusplus
}
#endif
#endif //MGL_DRAW_CTX_TEXT_H
