"""Render documentation previews with test data, using the same view code as the mod."""
from pathlib import Path
import tempfile,subprocess,cairosvg
source=Path(__file__).resolve().parent
out=source.parent/'docs/images'
out.mkdir(parents=True,exist_ok=True)
with tempfile.TemporaryDirectory() as d:
    tmp=Path(d)
    for target in ['preview','menu_test']:
        subprocess.run(["gcc","-O2","-Wall","-fsanitize=undefined",str(source/(target+".c")),"-o",str(tmp/target),"-lm"],check=True)
    for lang,idx in [('en',1),('ru',0)]:
        for target in ['preview','menu_test']:
            subprocess.run([tmp/target,str(idx)],cwd=tmp,check=True)
        for stem,name in [('1-1','picker'),('Players','switch'),('Confirm','confirm')]:
            cairosvg.svg2png(bytestring=(tmp/(stem+'.svg')).read_bytes(),write_to=str(out/(name+'-'+lang+'.png')),scale=1.25 if stem=='1-1' else 1)
