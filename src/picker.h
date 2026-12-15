#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include "theme.h"
static GpGraphics *gfx;
static GpFontFamily *fonts[4];
static float zoom=1;
static ARGB rgb(VPColor ink){return 0xff000000u|ink;}
static void paint(GpPath *q,VPColor col,int weight){
    if(weight){
        GpPen *pen=NULL;
        GdipCreatePen1(rgb(col),(float)weight,UnitPixel,&pen);
        GdipSetPenStartCap(pen,LineCapRound);GdipSetPenEndCap(pen,LineCapRound);
        GdipDrawPath(gfx,pen,q);GdipDeletePen(pen);
    }else{
        GpSolidFill *b=NULL;GdipCreateSolidFill(rgb(col),&b);
        GdipFillPath(gfx,(GpBrush*)b,q);GdipDeleteBrush((GpBrush*)b);
    }
    GdipDeletePath(q);
}
static GpPath *makepath(void){GpPath *p=NULL;GdipCreatePath(FillModeWinding,&p);return p;}
static void rect(int x,int y,int w,int h,int r,VPColor col,int stroke){
    GpPath *q=makepath();int d=2*r;
    if(r==0)GdipAddPathRectangle(q,x,y,w,h);
    else{
        GdipAddPathArc(q,x,y,d,d,180,90);GdipAddPathArc(q,x+w-d,y,d,d,270,90);
        GdipAddPathArc(q,x+w-d,y+h-d,d,d,0,90);GdipAddPathArc(q,x,y+h-d,d,d,90,90);
        GdipClosePathFigure(q);
    }paint(q,col,stroke);
}
static void circ(int x,int y,int r,VPColor col,int stroke){
    GpPath *q=makepath();GdipAddPathEllipse(q,x-r,y-r,2*r,2*r);paint(q,col,stroke);
}
static void arc(int x,int y,int w,int h,int start,int sweep,VPColor col,int stroke){
    GpPath *q=makepath();GdipAddPathArc(q,x,y,w,h,start,sweep);paint(q,col,stroke);
}
static void line(int x,int y,int xx,int yy,VPColor col,int stroke){
    GpPath *q=makepath();GdipAddPathLine(q,x,y,xx,yy);paint(q,col,stroke);
}
static void triangle(int x,int y,VPColor col){
    GpPath *q=makepath();GpPoint points[]={{x,y},{x+12,y+7},{x,y+14}};
    GdipAddPathPolygonI(q,points,3);paint(q,col,0);
}
static void txt(const wchar_t *s,int x,int y,int w,int size,int kind,VPColor col,int align){
    GpFont *f=NULL;GpStringFormat *fmt=NULL;GpSolidFill *b=NULL;
    int style=kind==1?FontStyleBold:kind==3?FontStyleItalic:FontStyleRegular;
    if(GdipCreateFont(fonts[kind]?fonts[kind]:fonts[0],(float)size,style,UnitPixel,&f)!=Ok)
        if(GdipCreateFont(fonts[0],(float)size,FontStyleBold,UnitPixel,&f)!=Ok)return;
    GdipCreateStringFormat(StringFormatFlagsNoWrap|StringFormatFlagsNoClip,0,&fmt);
    GdipSetStringFormatAlign(fmt,(StringAlignment)align);GdipSetStringFormatLineAlign(fmt,StringAlignmentCenter);
    GdipSetStringFormatTrimming(fmt,StringTrimmingEllipsisCharacter);
    GdipCreateSolidFill(rgb(col),&b);
    GpRectF bound={(float)x-2,y-size*1.1f,(float)w+4,size*2.2f};
    GpRectF wide={0,0,4000,160},extent;
    if(GdipMeasureString(gfx,s,-1,f,&wide,fmt,&extent,NULL,NULL)==Ok&&extent.Width>w+4&&size>12){
        GpFont *fit=NULL;float fs=size*w/extent.Width;
        if(fs<11)fs=11;
        if(GdipCreateFont(fonts[kind]?fonts[kind]:fonts[0],fs,style,UnitPixel,&fit)==Ok){GdipDeleteFont(f);f=fit;}
    }
    if(ui_lang==13&&s[0]>=0x600&&s[0]<=0x6ff){
        GdipSetStringFormatFlags(fmt,StringFormatFlagsDirectionRightToLeft|StringFormatFlagsNoWrap);
        GdipSetStringFormatAlign(fmt,(StringAlignment)(2-align));
    }
    GdipDrawString(gfx,s,-1,f,&bound,fmt,(GpBrush*)b);
    GdipDeleteBrush((GpBrush*)b);GdipDeleteFont(f);GdipDeleteStringFormat(fmt);
}
static int label_width(int id){
    const wchar_t *s=book.row[id].label;
    static int widths[MAX_ID+1];
    if(!gfx)return widths[id]?widths[id]:(int)wcslen(s)*13;
    int width=(int)wcslen(s)*13;
    if(gfx){
        GpFont *font=NULL;GpRectF bound={0,0,1200,100},extent;
        if(GdipCreateFont(fonts[2]?fonts[2]:fonts[0],19,FontStyleRegular,UnitPixel,&font)==Ok){
            if(GdipMeasureString(gfx,s,-1,font,&bound,NULL,&extent,NULL,NULL)==Ok)width=(int)(extent.Width+0.5f);
            GdipDeleteFont(font);
        }
    }
    return widths[id]=width;
}
#include "panel.h"
static void check_files(void){
    const wchar_t *f[]={L"vise_core.dll",L"xinput1_4.dll",L"profiles\\1.0.2.1.json",
        L"profiles\\natives.1.0.2.1.json",L"plugins\\VodkaPlayers.asi"};
    for(int i=0;i<5;i++)files[i]=join(path,work,f[i])&&ordinary(path,FALSE);
}
static void get_dates(void){
    static wchar_t folder[PATH_CAP];
    for(int i=1;i<=(int)book.count;i++){
        wcscpy(saveinfo[i],i>1?TX(separate):TX(main));
        if(demo_mode||!target_path(data,i,folder,PATH_CAP)||!join(path,folder,L"7952987A")||
           !join(branch[0],path,L"saves"))continue;
        DWORD attr=GetFileAttributesW(branch[0]);
        if(!plain_attr(attr,TRUE)){
            if(attr==INVALID_FILE_ATTRIBUTES&&(GetLastError()==ERROR_FILE_NOT_FOUND||GetLastError()==ERROR_PATH_NOT_FOUND))
                wcscpy(saveinfo[i],TX(none));
            continue;
        }
        unsigned budget=8192;uint64_t t=0;
        if(walk(0,NULL,&t,&budget)&&t){
            FILETIME utc={(DWORD)t,(DWORD)(t>>32)},local;SYSTEMTIME st;
            if(FileTimeToLocalFileTime(&utc,&local)&&FileTimeToSystemTime(&local,&st))
                swprintf(saveinfo[i],80,L"%ls  %02u.%02u.%04u  %02u:%02u",TX(saved),
                    (unsigned)st.wDay,(unsigned)st.wMonth,(unsigned)st.wYear,(unsigned)st.wHour,(unsigned)st.wMinute);
        }
    }
}
static int choice,down;
static HWND mainwin,edit;
static HBRUSH field;
static HFONT face;
static void endform(void){
    if(edit){DestroyWindow(edit);edit=NULL;DeleteObject(face);DeleteObject(field);}
    dialog=0;failure=NULL;keyfocus=0;over=0;SetFocus(mainwin);
}
static void beginform(int op,int id){
    dialog=op;edit_id=id;failure=NULL;over=0;keyfocus=CANCEL;
    if(op==HIDE&&total(0)==1)failure=TX(only);
    if(op<=RENAME){
        keyfocus=0;
        edit=CreateWindowExW(0,L"EDIT",op==ADD?L"":book.row[id].label,WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,
            (int)(286*zoom),(int)(252*zoom),(int)(378*zoom),(int)(29*zoom),mainwin,NULL,mod,NULL);
        if(!edit){endform();return;}
        face=CreateFontW((int)(-18*zoom),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,DEFAULT_QUALITY,0,L"Segoe UI");
        SendMessageW(edit,WM_SETFONT,(WPARAM)face,TRUE);
        SendMessageW(edit,EM_SETLIMITTEXT,NAMELEN,0);
        SetFocus(edit);SendMessageW(edit,EM_SETSEL,0,-1);
    }
}
static void confirm(void){
    if(!dialog)return;
    if(edit){
        GetWindowTextW(edit,draft,LEN(draft));
        size_t n=wcslen(draft);while(n&&draft[n-1]==32)draft[--n]=0;
        size_t a=0;while(draft[a]==32)a++;
        if(a)wmemmove(draft,draft+a,n-a+1);
    }
    Catalog next;
    failure=change(&next,dialog,edit_id,draft);
    if(failure)return;
    if(!write_book(&next)){failure=TX(data);return;}
    player=dialog==HIDE?nth(0,0):edit_id;
    page=index_of(player)/3;tab=PLAY;
    endform();get_dates();
}
static void activate(int id){
    keyfocus=0;over=0;
    if(id==CLOSE_X||id==CANCEL){if(dialog)endform();else choice=0;}
    else if(id==CONFIRM)confirm();
    else if(id==START){if(tab==PLAY)choice=player;else {tab=PLAY;page=index_of(player)/3;}}
    else if(id>=ROW&&id<EDITNAME)player=rowid(id-ROW);
    else if(id>=EDITNAME&&id<REMOVE)beginform(RENAME,rowid(id-EDITNAME));
    else if(id>=REMOVE&&id<START&&tab==SETTINGS&&areas[id].w)beginform(archive?RECOVER:HIDE,rowid(id-REMOVE));
    else if((id==ACTIVE_LIST||id==ARCHIVE_LIST)&&tab==SETTINGS){archive=(id==ARCHIVE_LIST);page=0;}
    else if(id==VIEW_LOG){
        wchar_t fname[MAX_PATH];
        if(!vp_log_path(fname,MAX_PATH)||GetFileAttributesW(fname)==INVALID_FILE_ATTRIBUTES)
            warn(TX(noLog));
        else{
            wchar_t arg[MAX_PATH+16];swprintf(arg,LEN(arg),L"/select,\"%ls\"",fname);
            if((INT_PTR)ShellExecuteW(mainwin,L"open",L"explorer.exe",arg,NULL,SW_SHOWNORMAL)<=32)
                warn(L"%LOCALAPPDATA%\\VodkaPlayers\\launch.log");
        }
    }
    else if(id==PLUS)beginform(ADD,free_id());
    else if(id==PREV||id==NEXT){page+=(id==NEXT?1:-1);if(tab==PLAY)player=rowid(0);}
    else if(id>=PLAY&&id<=CHECK){tab=id;archive=0;page=tab==PLAY?index_of(player)/3:0;if(tab==CHECK)check_files();}
    else if(id==DOWNLOAD)ShellExecuteW(NULL,L"open",L"https://github.com/letilav0/VISE/releases/tag/v0.6.0",NULL,NULL,SW_SHOWNORMAL);
    coords();
}
static COLORREF syscolor(VPColor v){return RGB((v>>16)&255,(v>>8)&255,v&255);}
static int target(LPARAM p){return at((int)(GET_X_LPARAM(p)/zoom),(int)(GET_Y_LPARAM(p)/zoom));}
static LRESULT CALLBACK picker_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_TIMER:{
        static int armed;
        if(wp!=71)return 0;
        if(dialog||tab!=PLAY||GetForegroundWindow()!=w){armed=0;return 0;}
        unsigned b=pad_state();
        if(!b){armed=1;return 0;}
        if(!armed)return 0;
        armed=0;keyfocus=over=0;
        if(b&RETURN_KEY)choice=0;
        else if(b==OK_KEY)choice=player;
        else if(b&(NAV_UP|NAV_DOWN|NAV_LEFT|NAV_RIGHT)){
            int count=total(0);
            if(count){
                int n=(index_of(player)+count+((b&(NAV_UP|NAV_LEFT))?-1:1))%count;
                player=nth(0,n);page=n/3;coords();
            }
        }
        InvalidateRect(w,NULL,FALSE);return 0;
    }
    case WM_CTLCOLOREDIT:
        if(!field)field=CreateSolidBrush(syscolor(c[BASE]));
        SetBkColor((HDC)wp,syscolor(c[BASE]));SetTextColor((HDC)wp,syscolor(c[FG]));return (LRESULT)field;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);RECT r;
        GetClientRect(w,&r);
        HDC buf=CreateCompatibleDC(dc);HBITMAP bitmap=CreateCompatibleBitmap(dc,r.right,r.bottom);
        HGDIOBJ prev=SelectObject(buf,bitmap);
        GdipCreateFromHDC(buf,&gfx);GdipSetSmoothingMode(gfx,SmoothingModeAntiAlias);
        GdipSetTextRenderingHint(gfx,TextRenderingHintAntiAliasGridFit);
        GdipSetPageUnit(gfx,UnitPixel);GdipScaleWorldTransform(gfx,zoom,zoom,MatrixOrderPrepend);
        GdipGraphicsClear(gfx,rgb(c[BASE]));panel();GdipDeleteGraphics(gfx);gfx=NULL;
        BitBlt(dc,0,0,r.right,r.bottom,buf,0,0,SRCCOPY);
        SelectObject(buf,prev);DeleteObject(bitmap);DeleteDC(buf);EndPaint(w,&ps);return 0;
    }
    case WM_NCHITTEST:{
        POINT q={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(w,&q);
        if(q.y>=0&&q.y<36*zoom&&q.x<861*zoom)return HTCAPTION;
        return HTCLIENT;
    }
    case WM_SETCURSOR:
        if(LOWORD(lp)==HTCLIENT){SetCursor(LoadCursorW(NULL,over?IDC_HAND:IDC_ARROW));return TRUE;}
        break;
    case WM_MOUSELEAVE:over=0;InvalidateRect(w,NULL,FALSE);return 0;
    case WM_MOUSEMOVE:{
        int id=target(lp);
        if(id!=over){
            over=id;TRACKMOUSEEVENT t={sizeof(t),TME_LEAVE,w,0};TrackMouseEvent(&t);
            SetCursor(LoadCursorW(NULL,id?IDC_HAND:IDC_ARROW));InvalidateRect(w,NULL,FALSE);
        }return 0;
    }
    case WM_LBUTTONDBLCLK:
        if(target(lp)>=ROW&&target(lp)<EDITNAME){choice=rowid(target(lp)-ROW);return 0;}
        return 0;
    case WM_LBUTTONDOWN:down=target(lp);SetCapture(w);return 0;
    case WM_CAPTURECHANGED:down=0;return 0;
    case WM_LBUTTONUP:{
        int id=down;down=0;ReleaseCapture();
        if(id&&id==target(lp)){
            if(id==MIN_X)ShowWindow(w,SW_MINIMIZE);
            else activate(id);
            InvalidateRect(w,NULL,FALSE);
        }return 0;
    }
    case WM_KEYDOWN:
        if(dialog){
            if(wp==VK_ESCAPE)endform();
            else if(wp==VK_TAB&&areas[CONFIRM].w)keyfocus=keyfocus==CANCEL?CONFIRM:CANCEL;
            else if(wp==VK_RETURN&&!(lp&(1LL<<30))){
                if(keyfocus==CANCEL||(!keyfocus&&dialog==HIDE))endform();else confirm();
            }
            coords();InvalidateRect(w,NULL,FALSE);return 0;
        }
        if(wp==VK_ESCAPE){choice=0;return 0;}
        if(wp==VK_TAB){
            int d=(GetKeyState(VK_SHIFT)&0x8000)?-1:1;
            do{keyfocus=(keyfocus+d+MAXID)%MAXID;}while(!areas[keyfocus].w||keyfocus==CLOSE_X||keyfocus==MIN_X);
        }
        else if(tab==PLAY&&(wp==VK_LEFT||wp==VK_RIGHT||wp==VK_UP||wp==VK_DOWN)){
            int n=index_of(player)+((wp==VK_LEFT||wp==VK_UP)?-1:1);
            if(n>=0&&n<total(0)){keyfocus=0;player=nth(0,n);page=n/3;coords();}
        }else if((wp==VK_RETURN||wp==VK_SPACE)&&!(lp&(1LL<<30)))activate(keyfocus?keyfocus:START);
        InvalidateRect(w,NULL,FALSE);return 0;
    case WM_CLOSE:if(dialog){endform();coords();InvalidateRect(w,NULL,FALSE);}else choice=0;return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
static int ask(void){
    choice=-1;demo_mode=preview;player=recent_profile();page=index_of(player)/3;
    wchar_t env[2048]={0};
    if(GetEnvironmentVariableW(L"LARP_OVERLAY_THEME",env,LEN(env))>=LEN(env))env[0]=0;
    palette(env);coords();check_files();get_dates();
    GdiplusStartupInput input={0};input.GdiplusVersion=1; ULONG_PTR t=0;
    if(GdiplusStartup(&t,&input,NULL)!=Ok){warn(TX(seeLog));return 0;}
    GdipCreateFontFamilyFromName(L"Segoe UI",NULL,&fonts[0]);
    GdipCreateFontFamilyFromName(L"Segoe UI Black",NULL,&fonts[2]);
    GdipCreateFontFamilyFromName(L"Arial Black",NULL,&fonts[3]);
    WNDCLASSW cls={0};cls.hInstance=mod;cls.lpfnWndProc=picker_proc;cls.style=CS_DBLCLKS|CS_DROPSHADOW;
    cls.lpszClassName=L"VodkaPlayersPicker06";cls.hCursor=LoadCursorW(NULL,IDC_ARROW);
    RegisterClassW(&cls);
    POINT q={0};GetCursorPos(&q);
    MONITORINFO mi={0};mi.cbSize=sizeof(mi);
    GetMonitorInfoW(MonitorFromPoint(q,MONITOR_DEFAULTTOPRIMARY),&mi);
    RECT r=mi.rcWork;
    HDC dc=GetDC(NULL);zoom=GetDeviceCaps(dc,LOGPIXELSX)/96.f;ReleaseDC(NULL,dc);
    float zx=(r.right-r.left-32)/(float)W,zy=(r.bottom-r.top-36)/(float)H;
    if(zoom>zx)zoom=zx;
    if(zoom>zy)zoom=zy;
    if(zoom<.5f)zoom=.5f;
    int width=(int)(W*zoom+.5f),height=(int)(H*zoom+.5f);
    HWND w=CreateWindowExW(WS_EX_APPWINDOW,cls.lpszClassName,name,WS_POPUP|WS_CLIPCHILDREN|WS_MINIMIZEBOX|WS_SYSMENU,
        (r.left+r.right-width)/2,(r.top+r.bottom-height)/2,width,height,NULL,NULL,mod,NULL);
    if(w){
        mainwin=w;ShowWindow(w,SW_SHOWNORMAL);SetForegroundWindow(w);UpdateWindow(w);
        SetTimer(w,71,40,NULL);
        MSG m;
        while(choice<0&&GetMessageW(&m,NULL,0,0)>0){
            if(edit&&m.hwnd==edit&&m.message==WM_KEYDOWN&&(m.wParam==VK_RETURN||m.wParam==VK_ESCAPE||m.wParam==VK_TAB)){
                SendMessageW(w,WM_KEYDOWN,m.wParam,m.lParam);continue;
            }
            TranslateMessage(&m);DispatchMessageW(&m);
        }
        KillTimer(w,71);DestroyWindow(w);
    }else warn(TX(seeLog));
    for(int i=0;i<4;i++)if(fonts[i])GdipDeleteFontFamily(fonts[i]);
    GdiplusShutdown(t);
    return choice>0?choice:0;
}
