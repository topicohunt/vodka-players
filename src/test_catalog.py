"""Use an in-memory Windows file mock to exercise the production catalog reader and writer."""
from pathlib import Path
import tempfile,subprocess
code=r'''
#include <stddef.h>
#include <stdio.h>
#include <assert.h>
#include <wchar.h>
#define _wcsicmp wcscasecmp
#include "catalog.h"
#define PATH_CAP 256
#define LEN(v) (sizeof(v)/sizeof(*v))
#define TRUE 1
#define FALSE 0
#define INVALID_FILE_ATTRIBUTES -1
#define ERROR_FILE_NOT_FOUND 2
#define INVALID_HANDLE_VALUE -1
#define GENERIC_WRITE 0
#define CREATE_NEW 0
#define FILE_ATTRIBUTE_NORMAL 0
#define MOVEFILE_WRITE_THROUGH 1
#define MOVEFILE_REPLACE_EXISTING 2
typedef int BOOL;
typedef int HANDLE;
typedef unsigned long DWORD;
static int present,has_backup,preview;
static Catalog file,backup,pending;
static wchar_t data[2]=L".";
static int join(wchar_t *out,const wchar_t *base,const wchar_t *name){
    wcscpy(out,name);return 1;
}
static int GetFileAttributesW(const wchar_t *path){return (wcsstr(path,L".bak")?has_backup:present)?0:-1;}
static int GetLastError(void){return ERROR_FILE_NOT_FOUND;}
static int smallfile(const wchar_t*p,Catalog*out,size_t size,DWORD *n,void*unused){
    assert(size==sizeof(file));*n=sizeof(file);*out=file;return present;
}
static int ordinary(const wchar_t *path,int d){return 1;}
#define GetCurrentProcessId() 42ul
#define CreateFileW(...) 1
static int WriteFile(int h,const Catalog *b,size_t size,DWORD *n,void*unused){
    assert(size==sizeof(file));*n=size;pending=*b;return 1;
}
#define FlushFileBuffers(h) 1
#define CloseHandle(h) ((void)0)
static int CopyFileW(const wchar_t*a,const wchar_t*b,int flag){
    has_backup=1;backup=file;return 1;
}
static int MoveFileExW(const wchar_t*a,const wchar_t*b,int flags){
    present=1;file=pending;return 1;
}
#define DeleteFileW(path) ((void)0)
'''
code+=Path('persist.h').read_text().split('static int free_id',1)[0]
code+=r'''
static void open_as(int lang){
    ui_lang=lang;existing=0;memset(&book,0,sizeof(book));memset(&persisted,0,sizeof(persisted));
    assert(read_book()&&validate(&book));
}
int main(void){
    Catalog next;
    open_as(0);assert(!present);
    assert(!change(&next,ADD,3,L"Гость")&&write_book(&next));
    Catalog russian=file;
    for(int lang=0;lang<VP_LANGS;lang++){
        open_as(lang);
        assert(!wcscmp(book.row[1].label,TX(firstName)));
        assert(!wcscmp(book.row[2].label,TX(secondName)));
        assert(!wcscmp(book.row[3].label,L"Гость"));
        assert(!memcmp(&russian,&file,sizeof(file)));
    }
    open_as(1);
    assert(!change(&next,RENAME,1,L"Джейсон")&&write_book(&next));
    assert(has_backup&&!memcmp(&russian,&backup,sizeof(file)));
    assert(!change(&next,HIDE,2,L"")&&write_book(&next));
    open_as(9);
    assert(!wcscmp(book.row[1].label,L"Джейсон")&&!wcscmp(book.row[2].label,L"ルシア"));
    assert(nth(1,0)==2&&!change(&next,RECOVER,2,L"")&&write_book(&next));
    open_as(1);
    assert(!wcscmp(book.row[1].label,L"Джейсон")&&!wcscmp(book.row[2].label,L"Lucia"));
    assert(!change(&next,RENAME,2,L"Lucia")&&write_book(&next));
    open_as(0);
    assert(!wcscmp(book.row[2].label,L"Lucia"));
    /* Old catalog without automatic names. Preserve both IDs and strings. */
    file.row[0].hidden=0;wcscpy(file.row[1].label,L"Игрок 1");wcscpy(file.row[2].label,L"Люси");
    file.check=checksum(&file);
    for(int lang=0;lang<VP_LANGS;lang++){
        open_as(lang);
        assert(!memcmp(&book,&file,sizeof(book)));
    }
    assert(!change(&next,RENAME,2,L"Люсия")&&write_book(&next));
    open_as(1);
    assert(!wcscmp(book.row[2].label,L"Люсия"));
    /* Refuse to overwrite edits from outside, even when both catalogs are valid. */
    assert(!change(&next,HIDE,1,L""));file=russian;
    assert(!write_book(&next)&&!memcmp(&file,&russian,sizeof(file)));
    file.check++;assert(!read_book());
    present=0;assert(has_backup&&!read_book());
    puts("PASS: localized catalog read/write, old names, custom names, archive, conflict, backup, corrupt catalog");
}
'''
with tempfile.TemporaryDirectory() as t:
    p=Path(t)/'check.c'
    p.write_text(code)
    subprocess.run(['gcc','-O2','-Wall','-Werror','-Wno-unused-function','-fsanitize=undefined','-fno-sanitize-recover=all','-I.',str(p),'-o',t+'/check'],check=True)
    subprocess.run([t+'/check'],check=True)
