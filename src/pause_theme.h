#ifndef VP_PAUSE_THEME
#define VP_PAUSE_THEME
/* The pause screen and the two bottom rows share their palette and
   selection ramp. The Windows launcher's theme remains independent. */
enum {
    ESC_PANEL=0x20212c, ESC_FOOT=0x191a23, ESC_RULE=0x40414b,
    ESC_TEXT=0xe6e6ec, ESC_MUTED=0xc6c6ce, ESC_DARK=0x30313c,
    ESC_LIGHT=0xe8e8ea, ESC_FADE=0x535460, ESC_ACCENT=0xfa85ad,
    ESC_MOTIF=0x2a2b36
};
static void tint(const vise_draw_api_v1 *d,float x,float y,float w,float h,uint32_t a,uint32_t b,float f){
    float c[3];
    for(int i=0;i<3;i++){
        int k=16-8*i;
        c[i]=(((a>>k)&255)*(1-f)+((b>>k)&255)*f)/255.f;
    }
    d->draw_rect(d->ctx,x,y,w,h,c[0],c[1],c[2],1,0);
}
static void focus_bar(const vise_draw_api_v1 *d,float x,float y,float w,float h){
    /* One solid left segment, then one band per distinct shade. Each
       covers the next pixel edge to avoid hairlines at fractional DPI. */
    float start=.41f*w,step=(w-start)/149.f;
    tint(d,x,y,start+2.f,h,ESC_LIGHT,ESC_LIGHT,0);
    for(int i=1;i<=149;i++){
        float l=start+step*(i-1),r=start+step*i+2.f;
        if(r>w)r=w;
        tint(d,x+l,y,r-l,h,ESC_LIGHT,ESC_FADE,i/149.f);
    }
}
static void opaque_rect(const vise_draw_api_v1 *d,float x,float y,float w,float h,uint32_t rgb){
    d->draw_rect(d->ctx,x,y,w,h,((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f,1,0);
}
static void pause_surface(const vise_draw_api_v1 *d){
    /* Clear the entire client area, including both native prompt strips
       and any extra width outside the 16:9 layout. No scene sampling. */
    opaque_rect(d,0,0,d->viewport_width,d->viewport_height,ESC_PANEL);
}
#endif
