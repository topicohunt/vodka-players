from pathlib import Path
import json
rows=[l.split('|') for l in Path('i18n.txt').read_text().splitlines()]
tags=rows.pop(0)[1:]
assert len(tags)==14 and len(set(tags))==14
assert len(set(i[0] for i in rows))==len(rows)
for k,*cells in rows:
 assert len(cells)==len(tags) and all(cells),k
 if k in ('firstName','secondName'):
  assert all(len(v.encode('utf-16le'))<=48 for v in cells),k
 assert all(v.count('%')==(k=='to') and (k!='to' or '%s' in v) for v in cells),k
def q(v):return json.dumps(v,ensure_ascii=False)
s='#ifndef VP_MESSAGES\n#define VP_MESSAGES\n#include <wchar.h>\n#define VP_LANGS 14\nstatic int ui_lang;\n'
s+='#ifdef VP_NARROW\n'
for i in [0,1]:
 for k,*cells in rows:
  kind='char' if not i else 'wchar_t'
  s+=f'static const {kind} *const vp_label_{k}[VP_LANGS]={{'+','.join(('L' if i else '')+q(v) for v in cells)+'};\n'
 if not i:s+='#else\n'
s+='#endif\n#define TX(key) vp_label_##key[ui_lang]\n#endif\n'
Path('messages.h').write_text(s)
