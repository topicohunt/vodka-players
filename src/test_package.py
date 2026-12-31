"""Verify actual PE resources, config patcher, installer mode and VISE checks."""
import ctypes as C,json,subprocess,tempfile,hashlib,re
from pathlib import Path
import pefile
here=Path(__file__).resolve().parent
pe=pefile.PE(str(here.parent/'VodkaPlayers-Setup-1.1-rc.1.exe'))
assert pe.FILE_HEADER.Machine==0x8664
import xml.etree.ElementTree as ET
assert ET.parse(here/'app.manifest').getroot().get('manifestVersion')=='1.0'
for name in ['vodka.exe','vodka-continued.exe','vodka-continued-launcher.exe','vodka-native.exe']:
    assert name.encode('utf-16le') in pe.__data__[:],name
assert "Запустить VODKA сейчас?".encode("utf-16le") in pe.__data__[:]
assert "--play".encode("utf-16le") not in pe.__data__[:]
assert "Обзор…".encode("utf-16le") in pe.__data__[:] and "Папка VODKA".encode("utf-16le") in pe.__data__[:]
rc=next(e for e in pe.DIRECTORY_ENTRY_RESOURCE.entries if e.id==10)
data={}
for e in rc.directory.entries:
    raw=e.directory.entries[0].data.struct
    data[e.id]=pe.get_data(raw.OffsetToData,raw.Size)
files=re.findall(r'(\d+) RCDATA "(.*)"',(here/'setup.rc').read_text())
assert len(files)==len(data)>=8
for i,f in files:
    assert data[int(i)]==(here/f).read_bytes(),f
assert 'vodka-continued.exe'.encode('utf-16le') in data[101]
assert data[101]==(here.parent/'VodkaPlayers.exe').read_bytes()
assert data[102]==(here.parent/'VodkaPlayers.asi').read_bytes()
assert all(x.encode('utf-16le') in data[101] for x in ('Джейсон','Люсия','Jason','Lucia'))
assert b'luau' not in (here/'payload/vise.ini').read_bytes().lower()
assert "Журнал запуска".encode("utf-16le") in data[101]
assert b"VodkaPlayers 1.1-rc.1" in data[101] and b"1.1.0-rc.1" in data[102]
assert 'от topico'.encode('utf-16le') in data[101]
assert b'topico' in data[102]
assert all(('topico'+'hunt').encode(encoding) not in pe.__data__[:] for encoding in ('utf-8','utf-16le'))
assert ('Сменить '+'игрока').encode() not in data[102]
print("PASS: new author and profile caption in the actual launcher and ASI, no legacy attribution in installer")
mod=pefile.PE(data=data[102])
assert mod.FILE_HEADER.Machine==0x8664
assert {x.name for x in mod.DIRECTORY_ENTRY_EXPORT.symbols}=={b'vise_plugin_init',b'vise_plugin_shutdown'}
for key in ('Сменить профиль','Сейчас играете','Продолжить?','Несохранённый'.lower()):
    assert key.encode() in data[102]
assert all(not f.endswith('.luau') for _,f in files)
for n in ('vise_core.dll','xinput1_4.dll','plugins/VodkaPlayers.asi','profiles/1.0.2.1.json','licenses/VISE.txt'):
    assert any(f=='payload/'+n for _,f in files)
for _,f in files:
    assert not f.endswith(('vise-menu.asi','vise-mnk.asi','vise-vfs.asi','vodka.exe'))
print("PASS: all",len(files),"embedded files match the build inputs, including VISE, native ASI entry and license")
with tempfile.TemporaryDirectory() as d:
    code=Path(d)/'patch.c'
    code.write_text('#include "configedit.h"\nint extra(const char*s,char*out,size_t n){return read_mods(s,out,n);}\nint patch(const char*s,const char*t,char*u,size_t n){return patch_config(s,t,u,n);}\n')
    subprocess.run(['gcc','-fPIC','-shared','-Wall','-Werror','-I',str(here),str(code),'-o',d+'/patch.so'],check=True)
    lib=C.CDLL(d+'/patch.so')
    out=C.create_string_buffer(60000)
    exe=r'D:\Мои игры\VODKA\VodkaPlayers.exe'
    src={'theme':{'name':'obsidian','accent':'#feaa55'},'paths':{'gameDir':'X:\\Игры','larpExe':'D:\\game\\vodka.exe','cacheDir':'C:\\cache'},'misc':[1,{},True,None,{'larpExe':'unrelated'}]}
    for bom in [b'',b'\xef\xbb\xbf']:
        for indent in [None,2]:
            for ascii in [True,False]:
                doc=bom+json.dumps(src,indent=indent,ensure_ascii=ascii).encode()
                assert lib.patch(doc,exe.encode(),out,len(out))
                assert out.value==doc.replace(b'D:\\\\game\\\\vodka.exe',exe.replace('\\','\\\\').encode())
                assert json.loads(out.value)['paths']['larpExe']==exe
                assert not lib.patch(doc,exe.encode(),out,10)
    for bad in [b'{',b'{}',b'[]',b'{"paths":null}',b'{"paths":{"larpExe":"x","larpExe":"x"}}',b'{"paths":{}}',b'{"paths":{"larpExe":1}}',b'{"paths":{"larpExe":"a"}}junk']:
        assert not lib.patch(bad,b'test',out,len(out))
    print("PASS: JSON, UTF-8, BOM, whitespace, Cyrillic, unrelated settings intact, invalid fields rejected")
    src['paths']['modsDir']=r"D:\Игры\Моды"
    assert lib.extra(json.dumps(src,ensure_ascii=False).encode(),out,len(out))
    assert out.value.decode()==src['paths']['modsDir']
    assert not lib.extra(b'{"paths":{}}',out,len(out))
    print("PASS: optional VODKA mods folder with Cyrillic characters")
for payload in [pe,pefile.PE(data=data[101]),mod]:
    info=payload.VS_FIXEDFILEINFO[0]
    assert info.FileVersionMS==0x10001 and info.FileVersionLS==1
    assert payload.FileInfo[0][0].StringTable[0].entries[b'ProductVersion']==b'1.1-rc.1'
print('PASS: Windows file properties for the installer, manager and plugin')
