#include "mgl_draw_ctx_text.h"

static void draw_glyph_run(mgl_draw_ctx_t *ctx,
                           mgl_coord_t base_x,mgl_coord_t y,
                           int run_start,int run_end,
                           const mgl_painter_t *painter){
    int w_run=run_end-run_start;
    if(run_start>=0){
        mgl_ctx_fill_rect(ctx,(mgl_coord_t)(base_x+run_start),y,
                          (mgl_coord_t)w_run,1,painter);
    }
}

static int scan_byte_runs(mgl_draw_ctx_t *ctx,
                          mgl_coord_t base_x,mgl_coord_t y,
                          uint8_t byte,int start_bit,int n_bits,int xx,
                          const mgl_painter_t *painter){
    int run_start=-1;
    int end=xx+n_bits;
    int bi=start_bit;
    while(xx<end){
        if((byte >> bi) & 1){
            if(run_start<0){
                run_start=xx;
            }
        }else{
            draw_glyph_run(ctx,base_x,y,run_start,xx,painter);
            run_start=-1;
        }
        xx++;
        bi--;
    }
    draw_glyph_run(ctx,base_x,y,run_start,xx,painter);
    return n_bits;
}

static void draw_glyph_row_1bpp(mgl_draw_ctx_t *ctx,
                                mgl_coord_t base_x,mgl_coord_t y,
                                const uint8_t *row_bmp,int w,
                                const mgl_painter_t *painter){
    int xx=0;
    while(xx<w){
        int byte_idx=xx >> 3;
        int start_bit=7-(xx & 7);
        uint8_t byte=row_bmp[byte_idx];
        int bits_left=w-xx;
        int in_this_byte=(start_bit+1<bits_left)
                           ? start_bit+1 : bits_left;

        if(in_this_byte==8&&byte==0){
            xx+=8;
            continue;
        }
        if(in_this_byte==8&&byte==0xFF){
            draw_glyph_run(ctx,base_x,y,xx,xx+8,painter);
            xx+=8;
            continue;
        }
        scan_byte_runs(ctx,base_x,y,byte,start_bit,in_this_byte,xx,painter);
        xx+=in_this_byte;
    }
}

static void mgl_draw_glyph(mgl_draw_ctx_t *ctx,mgl_coord_t x,mgl_coord_t y,uint8_t flags,const mgl_glyph_t *glyph,const mgl_font_t *font,const mgl_painter_t *painter){
    mgl_coord_t px=(mgl_coord_t)(x+glyph->ofs_x);
    mgl_coord_t py=(mgl_coord_t)(y+glyph->ofs_y);
    const uint8_t *bmp=font->bmp+glyph->ofs_bmp;
    uint8_t w=glyph->w;
    uint8_t h=glyph->h;
    uint8_t bpp=font->bpp;
    switch (bpp) {
        case 1:{
            int bytes_per_row=(w + 7) >> 3;
            for(int yy=0;yy<h;yy++){
                draw_glyph_row_1bpp(ctx,px,(mgl_coord_t)(py+yy),
                                    bmp+yy*bytes_per_row,w,painter);
            }
            break;
        }
        case 8:
            //暂不支持
            break;
        default:
            return;
    }
}
static uint32_t mgl_utf8_decode(const char **str){
    const uint8_t *s=(const uint8_t*)*str;
    uint32_t code=0;
    if (*s<0x80){
        code=*s++;
    }else if (*s<0xE0){
        code=((s[0]&0x1F)<<6)|(s[1]&0x3F);
        s+=2;
    }else if(*s<0xF0){
        code=((s[0]&0x0F)<<12)|((s[1]&0x3F)<<6)|(s[2]&0x3F);
        s+=3;
    }else{
        code=0xFFFD;
        s+=4;
    }
    *str=(const char*)s;
    return code;
}
static int mgl_glyph_cmp(const void *a,const void *b) {
    const mgl_glyph_t *ga=(const mgl_glyph_t*)a;
    const mgl_glyph_t *gb=(const mgl_glyph_t*)b;
    if (ga->code_point<gb->code_point){return -1;}
    if (ga->code_point>gb->code_point){return 1;}
    return 0;
}
static const mgl_glyph_t *mgl_font_find_glyph(const mgl_font_t *font,uint32_t code){
    mgl_glyph_t key={.code_point=code};
    return (const mgl_glyph_t *)binary_search(
            font->glyphs,
            font->glyph_count,
            sizeof(mgl_glyph_t),
            &key,
            mgl_glyph_cmp
    );
}
static mgl_coord_t mgl_text_char_adv(const mgl_font_t *font,uint32_t code){
    const mgl_glyph_t *glyph=mgl_font_find_glyph(font,code);
    if(glyph){return glyph->adv;}
    return (mgl_coord_t)(font->font_size+1);
}
static bool mgl_text_is_space(uint32_t code){
    return code==' '||code=='\t';
}
static bool mgl_text_is_break_char(uint32_t code){
    switch(code){
        case ' ':case '\t':
        case ',':case '.':case ';':case ':':
        case '-':case '_':case ')':case ']':case '}':
            return true;
        default:
            return false;
    }
}
static mgl_coord_t mgl_text_ellipsis_dot(const mgl_font_t *font){
    mgl_coord_t dot=(mgl_coord_t)(font->font_size/8);
    if(dot<1){return (mgl_coord_t)1;}
    return dot;
}
static mgl_coord_t mgl_text_ellipsis_width(const mgl_font_t *font){
    const mgl_glyph_t *glyph=mgl_font_find_glyph(font,0x2026);
    if(glyph){return glyph->adv;}
    glyph=mgl_font_find_glyph(font,'.');
    if(glyph){return (mgl_coord_t)(glyph->adv*3);}
    return (mgl_coord_t)(mgl_text_ellipsis_dot(font)*5);
}

typedef struct{
    const char *start;
    const char *end;
    const char *next;
    mgl_coord_t width;
    bool has_more;
    bool truncated;
} mgl_text_line_t;

static mgl_text_line_t mgl_text_layout_line(const mgl_font_t *font,
                                            const char *str,
                                            mgl_coord_t max_w,
                                            mgl_text_wrap_t wrap,
                                            mgl_coord_t reserve_w){
    mgl_text_line_t line={.start=str,.end=str,.next=str,.width=0,.has_more=false,.truncated=false};
    const char *p=str;

    for(;;){
        const char *q=p;
        uint32_t code=mgl_utf8_decode(&q);
        if(code=='\r'){p=q;continue;}
        if(wrap!=MGL_TEXT_WRAP_NONE&&mgl_text_is_space(code)){p=q;continue;}
        break;
    }
    line.start=p;
    line.end=p;
    line.next=p;
    if(!*p){return line;}

    mgl_coord_t available=-1;
    if(wrap!=MGL_TEXT_WRAP_NONE||reserve_w>0){
        available=(mgl_coord_t)(max_w-reserve_w);
        if(available<0){available=0;}
    }

    const char *best_end=NULL;
    const char *best_next=NULL;
    mgl_coord_t best_width=0;
    mgl_coord_t width=0;

    while(*p){
        const char *q=p;
        uint32_t code=mgl_utf8_decode(&q);
        if(code=='\n'){
            line.end=p;
            line.next=q;
            line.width=width;
            line.has_more=(*q!='\0');
            return line;
        }
        if(code=='\r'){p=q;continue;}

        mgl_coord_t adv=mgl_text_char_adv(font,code);
        if(available>=0&&(mgl_coord_t)(width+adv)>available&&p!=line.start){
            if(wrap==MGL_TEXT_WRAP_WORD&&best_end!=NULL&&best_next!=NULL){
                line.end=best_end;
                line.next=best_next;
                line.width=best_width;
                line.has_more=(*best_next!='\0');
                line.truncated=(reserve_w>0);
                return line;
            }
            line.end=p;
            line.width=width;
            line.truncated=true;
            if(wrap==MGL_TEXT_WRAP_NONE){
                const char *r=p;
                while(*r&&*r!='\n'){r++;}
                line.next=(*r=='\n')?(r+1):r;
            }else{
                line.next=p;
            }
            line.has_more=(*line.next!='\0');
            return line;
        }

        if(wrap==MGL_TEXT_WRAP_WORD&&mgl_text_is_break_char(code)){
            if(mgl_text_is_space(code)){
                if(p>line.start){
                    best_end=p;
                    best_next=q;
                    best_width=width;
                }
            }else{
                best_end=q;
                best_next=q;
                best_width=(mgl_coord_t)(width+adv);
            }
        }

        width=(mgl_coord_t)(width+adv);
        p=q;
    }
    line.end=p;
    line.next=p;
    line.width=width;
    line.has_more=false;
    return line;
}

static void mgl_text_draw_range(mgl_draw_ctx_t *ctx,mgl_coord_t x,mgl_coord_t y,uint8_t flags,const char *str,const char *end,const mgl_font_t *font,const mgl_painter_t *painter){
    mgl_coord_t current_x=x;
    const char *p=str;
    while(p<end&&*p&&*p!='\n'){
        uint32_t code=mgl_utf8_decode(&p);
        if(code=='\r'){continue;}
        const mgl_glyph_t *glyph=mgl_font_find_glyph(font,code);
        if(glyph!=NULL){
            mgl_draw_glyph(ctx,current_x,y,flags,glyph,font,painter);
            current_x=(mgl_coord_t)(current_x+glyph->adv);
        }else{
            mgl_coord_t sz=font->font_size;
            mgl_ctx_fill_rect(ctx,current_x,(mgl_coord_t)(y-font->baseline),sz,sz,painter);
            current_x=(mgl_coord_t)(current_x+sz+1);
        }
    }
}
static void mgl_text_draw_ellipsis(mgl_draw_ctx_t *ctx,mgl_coord_t x,mgl_coord_t y,uint8_t flags,const mgl_font_t *font,const mgl_painter_t *painter){
    const mgl_glyph_t *glyph=mgl_font_find_glyph(font,0x2026);
    if(glyph){
        mgl_draw_glyph(ctx,x,y,flags,glyph,font,painter);
        return;
    }
    glyph=mgl_font_find_glyph(font,'.');
    if(glyph){
        for(int i=0;i<3;i++){
            mgl_draw_glyph(ctx,(mgl_coord_t)(x+i*glyph->adv),y,flags,glyph,font,painter);
        }
        return;
    }
    mgl_coord_t dot=mgl_text_ellipsis_dot(font);
    mgl_coord_t step=(mgl_coord_t)(dot*2);
    for(int i=0;i<3;i++){
        mgl_ctx_fill_rect(ctx,(mgl_coord_t)(x+i*step),(mgl_coord_t)(y-dot),dot,dot,painter);
    }
}
static void mgl_text_draw_line(mgl_draw_ctx_t *ctx,mgl_coord_t x,mgl_coord_t y,uint8_t flags,const char *str,const mgl_font_t *font,const mgl_painter_t *painter){
    mgl_coord_t current_x=x;
    while(*str&&*str!='\n'){
        uint32_t code=mgl_utf8_decode(&str);
        if(code=='\r'){continue;}
        const mgl_glyph_t *glyph=mgl_font_find_glyph(font,code);
        if(glyph!=NULL){
            mgl_draw_glyph(ctx,current_x,y,flags,glyph,font,painter);
            current_x=(mgl_coord_t)(current_x+glyph->adv);
        }else{
            mgl_coord_t sz=font->font_size;
            mgl_ctx_fill_rect(ctx,current_x,(mgl_coord_t)(y-font->baseline),sz,sz,painter);
            current_x=(mgl_coord_t)(current_x+sz+1);
        }
    }
}
void mgl_ctx_draw_text(mgl_draw_ctx_t *ctx,mgl_coord_t x,mgl_coord_t y,uint8_t flags,const char *str,const mgl_font_t *font,const mgl_painter_t *painter){
    if(!str||!font){return;}
    mgl_coord_t baseline=y;
    const char *p=str;
    for(;;){
        mgl_text_draw_line(ctx,x,baseline,flags,p,font,painter);
        while(*p&&*p!='\n'){p++;}
        if(!*p){break;}
        p++;
        baseline=(mgl_coord_t)(baseline+font->font_size);
    }
}
void mgl_ctx_draw_text_box(mgl_draw_ctx_t *ctx,const mgl_rect_t *box,
                           const mgl_text_style_t *style,
                           const char *str,const mgl_font_t *font,
                           const mgl_painter_t *painter){
    if(!box||!style||!str||!font){return;}
    if(box->w<=0||box->h<=0){return;}

    mgl_coord_t line_advance=(mgl_coord_t)(font->font_size+style->line_spacing);
    if(line_advance<font->font_size){line_advance=font->font_size;}
    mgl_coord_t ellipsis_w=mgl_text_ellipsis_width(font);

    mgl_coord_t total_lines=0;
    const char *p=str;
    for(;;){
        mgl_text_line_t line=mgl_text_layout_line(font,p,box->w,style->wrap,0);
        total_lines++;
        if(!line.has_more){break;}
        if(line.next<=p){break;}
        p=line.next;
    }
    if(total_lines<1){total_lines=1;}

    mgl_coord_t max_lines=style->max_lines;
    if(max_lines<=0){
        if(box->h>=font->font_size&&line_advance>0){
            max_lines=(mgl_coord_t)((box->h-font->font_size)/line_advance+1);
        }else{
            max_lines=1;
        }
    }
    if(max_lines<1){max_lines=1;}

    mgl_coord_t visible_lines=(mgl_coord_t)(total_lines<max_lines?total_lines:max_lines);
    bool vertical_clip=(total_lines>max_lines);

    mgl_coord_t total_h=(mgl_coord_t)(font->font_size+(visible_lines-1)*line_advance);
    mgl_coord_t v_off=0;
    if(style->align_v==MGL_TEXT_ALIGN_CENTER){v_off=(mgl_coord_t)((box->h-total_h)/2);}
    else if(style->align_v==MGL_TEXT_ALIGN_END){v_off=(mgl_coord_t)(box->h-total_h);}
    if(v_off<0){v_off=0;}

    mgl_coord_t baseline=(mgl_coord_t)(box->y+v_off+font->baseline);
    p=str;
    for(mgl_coord_t i=0;i<visible_lines;i++){
        bool last=(i==visible_lines-1);
        mgl_text_line_t line;

        if(style->wrap==MGL_TEXT_WRAP_NONE){
            line=mgl_text_layout_line(font,p,box->w,style->wrap,0);
            if(style->ellipsis==MGL_TEXT_ELLIPSIS_END
               &&(line.width>box->w||(last&&vertical_clip&&line.has_more))){
                line=mgl_text_layout_line(font,p,box->w,style->wrap,ellipsis_w);
            }
        }else{
            mgl_coord_t reserve=(mgl_coord_t)((last&&vertical_clip)?ellipsis_w:0);
            line=mgl_text_layout_line(font,p,box->w,style->wrap,reserve);
        }

        bool draw_ellipsis=(style->ellipsis==MGL_TEXT_ELLIPSIS_END)
                           &&(line.truncated||(last&&vertical_clip&&line.has_more));

        mgl_coord_t display_w=line.width;
        if(draw_ellipsis){display_w=(mgl_coord_t)(display_w+ellipsis_w);}

        mgl_coord_t h_off=0;
        if(style->align_h==MGL_TEXT_ALIGN_CENTER){h_off=(mgl_coord_t)((box->w-display_w)/2);}
        else if(style->align_h==MGL_TEXT_ALIGN_END){h_off=(mgl_coord_t)(box->w-display_w);}
        if(h_off<0){h_off=0;}

        mgl_text_draw_range(ctx,(mgl_coord_t)(box->x+h_off),baseline,style->flags,line.start,line.end,font,painter);
        if(draw_ellipsis){
            mgl_text_draw_ellipsis(ctx,(mgl_coord_t)(box->x+h_off+line.width),baseline,style->flags,font,painter);
        }

        if(!line.has_more){break;}
        p=line.next;
        baseline=(mgl_coord_t)(baseline+line_advance);
    }
}
void mgl_font_measure_text_box(const mgl_font_t *font,const char *text,
                               const mgl_text_style_t *style,
                               mgl_coord_t max_w,
                               mgl_coord_t *out_w,mgl_coord_t *out_h){
    if(out_w){*out_w=0;}
    if(out_h){*out_h=0;}
    if(!font){return;}
    mgl_text_style_t defaults={0};
    if(!style){style=&defaults;}
    if(!text){
        if(out_h){*out_h=font->font_size;}
        return;
    }

    mgl_coord_t line_advance=(mgl_coord_t)(font->font_size+style->line_spacing);
    if(line_advance<font->font_size){line_advance=font->font_size;}

    const char *p=text;
    mgl_coord_t lines=0;
    mgl_coord_t max_line_w=0;
    for(;;){
        mgl_text_line_t line=mgl_text_layout_line(font,p,max_w,style->wrap,0);
        if(line.width>max_line_w){max_line_w=line.width;}
        lines++;
        if(!line.has_more){break;}
        if(line.next<=p){break;}
        p=line.next;
    }
    if(lines<1){lines=1;}
    if(style->max_lines>0&&lines>style->max_lines){lines=style->max_lines;}

    if(out_w){
        mgl_coord_t w=max_line_w;
        bool clamp=(style->wrap!=MGL_TEXT_WRAP_NONE)
                   ||(style->ellipsis==MGL_TEXT_ELLIPSIS_END);
        if(clamp&&max_w>0&&w>max_w){w=max_w;}
        *out_w=w;
    }
    if(out_h){
        *out_h=(mgl_coord_t)(font->font_size+(lines-1)*line_advance);
    }
}
