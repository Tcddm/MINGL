#include "mgl_label.h"

static void draw(mgl_draw_ctx_t *ctx) {
    mgl_widget_t *self=ctx->widget;
    mgl_label_t *label=container_of(self,mgl_label_t,base);
    mgl_ctx_draw_text_box(ctx,&self->bounds,&label->text_style,
                          label->text,label->font,&label->painter);
}

static void measure(mgl_widget_t *self,
                          mgl_measure_constraint_t cw,
                          mgl_measure_constraint_t ch,
                          mgl_coord_t *out_w,mgl_coord_t *out_h) {
    mgl_label_t *label=container_of(self,mgl_label_t,base);
    const mgl_font_t *font=label->font;
    const char *text=label->text;
    mgl_coord_t text_w=0;
    mgl_coord_t text_h=0;
    if(font&&text){
        mgl_coord_t max_w=(cw.mode==MGL_MEASURE_NONE)?32767:cw.value;
        mgl_font_measure_text_box(font,text,&label->text_style,max_w,&text_w,&text_h);
    }

    MGL_MEASURE_RESOLVE(self->pref_w,text_w,cw,out_w);
    MGL_MEASURE_RESOLVE(self->pref_h,text_h,ch,out_h);
}

static const mgl_widget_vtable_t vtable={
        .draw=draw,
        .measure=measure
};
void *mgl_label_init(void *memory,const void *args){
    const mgl_label_args_t *label_args=(const mgl_label_args_t *)args;
    mgl_label_t *label=container_of(memory,mgl_label_t,base);

    mgl_widget_init(&label->base,&vtable,"label",NULL);


    label->text=label_args->text;
    label->font=label_args->font;
    MGL_WIDGET_TEXT_STYLE_FIELD_HANDLE(label,label_args);

    MGL_WIDGET_BASE_FIELD_HANDLE(label,label_args);
    MGL_WIDGET_PAINTER_FIELD_HANDLE_DEFAULT(label,label_args,MGL_THEME_FG());

    return &label->base;
}
