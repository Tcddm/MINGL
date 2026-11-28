#include "mgl_overlay_default.h"
#include "page/mgl_page_manager.h"
#include "widget/layout/mgl_linear_layout.h"
#include "widget/label/mgl_label.h"
#include "painter/mgl_solid_painter.h"

#if MGL_OVERLAY_TOAST_ENABLED
MGL_COMPONENT(overlay_toast,
    MGL_LINEAR_LAYOUT(
        .direction=MGL_LINEAR_HORIZONTAL,
        .id=MGL_OVERLAY_ID_TOAST,
        .hidden=1,
        .cross_align=MGL_ALIGN_CENTER,
        .round_radius=10,
        .margin=((mgl_margin_t){0,0,40,0}),
        .painter=MGL_SOLID_PAINTER_TEMP(MGL_COLOR(50,50,50)),
        .children=MGL_CHILDREN(
            MGL_LABEL(
                .id=1,
                .text=MGL_STR(""),
                .painter=MGL_SOLID_PAINTER_TEMP(MGL_COLOR_WHITE),
                .margin=((mgl_margin_t){8,12,8,12})
            )
        )
    )
);
#else
#define overlay_toast NULL
#endif

MGL_PAGE_WIDGETS_START(mgl_make_default_overlay)
MGL_ROOT(
    MGL_LINEAR_LAYOUT(
        .pref_w=g_mgl_screen_width,
        .pref_h=g_mgl_screen_height,
        .main_align=MGL_ALIGN_END,
        .cross_align=MGL_ALIGN_CENTER,
        .direction=MGL_LINEAR_VERTICAL,
        .children=MGL_CHILDREN(
            overlay_toast
        )
    )
)
MGL_PAGE_WIDGETS_END()
