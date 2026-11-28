#ifndef MGL_OVERLAY_H
#define MGL_OVERLAY_H

#include "mgl_config.h"
#include "page/mgl_page.h"

#ifdef __cplusplus
extern "C"{
#endif

typedef enum {
    MGL_OVERLAY_ID_TOAST=1001,
} mgl_overlay_id_t;

#define MGL_OVERLAY_ENABLED (MGL_OVERLAY)
#define MGL_OVERLAY_TOAST_ENABLED (MGL_OVERLAY && MGL_OVERLAY_TOAST)

#if MGL_OVERLAY
mgl_page_t *mgl_page_get_overlay(void);
void mgl_page_set_overlay(mgl_page_t *page);
mgl_widget_t *mgl_overlay_find_widget_by_id(uint16_t id);
bool mgl_overlay_show(mgl_widget_t *w);
bool mgl_overlay_hide(mgl_widget_t *w);
#else
//内部基础设施始终提供空实现，避免严格模式误伤渲染/事件/页面管理
static inline mgl_page_t *mgl_page_get_overlay(void){ return NULL;}
static inline void mgl_page_set_overlay(mgl_page_t *page){(void)page;}
#if MGL_OVERLAY_STRICT
#define mgl_overlay_find_widget_by_id(...) MGL_ERROR_OVERLAY_DISABLED
#define mgl_overlay_show(...) MGL_ERROR_OVERLAY_DISABLED
#define mgl_overlay_hide(...) MGL_ERROR_OVERLAY_DISABLED
#else
static inline mgl_widget_t *mgl_overlay_find_widget_by_id(uint16_t id){
    (void)id;
    return NULL;
}
static inline bool mgl_overlay_show(mgl_widget_t *w){(void)w;return false;}
static inline bool mgl_overlay_hide(mgl_widget_t *w){(void)w;return false;}
#endif
#endif

#if MGL_OVERLAY_TOAST_ENABLED
bool mgl_toast_show(const char *str,uint32_t duration_ms);
#else
#if MGL_OVERLAY_STRICT
#define mgl_toast_show(...) MGL_ERROR_OVERLAY_TOAST_DISABLED
#else
#define mgl_toast_show(...) false
#endif
#endif

#ifdef __cplusplus
}
#endif

#endif //MGL_OVERLAY_H
