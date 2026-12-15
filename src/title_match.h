/* Only the lower-right part of the foreground game's client area is
   needed. All dimensions below are normalized by the client height. */
#include <stdint.h>
static int strip_width(int h){return h*56/100;}
static int strip_height(int h){return h*11/100;}
static int between(int x,int a,int b){return x>=a&&x<=b;}
static int fixed_picker(const uint32_t *bgra,int h){
    if(!bgra||h<400||h>9000)return 0;
    int w=strip_width(h),rows=strip_height(h),dark=0,light=0,top=rows,bottom=-1;
    int first[4]={w,w,w,w},last[4]={0},pixels[4]={0},peak[4]={0};
    for(int x=0;x<w;x++){
        int n=0;
        for(int y=0;y<rows;y++){
            uint32_t c=bgra[y*w+x];int r=(c>>16)&255,g=(c>>8)&255,b=c&255;
            if(r>=10&&r<=65&&g>=10&&g<=65&&b>=16&&b<=80&&b>=r&&g-r>=-7&&g-r<=12)dark++;
            if(r<153||g<153||b<153)continue;
            light++;n++;
            if(y<top)top=y;
            if(y>bottom)bottom=y;
        }
        if(!n)continue;
        int d=((w-x)*1000+h/2)/h;
        int i=d>191?0:d>150?1:d>68?2:3;
        if(first[i]==w)first[i]=x;
        last[i]=x;pixels[i]+=n;
        if(peak[i]<n)peak[i]=n;
    }
    if(!light||dark*100<86*w*rows||!between((rows-top)*1000/h,49,78)||
       !between((rows-bottom)*1000/h,15,40)||!between((bottom-top+1)*1000/h,18,37))return 0;
    for(int i=0;i<4;i++){
        if(!pixels[i])return 0;
        int width=last[i]-first[i]+1,length=width*1000/h;
        int density=pixels[i]*100/(width*(bottom-top+1));
        if(i==0){if(!between(length,172,285)||!between(density,12,65))return 0;}
        else if(i==2){if(!between(length,49,80)||!between(density,12,65))return 0;}
        else if(!between(length,14,34)||density<48||peak[i]*1000/h<15)return 0;
        if(i&&first[i]-last[i-1]<h/180)return 0;
    }
    return 1;
}
/* Detect two text blocks followed by separate keycaps, in that order.
   Use actual glyph height as scale instead of fixed absolute x boundaries.
   Require a dark field and reject scattered bright pixels from gameplay. */
static int layout(const uint32_t *p,int h){
    int w=strip_width(h),rows=strip_height(h),dark=0,top=rows,bottom=-1;
    unsigned short proj[5041]={0};
    for(int y=0;y<rows;y++){
        int n=0;
        for(int x=0;x<w;x++){
            uint32_t c=p[y*w+x];int r=(c>>16)&255,g=(c>>8)&255,b=c&255;
            if(r<80&&g<80&&b<96&&b>=r-5&&g-r>=-12&&g-r<=14)dark++;
            if(r<135||g<135||b<135)continue;
            proj[x]++;n++;
        }
        if(n>h/85){if(y<top)top=y;bottom=y;}
    }
    int line=bottom-top+1;
    if(dark*100<86*w*rows||!between(line*1000/h,15,41)||
       !between((rows-bottom)*1000/h,8,86))return 0;
    for(int threshold=27;threshold<=52;threshold+=5){
        int l[4]={0},r[4]={0},area[4]={0},peak[4]={0},n=0;
        for(int x=0;x<w;x++){
            if(proj[x]<2)continue;
            if(!n||(x-r[n-1]-1)*100>line*threshold){
                if(n==4){n=5;break;}
                l[n++]=x;
            }
            int j=n-1;
            r[j]=x;area[j]+=proj[x];if(peak[j]<proj[x])peak[j]=proj[x];
        }
        if(n!=4||!between((w-r[3])*1000/h,9,130))continue;
        int valid=1;
        for(int i=0;i<4;i++){
            int length=r[i]-l[i]+1,ratio=100*length/line,density=100*area[i]/(length*line);
            if(i%2==1){
                if(!between(ratio,61,146)||!between(density,43,105)||peak[i]*100<line*66)valid=0;
            }else if(!between(density,16,63)||!between(ratio,i?188:630,i?382:1280))valid=0;
            if(i&&(l[i]-r[i-1])*10>line*16)valid=0;
        }
        if(valid)return 1;
    }
    return 0;
}
static int is_picker(const uint32_t *p,int h){
    if(!p||h<400||h>9000)return 0;
    return layout(p,h)||fixed_picker(p,h);
}
