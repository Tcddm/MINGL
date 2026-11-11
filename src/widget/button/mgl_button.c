#include "mgl_button.h"
static void draw(mgl_draw_ctx_t *ctx){
    mgl_widget_t *self=ctx->widget;
    mgl_button_t *button=container_of(self,mgl_button_t,base);
    mgl_painter_t bg=mgl_theme_painter_resolve(&button->background);
    if(button->state==MGL_BUTTON_STATE_PRESSED){
        bg.solid_color.value=(bg.solid_color.value>>1)&0x7BEF;
    }
    mgl_ctx_fill_round_rect(ctx,self->bounds.x,self->bounds.y,
                                self->bounds.w,self->bounds.h,
                                button->round_radius,&bg);
    mgl_coord_t content_x=(mgl_coord_t)(self->bounds.x+button->padding);
    mgl_coord_t content_y=(mgl_coord_t)(self->bounds.y+button->padding);
    mgl_coord_t content_w=(mgl_coord_t)(self->bounds.w-button->padding*2);
    mgl_coord_t content_h=(mgl_coord_t)(self->bounds.h-button->padding*2);

    mgl_layout_item_t items[2];
    uint8_t count=0;

    if(button->bmp){
        items[count].width=button->bmp->w;
        items[count].height=button->bmp->h;
        count++;
    }

    if(button->text&&button->font){
        mgl_coord_t text_w=0,text_h=0;
        mgl_coord_t text_max_w=content_w;
        if(button->bmp){
            text_max_w=(mgl_coord_t)(text_max_w-button->bmp->w-button->spacing);
        }
        if(text_max_w<0){text_max_w=0;}
        mgl_font_measure_text_box(button->font,button->text,&button->text_style,
                                  text_max_w,&text_w,&text_h);
        items[count].width=text_w;
        items[count].height=text_h;
        count++;
    }

    mgl_coord_t cross=0;
    for(uint8_t i=0;i<count;i++){
        if(items[i].height>cross){cross=items[i].height;}
    }

    mgl_layout_linear_layout(items,count,MGL_LINEAR_HORIZONTAL,button->spacing,
                             MGL_ALIGN_CENTER,
                             MGL_ALIGN_CENTER,
                             content_x,content_y,content_h,content_w);

    uint8_t idx=0;

    if(button->bmp){
        mgl_coord_t icon_y=(mgl_coord_t)(content_y+(content_h-button->bmp->h)/2);
        mgl_ctx_draw_bitmap(ctx,items[idx].bounds.x,icon_y,
                            button->bmp,MGL_COLOR_TRANSPARENT);
        idx++;
    }

    if(button->text&&button->font){
        mgl_ctx_draw_text_box(ctx,&items[idx].bounds,&button->text_style,
                              button->text,button->font,&button->foreground);
    }


}

static void measure(mgl_widget_t *self,
                           mgl_measure_constraint_t cw,
                           mgl_measure_constraint_t ch,
                           mgl_coord_t *out_w,mgl_coord_t *out_h){
    mgl_button_t *button=container_of(self,mgl_button_t,base);

    mgl_layout_item_t items[2];
    uint8_t count=0;

    if(button->bmp){
        items[count].width=button->bmp->w;
        items[count].height=button->bmp->h;
        count++;
    }

    if(button->text&&button->font){
        mgl_coord_t text_w=0,text_h=0;
        mgl_coord_t avail=32767;
        if(cw.mode!=MGL_MEASURE_NONE&&cw.value>button->padding*2){
            avail=(mgl_coord_t)(cw.value-button->padding*2);
        }
        if(button->bmp){
            avail=(mgl_coord_t)(avail-button->bmp->w-button->spacing);
            if(avail<0){avail=0;}
        }
        mgl_font_measure_text_box(button->font,button->text,&button->text_style,
                                  avail,&text_w,&text_h);
        items[count].width=text_w;
        items[count].height=text_h;
        count++;
    }

    mgl_coord_t content_w=0,content_h=0;
    if(count>0){
        mgl_layout_linear_measure(items,count,MGL_LINEAR_HORIZONTAL,
                                  button->spacing,&content_w,&content_h);
    }


    mgl_coord_t natural_w=(mgl_coord_t)(content_w+button->padding*2);
    mgl_coord_t natural_h=(mgl_coord_t)(content_h+button->padding*2);

    MGL_MEASURE_RESOLVE(self->pref_w, natural_w, cw, out_w);
    MGL_MEASURE_RESOLVE(self->pref_h, natural_h, ch, out_h);
}

// #region on_event
static bool on_event(mgl_widget_t *self,const mgl_event_t *event){
    mgl_button_t *button=container_of(self,mgl_button_t,base);

    if(event->type==MGL_EVENT_TOUCH_DOWN){
        button->state=MGL_BUTTON_STATE_PRESSED;
        mgl_widget_set_dirty(self);
        return true;
    }

    if(event->type==MGL_EVENT_TOUCH_UP){
        button->state=MGL_BUTTON_STATE_NORMAL;
        mgl_widget_set_dirty(self);
        return true;
    }
    return false;
}
// #endregion

static const mgl_widget_vtable_t vtable={
        .draw=draw,
        .on_event=on_event,
        .measure=measure
};
void *mgl_button_init(void *memory,const void *args){
    const mgl_button_args_t *button_args=(const mgl_button_args_t *)args;
    mgl_button_t *button= container_of(memory,mgl_button_t,base);

    mgl_widget_init(&button->base,&vtable,"button",NULL);


    button->text=button_args->text;
    button->font=button_args->font;
    button->bmp=button_args->bmp;
    MGL_WIDGET_FIELD_HANDLE_DEFAULT(button,button_args,spacing,MGL_BUTTON_DEFAULT_SPACING);
    MGL_WIDGET_FIELD_HANDLE_DEFAULT(button,button_args,padding,MGL_BUTTON_DEFAULT_PADDING);

    button->text_style=(mgl_text_style_t){
        .align_h=MGL_TEXT_ALIGN_CENTER,
        .align_v=MGL_TEXT_ALIGN_CENTER,
    };
    MGL_WIDGET_TEXT_WRAP_FIELD_HANDLE(button,button_args);

    MGL_WIDGET_BASE_FIELD_HANDLE(button,button_args);
    MGL_WIDGET_ROUND_RADIUS_FIELD_HANDLE(button,button_args);
    MGL_WIDGET_PAINTER_FIELD_HANDLE_NAME_DEFAULT(button,button_args,foreground,MGL_THEME_FG());
    MGL_WIDGET_PAINTER_FIELD_HANDLE_NAME_DEFAULT(button,button_args,background,MGL_THEME_ACCENT());
    return &button->base;
}