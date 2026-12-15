from pathlib import Path
import io,tempfile,subprocess,cairosvg
from PIL import Image
here=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as d:
    subprocess.run(['gcc','-Wall','-Werror','-fsanitize=undefined',str(here/'menu_test.c'),'-o',d+'/test'],check=True)
    subprocess.run([d+'/test'],cwd=d,check=True)
    for n in ('Players','Confirm','Esc','Back'):
        data=Path(d,n+'.svg').read_bytes()
        assert '???' not in data.decode()
        if n in ('Players','Confirm'):
            import xml.etree.ElementTree as ET
            texts=list(ET.fromstring(data).iter('{http://www.w3.org/2000/svg}text'))
            assert all(float(t.get('font-size'))<=27.01 for t in texts)
            assert all(abs(float(t.get('font-size'))-27)<.1 for t in texts if t.text in ['Сменить профиль','Люсия','Джейсон','Продолжить?','Нет','Да'])
        if n in ('Esc','Back'):
            import xml.etree.ElementTree as ET
            texts=list(ET.fromstring(data).iter('{http://www.w3.org/2000/svg}text'))
            assert len(texts)==2 and abs(float(texts[0].get('font-size'))-float(texts[1].get('font-size')))<0.1
            assert data.count(b'<path')==7 and 'Сменить профиль'.encode() in data
        elif n=='Players':
            assert all(x.encode() in data for x in ['Джейсон','Люсия','Сейчас играете'])
        else:
            assert all(x.encode() in data for x in ['Продолжить?', 'Да','Нет','Люсия'])
        cairosvg.svg2png(bytestring=data,write_to=str(here.parent/('VodkaPlayers-1.0-'+n+'.png')))
        if n in ('Players','Confirm'):
            # No underlying color may affect any resulting pixel.
            assert data.count(b'#ff00ff')==1
            alt=cairosvg.svg2png(bytestring=data.replace(b'#ff00ff',b'#00ff00'))
            with Image.open(here.parent/('VodkaPlayers-1.0-'+n+'.png')) as im, Image.open(io.BytesIO(alt)) as other:
                assert im.convert('RGBA').tobytes()==other.convert('RGBA').tobytes()
                assert im.getpixel((1400,54))[:3]==(32,33,44)
                assert im.getpixel((10,790))[:3]==(25,26,35)
    print("PASS: identical pixels over contrasting backdrops on picker and confirmation")
    for name,focused in [('Esc',158),('Back',62)]:
        with Image.open(here.parent/('VodkaPlayers-1.0-'+name+'.png')) as im:
            bright=[y for y in (62,158) if im.getpixel((56,y))[1]>145]
            assert bright==[focused],(name,bright)
            assert all(im.getpixel((x,220-focused))[1]<75 for x in range(41,685,5) if x<60 or x>460)
    with Image.open(here.parent/'VodkaPlayers-1.0-Back.png') as im:
        for x in [46,53,465,502,607,680]:
            for y in (119,138,162,183,198):
                a=im.getpixel((x,y));b=im.getpixel((x,208))
                assert max(abs(j-k) for j,k in zip(a,b))<=1,(x,y,a,b)
    print("PASS: inactive background equals the panel, including both ends")
    print("PASS: SVG/HUD output contains exactly one focus bar before and after Up")
    print('PASS: active player pinned, no self-selection, reverse switch, default No, single Yes, keyboard/pad, mouse, 1/2/24 players')
