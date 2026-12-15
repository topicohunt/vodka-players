"""Reproduce the offline package from the checked upstream VISE Windows release."""
import hashlib,sys,zipfile
from pathlib import Path
assert Path('players.c').exists()
z=Path(sys.argv[1])
if hashlib.sha256(z.read_bytes()).hexdigest()!='b4ca6e45c62f8eab523cbfc78bdc386831e7e908ee271f745964c14f002515ae':
    raise ValueError('Wrong VISE package or checksum')
items=[]
assets=Path('payload')
def put(rel,data,kind):
    file=assets/rel
    file.parent.mkdir(parents=True,exist_ok=True)
    file.write_bytes(data)
    items.append((rel,kind))
put('VodkaPlayers.exe',Path('../VodkaPlayers.exe').read_bytes(),0)
put('plugins/VodkaPlayers.asi',Path('../VodkaPlayers.asi').read_bytes(),0)
with zipfile.ZipFile(z) as pack:
    for s in pack.namelist():
        f=s.split('/',1)[1]
        if f in ['vise_core.dll','xinput1_4.dll','licenses/VISE.txt'] or f.startswith('profiles/'):
            put(f,pack.read(s),1)
put('vise.ini',b'[vise]\r\ntick_hz = 60\r\ngame_tick = frame\r\nlog_level = info\r\nenable_overlay = true\r\n',1)
items.sort(key=lambda t:t[0]=='xinput1_4.dll')
Path('setup.rc').write_text('// Windows resources\n#pragma code_page(65001)\n#include "folder.rc"\n#include "setup-version.rc"\n1 24 "app.manifest"\n'+''.join(f'{i} RCDATA "payload/{rel}"\n' for i,(rel,kind) in enumerate(items,101)))
Path('files.h').write_text('static const Item items[]={\n'+''.join(' {L"'+rel.replace('/','\\\\')+'",'+str(kind)+'},\n' for rel,kind in items)+'};\n')
