"""Supply the optional user's Esc-menu crop as the first argument.
The image is read for tests only and is not included in the package."""
import ctypes as C,tempfile,subprocess,sys
from pathlib import Path
src=r'''
#include "icon_match.h"
typedef int32_t LONG;
typedef uint32_t DWORD;
#include "session.h"
#define InterlockedCompareExchange(a,b,c) (*(a))
#include "focus.h"
int live(const uint32_t *p,int w,int h,int cx,int cy,int normal){
    uint32_t col[5000];
    int i=physical(cx-32,h);
    for(int y=0;y<h;y++)col[y]=p[y*w+i];
    Session s={.icon_stamp=1,.icon_x=cx,.icon_y=cy,.cover=normal,.focus_stamp=1};
    return inside_player(physical(cx,h),physical(cy,h),h,cx,cy)&&permitted_focus(&s,2)&&!highlight_above(col,h,0,h,cy);
}
int probe(const uint32_t *p,int w,int h,int x,int y,int mask,int opening,int *a){
    int top=physical(PROBE_Y,h);
    Probe f={p+top*w,w,physical(PROBE_BOTTOM,h)-top,h,top};
    IconStyle style={0};int ok=locate_icon(&f,x,y,mask,opening,&style);
    a[0]=style.x;a[1]=style.y;a[2]=style.ink;
    a[3]=style.cover;a[4]=style.early;a[5]=style.upper;a[6]=style.duplicate;a[7]=style.selected;return ok;
}'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'probe.c';p.write_text(src)
    subprocess.run(['gcc','-fPIC','-O2','-Wall','-Werror','-shared','-I.',str(p),'-o',d+'/p.so'],check=True)
    lib=C.CDLL(d+'/p.so')
    def find(b,w,h,x=0,y=0,mask=0,opening=0):
        a=(C.c_int*8)()
        return list(a) if lib.probe(bytes(b),w,h,x,y,mask,opening,a) else None
    assert not find(bytes(720*1440*4),720,1440)
    if len(sys.argv)>1:
        from PIL import Image
        im=Image.open(sys.argv[1]).convert('RGB')
        for h in (1440,1080,720,900,1200,1600,2160):
            w=round(h*im.width/im.height)
            b=im.resize((w,h)).tobytes('raw','BGRX')
            old=find(b,w,h)
            print('match',h,old)
            assert old and abs(old[0]-85)<=2 and abs(old[1]-906)<=2
            # Dim the synthetic signal to match the early menu fade.
            for opacity in (0.25,0.5):
                table=bytes(round(32+(i-32)*opacity) for i in range(256))
                assert find(b.translate(table),w,h),(h,opacity)
            def change(y1,y2,x1,x2,selected=False):
                v=bytearray(b)
                for j in range(round(h*y1/1440),round(h*y2/1440)):
                    for i in range(round(h*x1/1440),round(h*x2/1440)):
                        k=(j*w+i)*4
                        v[k:k+3]=bytes(255-c for c in v[k:k+3]) if selected else bytes((44,33,32))
                return v
            assert old[5:]==[6,0,0],old
            assert old[3] and old[0:2]==[85,906]
            # Early transition starts with all six upper labels and no
            # profile row yet. No unsolicited arrows outside opening.
            early=change(860,951,43,469)
            assert not find(early,w,h)
            first=find(early,w,h,opening=1)
            assert first and first[4] and first[3],(h,first)
            assert find(early,w,h,*first[:2],opening=1)[4]
            assert not find(bytes(len(early)),w,h,*first[:2],opening=1)
            # At startup even the last two rows may not yet be painted.
            upper=change(760,955,40,468)
            pre=find(upper,w,h,opening=1)
            assert pre and pre[:2]==[85,906] and pre[4],(h,pre)
            assert not find(upper,w,h)
            # Synthetic contrast inversion, no edited screenshot is saved.
            focus=find(change(864,948,43,464,True),w,h)
            assert focus and focus[3] and focus[2]>0x888888,focus
            assert find(change(768,852,43,464,True),w,h)
            blank=change(880,934,62,109)
            assert not find(blank,w,h)
            assert find(blank,w,h,old[0],old[1])
            assert find(change(880,937,116,430),w,h,old[0],old[1])[3]
            assert find(change(786,838,47,114),w,h,old[0],old[1])[3]
    if len(sys.argv)>2:
        im=Image.open(sys.argv[2]).convert('RGB')
        for h in (1440,1080,720,900,1200,1600,2160):
            w=round(h*im.width/im.height)
            b=im.resize((w,h)).tobytes('raw','BGRX')
            sticky=find(b,w,h)
            assert sticky and sticky[:2]==[85,906] and sticky[3] and sticky[2]>0x888888,(h,sticky)
            assert not lib.live(b,w,h,85,906,sticky[3])
            assert not lib.live(b,w,h,85,906,0) # even when the previous event is stale
            # Simulate the corrected HUD feeding back an empty dark rectangle.
            cover=change(861,952,39,687)
            for _ in range(10):
                sticky=find(cover,w,h,*sticky[:2],mask=1)
                assert sticky and sticky[3]
            # Focus returns to the bottom. The mask must be released even
            # when the last corrected frame still obscures the native label.
            def paint_band(frame,cy,on):
                a=bytearray(frame)
                for j in range(round(h*(cy-42)/1440),round(h*(cy+42)/1440)):
                    for i in range(round(h*43/1440),round(h*465/1440)):
                        k=(j*w+i)*4
                        if on:
                            a[k:k+3]=bytes(255-c for c in a[k:k+3])
                        else:
                            a[k:k+3]=bytes((44,33,32))
                return a
            bottom=paint_band(b,618,False)
            back=find(bottom,w,h,*sticky[:2],mask=1)
            assert lib.live(bytes(bottom),w,h,85,906,0)
            assert back and not back[3] and back[7],(h,back)
            assert not find(paint_band(cover,618,False),w,h,*sticky[:2],mask=1)
            for y in (330,426,522,618,714,810):
                other=paint_band(bottom,y,True) if y!=618 else b
                sw=find(other,w,h,*sticky[:2])
                assert sw and sw[3] and sw[5:]==[(906-y)//96,1,1],(h,y,sw)
                assert not lib.live(bytes(other),w,h,85,906,0),(h,y)
            assert not find(bytes(len(b)),w,h,*sticky[:2],mask=1)
            print('PASS: duplicate focus, release and all 6 upper rows at',h)
    if len(sys.argv)>3:
        im=Image.open(sys.argv[3]).convert('RGB')
        for h in (1440,1080,720,900,1200,1600,2160):
            w=round(h*im.width/im.height)
            match=find(im.resize((w,h)).tobytes('raw','BGRX'),w,h,85,906,1,0)
            assert match and match[5:]==[6,0,0] and match[:2]==[85,906],match
        print("PASS: pause anchors on a second reference capture at all resolutions")
    print("PASS: row detector")
