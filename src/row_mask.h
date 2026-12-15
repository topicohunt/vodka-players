#ifndef VP_ROW_MASK
#define VP_ROW_MASK
/* Work in actual viewport pixels. Sample the untouched text only while
   both menu rows are dim. Never sample a selected or a substitute label. */
static int row_mask(const Probe *p,int cx,int cy,int slider,RowMask *out){
    int h=p->full_h;
    int x0=physical(cx+(slider?-24:28),h),end=physical(cx+577,h);
    int top=physical(cy-26,h)-p->origin,bot=physical(cy+27,h)-p->origin;
    if(h<640||h>5000||x0<0||end>p->width||top<2||bot+2>=p->height||
       bot-top>255||end<=x0||end-x0>=2200)return 0;
    int bg[2200],peak=0,n=0,solid=0;
    for(int x=x0;x<end;x++){
        int a=intensity(p->p[(top-2)*p->width+x]&0xffffffu);
        int b=intensity(p->p[(bot+2)*p->width+x]&0xffffffu);
        if(a>99||b>99||diff(a,b)>32)return 0;
        bg[x-x0]=(a+b+1)/2;
    }
    for(int y=top;y<bot;y++)for(int x=x0;x<end;x++){
        int c=intensity(p->p[y*p->width+x]&0xffffffu);
        if(c>peak)peak=c;
    }
    if(peak<182)return 0;
    for(int y=top;y<bot;y++){
        const uint32_t *line=p->p+y*p->width;
        int start=x0,prev=0;
        for(int x=x0;x<=end;x++){
            int alpha=0;
            if(x<end){
                int b=bg[x-x0],c=intensity(line[x]&0xffffffu);
                if(c>b+8)alpha=(c-b)*255/(peak-b);
                if(alpha>239)alpha=255;
                if(alpha>165)solid++;
            }
            if(prev==alpha)continue;
            if(prev){
                if(n>=MAX_SPANS)return 0;
                out->spans[n++]=(RowSpan){(uint16_t)(start-x0),(uint16_t)(x-start),
                                         (uint8_t)(y-top),(uint8_t)prev};
            }
            prev=alpha;start=x;
        }
    }
    if(n<32||solid<physical(95,h)||solid>(bot-top)*(end-x0)/3)return 0;
    out->n=n;out->x0=x0;out->y0=p->origin+top;
    return 1;
}
static void remember_rows(Session *s,const Probe *p,const IconStyle *a){
    if(s->mask_height&&s->mask_height!=p->full_h&&s->mask_height!= -p->full_h)InterlockedExchange(&s->mask_height,0);
    if(s->mask_height||s->choice||a->upper<2||a->early||a->selected)return;
    /* A negative height denotes a system-font fallback. Never collect
       glyphs drawn by that fallback on a subsequent frame. */
    if(row_mask(p,a->x,a->y-96,1,&s->caption[0])&&row_mask(p,a->x,a->y,0,&s->caption[1]))
        InterlockedExchange(&s->mask_height,p->full_h);
    else if(intensity(a->ink)>160)
        InterlockedExchange(&s->mask_height,-p->full_h);
}
#endif
