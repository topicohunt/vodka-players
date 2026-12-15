static wchar_t catalog_path[PATH_CAP],backup_path[PATH_CAP];
static int existing;
/* Compare external edits against the exact bytes read before localization. */
static Catalog persisted;
static BOOL read_book(void){
    if(!join(catalog_path,data,L"VodkaPlayers.dat")||!join(backup_path,data,L"VodkaPlayers.dat.bak"))return FALSE;
    if(GetFileAttributesW(catalog_path)==INVALID_FILE_ATTRIBUTES){
        if(GetLastError()!=ERROR_FILE_NOT_FOUND||GetFileAttributesW(backup_path)!=INVALID_FILE_ATTRIBUTES||GetLastError()!=ERROR_FILE_NOT_FOUND)return FALSE;
        defaults();return TRUE;
    }
    DWORD n;existing=TRUE;
    if(!smallfile(catalog_path,&persisted,sizeof(persisted),&n,NULL)||
        n!=sizeof(persisted)||!validate(&persisted))return FALSE;
    book=persisted;
    localize_defaults();
    return validate(&book);
}
static BOOL write_book(const Catalog *b){
    if(!validate(b))return FALSE;
    if(preview){book=*b;return TRUE;}
    static wchar_t temp[PATH_CAP];wchar_t f[80];
    swprintf(f,LEN(f),L"VodkaPlayers.%lu.tmp",GetCurrentProcessId());
    if(!join(temp,data,f))return FALSE;
    if(existing){
        Catalog disk;DWORD n;
        if(!smallfile(catalog_path,&disk,sizeof(disk),&n,NULL)||n!=sizeof(disk)||memcmp(&disk,&persisted,sizeof(persisted)))return FALSE;
        if(GetFileAttributesW(backup_path)!=INVALID_FILE_ATTRIBUTES&&!ordinary(backup_path,FALSE))return FALSE;
    }
    HANDLE h=CreateFileW(temp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return FALSE;
    DWORD n=0;BOOL ok=WriteFile(h,b,sizeof(*b),&n,NULL)&&n==sizeof(*b)&&FlushFileBuffers(h);CloseHandle(h);
    if(ok&&existing)ok=CopyFileW(catalog_path,backup_path,FALSE);
    if(ok)ok=MoveFileExW(temp,catalog_path,MOVEFILE_WRITE_THROUGH|(existing?MOVEFILE_REPLACE_EXISTING:0));
    if(!ok){DeleteFileW(temp);return FALSE;}
    existing=TRUE;persisted=book=*b;return TRUE;
}
static int free_id(void){
    static wchar_t f[PATH_CAP];
    for(int id=(int)book.count+1;id<=MAX_ID;id++){
        if(preview)return id;
        if(!target_path(data,id,f,PATH_CAP))return 0;
        if(GetFileAttributesW(f)==INVALID_FILE_ATTRIBUTES){
            if(GetLastError()==ERROR_FILE_NOT_FOUND)return id;
            return 0;
        }
    }
    return 0;
}
/* Only a hint for the next picker, never a request to start a game.
   Scope the hint to the chosen data root. A missing hint is harmless. */
static const wchar_t *recent_value(void){
    static wchar_t value[40];
    uint64_t k=14695981039346656037ull;
    for(const wchar_t *p=data;*p;p++)k=(k^(uint64_t)*p)*1099511628211ull;
    swprintf(value,LEN(value),L"Recent-%016llx",(unsigned long long)k);
    return value;
}
static int recent_profile(void){
    DWORD id=0,n=sizeof(id);
    if(!preview&&RegGetValueW(HKEY_CURRENT_USER,L"Software\\VodkaPlayers",recent_value(),RRF_RT_REG_DWORD,NULL,&id,&n)==ERROR_SUCCESS
        &&id<=MAX_ID&&live_id((int)id))return (int)id;
    return nth(0,0);
}
static void remember_profile(int id){
    DWORD last=(DWORD)id;
    if(!preview&&live_id(id))RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\VodkaPlayers",recent_value(),REG_DWORD,&last,sizeof(last));
}
