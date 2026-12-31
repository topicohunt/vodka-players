"""Language resolution, picker rendering, warning screens and installed resources."""
import json, tempfile, subprocess, xml.etree.ElementTree as ET
from pathlib import Path
src=Path.cwd()
rows=[l.split('|') for l in Path('i18n.txt').read_text().splitlines()]
tags=rows[0][1:]
expected='ar de en es fr it ja ko pl pt-BR ru tr zh-CN zh-TW'.split()
assert sorted(tags)==expected
strings={row[0]:row[1:] for row in rows[1:]}
names={tag:('Jason','Lucia') for tag in tags}
names.update({'ru':('Джейсон','Люсия'),'es':('Jason','Lucía'),'pt-BR':('Jason','Lúcia'),
              'ja':('ジェイソン','ルシア'),'ko':('제이슨','루시아'),'zh-CN':('杰森','露西亚'),
              'zh-TW':('傑森','露西亞'),'ar':('جيسون','لوسيا')})
assert list(zip(strings['firstName'],strings['secondName']))==[names[t] for t in tags]
a=Path('../VodkaPlayers.exe').read_bytes()
b=Path('../VodkaPlayers.asi').read_bytes()
c=Path('../VodkaPlayers-Setup-1.1-rc.1.exe').read_bytes()
for i,tag in enumerate(tags):
    for k in ['firstName','secondName','who','change','by','archive','options','play','addPlayer','log']:
        assert strings[k][i].encode('utf-16le') in a,(k,tag)
    for k in ['change','yes','no','continue','restart','loss','lossEnd','home','active']:
        assert strings[k][i].encode('utf8') in b,(k,tag)
    for k in ['install','run','busy','folder','over','manual','backup']:
        assert strings[k][i].encode('utf-16le') in c,(k,tag)
with tempfile.TemporaryDirectory() as t:
    f=Path(t)
    code=r'''
#include <stdio.h>
#include <assert.h>
#include <string.h>
#define VP_READ_ONLY
#include "configedit.h"
#include "language.h"
int main(void){
   assert(!ui_lang);
   assert(language_id("de_DE",1)==2);
   assert(language_id("zh-Hant-HK",1)==12);
   assert(language_id("zh-Hans-HK",1)==11);
   assert(language_id("zh-TW",1)==12);
   assert(language_id("PT-br",1)==5);
   assert(language_id("xx",1)==1);
   assert(read_language("{\"launch\":{\"language\":\"ru\"}}",2)==2);
   assert(read_language("{\"language\":\"auto\"}",8)==8);
   assert(read_language("{\"language\":\"unknown\"}",2)==2);
   assert(read_language("{\"language\":null}",3)==3);
   assert(read_language("{\"language\":\"en\",\"language\":\"ru\"}",4)==4);
   assert(read_language("{\"language\":\"en\"",7)==7);
   assert(read_language("\xef\xbb\xbf  { \"language\" : \"ru\" }",1)==0);
   char line[512];int i=0;
   while(fgets(line,sizeof(line),stdin))assert(read_language(line,99)==i++);
   assert(i==VP_LANGS);
}
'''
    (f/'lang.c').write_text(code)
    def cc(p,target):
        subprocess.run(['gcc','-Wall','-Werror','-fsanitize=undefined','-I.',str(p),'-o',str(f/target),'-lm'],check=True)
    cc(f/'lang.c','lang')
    subprocess.run([f/'lang'],input=''.join(json.dumps({'language':tag,'launch':{'gameLanguage':'ru'},'paths':{'larpExe':'D:\\Тест'}})+'\n' for tag in tags),text=True,check=True)
    cc('preview.c','picker')
    cc('menu_test.c','menu')
    for i,tag in enumerate(tags):
        subprocess.run([f/'picker',str(i)],cwd=f,check=True)
        for j,key in enumerate(['who','options','components','new','rename','hideQ','restoreQ','archive'],1):
            root=ET.parse(f/f'{j}-1.svg')
            labels=list(root.getroot().itertext())
            assert strings[key][i] in labels,(tag,key,labels)
            if j==1:assert all(s in labels for s in names[tag]),tag
        for j in [1,2,3]:
            labels=(f/f'{j}-1.svg').read_text()
            assert strings['by'][i] in list(ET.fromstring(labels).itertext()) and 'F или Y' not in labels
        subprocess.run([f/'menu',str(i)],cwd=f,check=True)
        for title,keys in [('Players',['change','active']),('Confirm',['home','loss','lossEnd','continue','yes','no']),('Back',['change'])]:
            txt=(f/f'{title}.svg').read_text()
            for k in keys:assert strings[k][i] in txt,(k,tag)
            if title=='Players':assert all(s in txt for s in names[tag]),tag
            if title=='Confirm':assert names[tag][1] in txt,tag
        print('PASS:',tag,'launcher, archive, forms, Esc and confirmation')
print('PASS: 14 launcher languages, auto, malformed and legacy fallback, embedded translations')
