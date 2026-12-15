"""Regression test. Optional input is a local copy of the account-selection shot."""
from pathlib import Path
import tempfile,subprocess,ctypes,sys
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'match.c';p.write_text('''
#include "title_match.h"
#include <assert.h>
#include <stddef.h>
int probe(const uint32_t *bgra,int h){return is_picker(bgra,h);}
void run_test(void){
    uint32_t v=0;
    assert(!is_picker(NULL,1080)&&!is_picker(&v,250)&&!is_picker(&v,9001));
}
''')
    subprocess.run(['gcc','-O2','-Wall','-Werror','-shared','-fPIC','-I.',str(p),'-o',d+'/m.so'],check=True)
    lib=ctypes.CDLL(d+'/m.so');lib.run_test()
    print('PASS: invalid and out-of-range prompt frames rejected')
    if len(sys.argv)>1:
        from PIL import Image
        im=Image.open(sys.argv[1]).convert('RGB')
        for height in [im.height,720,1080,1440,2160]:
            w=height*56//100;r=height*11//100
            frame=im if im.height==height else im.resize((round(height*im.width/im.height),height))
            region=frame.crop((frame.width-w,height-r,frame.width,height))
            b=region.tobytes('raw','BGRX')
            assert lib.probe(b,height),height
            # Scaled and inset prompt rows, e.g. display scaling and safe area.
            for factor in (0.82,1.08):
                inner=region.resize((round(w*factor),round(r*factor)))
                inset=Image.new("RGB",(w,r),(32,33,44))
                inset.paste(inner,(w-inner.width-height//35,r-inner.height-height//60))
                assert lib.probe(inset.tobytes("raw","BGRX"),height),(height,factor)
            assert not lib.probe(bytes(len(b)),height)
            assert not lib.probe(bytes([44,33,32,0])*(w*r),height)
            assert not lib.probe(bytes([255])*len(b),height)
            for x1,x2 in [(0,67),(151,190),(70,149),(192,500)]:
                bad=bytearray(b)
                for y in range(r):
                    i=(y*w+w-height*x2//1000)*4
                    j=(y*w+w-height*x1//1000)*4
                    bad[i:j]=bytes([44,33,32,0])*((j-i)//4)
                assert not lib.probe(bytes(bad),height)
            print('PASS: screenshot layout and negative controls at height',height)
