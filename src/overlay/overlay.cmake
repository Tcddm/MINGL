if(MGL_OVERLAY)
    list(APPEND MGL_CORE_SOURCES
            src/overlay/mgl_overlay.c
            src/overlay/mgl_overlay_default.c)
endif()

if(MGL_OVERLAY_TOAST)
    list(APPEND MGL_CORE_SOURCES src/overlay/toast/mgl_toast.c)
endif()
