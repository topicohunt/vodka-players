static void icon_stroke(const vise_draw_api_v1 *d,float x,float y,float s,int a,int b,int c,int e,uint32_t ink){
    d->draw_line(d->ctx,x+a*s,y+b*s,x+c*s,y+e*s,
        (ink>>16)/255.f,((ink>>8)&255)/255.f,(ink&255)/255.f,1,3.35f*s);
}
static void draw_swap(const vise_draw_api_v1 *d,int cx,int cy,uint32_t ink){
    float s=d->viewport_height/1440.f,x=(cx+.5f)*s,y=(cy+.5f)*s;
    for(int dir=-1;dir<=1;dir+=2){
        icon_stroke(d,x,y,s,-17*dir,-7*dir,16*dir,-7*dir,ink);
        icon_stroke(d,x,y,s,17*dir,-7*dir,8*dir,-16*dir,ink);
        icon_stroke(d,x,y,s,17*dir,-7*dir,8*dir,2*dir,ink);
    }
}
/* When crossing the bottom edge we compose a complete row, its caption
   and arrows from ONE focus value. Never cover the icon with a sampled
   square from the preceding (dark or bright) frame. */
static void background(const vise_draw_api_v1 *d,float z,int x,int y,int lit,const uint32_t *rail){
    if(lit){
        focus_bar(d,(x-42)*z,(y-42)*z,640*z,85*z);
    }else{
        for(int j=0;j<6;j++)for(int i=0;i<6;i++)
            tint(d,(x-46+108*i)*z,(y-45+15*j)*z,108*z+.55f,15*z+.55f,
                 rail[i],rail[i+6],(j+.5f)/6.f);
    }
}
static void row_caption(const vise_draw_api_v1 *d,Session *v,int which,int x,int y,uint32_t ink){
    float z=d->viewport_height/1440.f;
    const RowMask *a=&v->caption[which];
    if(InterlockedCompareExchange(&v->mask_height,0,0)==(int)(d->viewport_height+.5f)&&
       a->n>0&&a->n<=MAX_SPANS){
        int count=a->n;
        float red=((ink>>16)&255)/255.f,green=((ink>>8)&255)/255.f,blue=(ink&255)/255.f;
        for(int i=0;i<count;i++){
            RowSpan span=a->spans[i];
            d->draw_rect(d->ctx,(float)(a->x0+span.x),(float)(a->y0+span.y),span.w,1,
                         red,green,blue,span.alpha/255.f,0);
        }
        return;
    }
    if(!which){
        for(int j=-1;j<=1;j++){
            int knob=(j==0?4:j==-1?-3:-7);
            icon_stroke(d,x*z,y*z,z,13*j,-17,13*j,17,ink);
            d->draw_rect(d->ctx,(x+13*j-5)*z,(y+knob-5)*z,10*z,10*z,
                ((ink>>16)&255)/255.f,((ink>>8)&255)/255.f,(ink&255)/255.f,1,5*z);
        }
    }
    const char *s=which?TX(change):TX(stockSettings);
    if(!draw_system(d,s,(x+33)*z-2-(int)(36*z+.5f)/16,(y-18)*z,541*z,36*z,ink,0)){
        float w=0,h=0;
        d->measure_text(d->ctx,view(s),1,&w,&h);
        if(w>0&&h>0){
            float scale=33*z/h;
            if(w*scale>541*z)scale=541*z/w;
            d->draw_text(d->ctx,(x+33)*z,(y-17)*z,view(s),scale,
              ((ink>>16)&255)/255.f,((ink>>8)&255)/255.f,(ink&255)/255.f,1,0);
        }
    }
}
static void show_swap(const vise_draw_api_v1 *d,Session *v,DWORD now){
    LONG stamp=InterlockedCompareExchange(&v->icon_stamp,0,0);
    if(!stamp||now-(DWORD)stamp>145)return;
    LONG x=v->icon_x,y=v->icon_y,upper=v->upper,choice=v->choice;
    int repair=v->cover&&v->repair;
    uint32_t rail[12];
    for(int i=0;i<12;i++)rail[i]=(uint32_t)v->rail[i];
    if(x<40||x>131||y<880||y>932||!InterlockedCompareExchange(&v->icon_stamp,0,0))return;
    if(upper>1)choice=AUTO_ROW;
    /* A transient gap must not hide a genuine new selection forever. */
    if(upper<0&&!v->cover&&!choice)return;
    float z=d->viewport_height/1440.f;
    int profile=choice==TO_PROFILE||choice==AT_PROFILE||(!choice&&!v->cover&&upper==0);
    unsigned ink=profile?ESC_DARK:ESC_TEXT;
    if(choice==TO_PROFILE||choice==TO_SETTINGS){
        background(d,z,x,y-96,!profile,rail);
        row_caption(d,v,0,x,y-96,profile?ESC_TEXT:ESC_DARK);
    }
    if(!choice&&!repair&&!profile&&!v->mask_height&&upper!=1)return;
    background(d,z,x,y,profile,rail);
    row_caption(d,v,1,x,y,ink);
    draw_swap(d,x,y,ink);
}
