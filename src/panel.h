#include "theme.h"
enum { W=952,H=556,PLAY=1,SETTINGS=2,CHECK=3,
ROW=4,EDITNAME=7,REMOVE=10,START=13,PLUS,PREV,NEXT,DOWNLOAD,CLOSE_X,MIN_X,CANCEL,CONFIRM,ACTIVE_LIST,ARCHIVE_LIST,VIEW_LOG,MAXID };
typedef struct {int x,y,w,h;} Box;
static Box areas[MAXID];

static int tab=PLAY,player=1,over,keyfocus,page,dialog,edit_id;
static int files[5],demo_mode,archive;
static VPColor c[NT];
static wchar_t saveinfo[MAX_ID+1][80],draft[NAMELEN+1];
static const wchar_t *failure;
static int complete(void){for(int i=0;i<5;i++)if(!files[i])return 0;return 1;}
static void palette(const wchar_t *s){read_theme(s,c);}
static void box(int id,int x,int y,int w,int h){areas[id]=(Box){x,y,w,h};}
static int at(int x,int y){
    for(int i=EDITNAME;i<REMOVE;i++){Box b=areas[i];if(x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h)return i;}
    for(int i=1;i<MAXID;i++){Box b=areas[i];if(x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h)return i;}
    return 0;
}
static int rowid(int i){return nth(tab==SETTINGS&&archive,3*page+i);}
static int roomy(void){return tab==PLAY&&!rowid(2);}
static int height_row(void){return roomy()?105:73;}
static int row_y(int i){return (roomy()?172:161)+(height_row()+(roomy()?15:11))*i;}
static void coords(void){
    memset(areas,0,sizeof(areas));
    box(CLOSE_X,906,0,45,36);box(MIN_X,861,0,45,36);
    if(dialog){
        box(CANCEL,273,334,174,48);
        if(dialog!=HIDE||total(0)>1)box(CONFIRM,457,334,222,48);
        return;
    }
    for(int i=1;i<=3;i++)box(i,12,126+(i-1)*51,196,45);
    box(START,727,485,181,51);
    box(VIEW_LOG,13,340,194,44);
    if(tab==CHECK){box(DOWNLOAD,264,409,224,40);return;}
    if(tab==PLAY){box(PLUS,710,68,198,43);}
    if(tab==SETTINGS){box(ACTIVE_LIST,678,68,124,43);box(ARCHIVE_LIST,806,68,102,43);}
    for(int i=0;i<3;i++)if(rowid(i)){
        int y=row_y(i),h=height_row();
        if(tab==PLAY){
            box(ROW+i,264,y,644,h);
            int size=label_width(rowid(i));
            box(EDITNAME+i,350+(size>427?427:size),y+h/2-29,34,32);
        }
        else if(tab==SETTINGS&&(archive||total(0)>1))box(REMOVE+i,745,y+15,148,43);
    }
    if(page>0)box(PREV,784,416,42,36);
    if(rowid(3))box(NEXT,866,416,42,36);
}
static void ln(int x,int y,int xx,int yy,VPColor col,int weight){line(x,y,xx,yy,col,weight);}
static void arrow(int x,int y,VPColor col){
    ln(x,y+5,x+13,y+5,col,2);ln(x+8,y,x+13,y+5,col,2);ln(x+8,y+10,x+13,y+5,col,2);
}
static void nav_icon(int i,int x,int y,VPColor col){
    if(i==1){
        circ(x+8,y-4,4,col,2);arc(x+1,y+2,14,10,180,180,col,2);
        arc(x+10,y-8,8,8,-70,140,col,2);arc(x+11,y+2,10,10,-70,70,col,2);
    }else if(i==2){
        for(int j=0;j<3;j++){
            int a=x+((j==1)?13:6),b=y-7+j*7;
            ln(x+1,b,a-3,b,col,2);ln(a+3,b,x+19,b,col,2);circ(a,b,2,col,2);
        }
    }else{
        for(int j=0;j<4;j++)rect(x+1+(j%2)*10,y-8+(j/2)*10,7,7,2,col,2);
    }
}
static void swatch(int x,int y,const VPColor *a) {
    for(int i=0;i<3;i++){int j=i==0?BASE:(i==1?SURFACE:ACCENT);
        circ(x+i*15,y,6,a[j],0);circ(x+i*15,y,6,c[STRONG],1);}
}

static void button(int id,const wchar_t *s,int size,int accent){
    Box b=areas[id];if(!b.w)return;
    rect(b.x,b.y,b.w,b.h,8,c[accent?ACCENT:over==id?HOVER:SURFACE],0);
    if(keyfocus==id||over==id)rect(b.x+2,b.y+2,b.w-4,b.h-4,7,c[accent?ONACC:ACCENT],1);
    txt(s,b.x+3,b.y+b.h/2,b.w-6,size,1,c[accent?ONACC:FG],1);
}
static void pencil(int id){
    Box b=areas[id];int x=b.x+9,y=b.y+8;
    VPColor ink=c[over==id||keyfocus==id?ACCENT:MUTED];
    if(over==id)rect(b.x,b.y,b.w,b.h,7,c[BASE],0);
    ln(x+1,y+11,x+11,y+1,ink,2);ln(x+11,y+1,x+15,y+5,ink,2);
    ln(x+15,y+5,x+5,y+15,ink,2);ln(x+5,y+15,x,y+16,ink,2);
    ln(x,y+16,x+1,y+11,ink,2);ln(x+9,y+3,x+13,y+7,ink,1);
}
static void form(void){
    const wchar_t *titles[]={L"",TX(new),TX(rename),TX(hideQ),TX(restoreQ)};
    const wchar_t *actions[]={L"",TX(add),TX(save),TX(hide),TX(restore)};
    rect(0,0,W,H,0,c[BASE],0);rect(233,124,486,299,18,c[PANEL],0);
    rect(233,124,486,299,18,c[EDGE],1);
    txt(titles[dialog],272,175,411,29,2,c[FG],0);
    if(dialog<=RENAME){
        txt(TX(name),273,219,394,15,1,c[MUTED],0);
        rect(273,239,406,51,8,c[BASE],0);rect(273,239,406,51,8,c[STRONG],1);
#ifdef MOCK_UI
        txt(draft,286,264,372,17,0,c[FG],0);
#endif
    }else{
        txt(book.row[edit_id].label,273,220,407,20,1,c[FG],0);
        txt(dialog==HIDE?TX(kept):TX(returned),273,259,407,15,0,c[MUTED],0);
        txt(dialog==HIDE?TX(undo):TX(available),273,281,407,15,0,c[MUTED],0);
    }
    if(failure)txt(failure,273,311,407,14,1,c[CAUTION],0);
    else if(dialog<=RENAME)txt(TX(limit),273,311,400,14,0,c[MUTED],0);
    button(CANCEL,TX(cancel),16,dialog==HIDE);button(CONFIRM,actions[dialog],16,dialog!=HIDE);
}
static void panel(void){
    const wchar_t *components[]={L"VISE Core",TX(loader),TX(game),TX(map),TX(change)};
    const wchar_t *nav[]={TX(profiles),TX(options),TX(components)};
    coords();
    if(dialog){form();return;}
    rect(0,0,W,H,0,c[BASE],0);
    rect(220,36,W-200,452,16,c[PANEL],0);
    rect(0,466,W,90,0,c[BASE],0);
    ln(0,466,W,466,c[EDGE],1);
    txt(L"VODKA",23,48,171,38,3,c[FG],0);
    txt(L"P L A Y E R S",27,79,165,16,2,c[FG],0);
    rect(27,96,158,22,5,c[ACCENT],0);
    txt(TX(by),28,107,156,13,2,c[ONACC],1);
    for(int i=1;i<=3;i++){
        Box a=areas[i];
        if(tab==i||over==i)rect(a.x,a.y,a.w,a.h,9,c[over==i?HOVER:SURFACE],0);
        VPColor ink=c[i==tab||over==i?FG:MUTED];
        nav_icon(i,28,a.y+22,ink);
        txt(nav[i-1],62,a.y+22,141,16,tab==i,ink,0);
    }
    if(over==VIEW_LOG)rect(13,340,194,44,9,c[HOVER],0);
    txt(TX(log),29,362,157,16,1,c[over==VIEW_LOG?FG:MUTED],0);
    arrow(178,357,c[MUTED]);
    rect(13,399,194,48,9,c[SURFACE],0);
    swatch(34,423,c);
    txt(L"v1.1-rc.1",92,423,97,15,1,c[MUTED],0);

    if(over==CLOSE_X)rect(906,0,46,36,0,c[SURFACE],0);
    if(over==MIN_X)rect(861,0,45,36,0,c[SURFACE],0);
    ln(878,18,889,18,c[MUTED],1);
    ln(923,13,933,23,c[MUTED],1);ln(933,13,923,23,c[MUTED],1);
    const wchar_t *title=tab==PLAY?TX(who):nav[tab-1];
    txt(title,263,89,405,34,2,c[FG],0);
    if(tab==SETTINGS){button(ACTIVE_LIST,TX(players),15,!archive);button(ARCHIVE_LIST,TX(archive),15,archive);}
    if(tab!=PLAY)txt(tab==SETTINGS?(archive?TX(restoreHint):TX(hideHint)):TX(check),265,131,648,16,0,c[MUTED],0);
    if(tab!=CHECK){
        button(PLUS,TX(addPlayer),16,0);
        if(!rowid(0))txt(TX(empty),264,279,644,19,1,c[MUTED],1);
        for(int i=0;i<3;i++){
            int id=rowid(i);if(!id)break;
            int h=height_row(),y=row_y(i),sel=tab==PLAY&&player==id;
            rect(264,y,644,h,11,c[sel||over==ROW+i?HOVER:SURFACE],0);
            rect(264,y,644,h,11,c[sel?ACCENT:EDGE],sel?2:1);
            y+=(h-73)/2;
            circ(306,y+36,23,c[sel?ACCENT:BASE],0);
            VPColor col=c[sel?ONACC:FG];
            circ(306,y+31,6,col,2);arc(295,y+40,22,14,180,180,col,2);
            if(id%2==0){arc(295,y+20,22,22,180,180,col,2);ln(295,y+30,295,y+35,col,3);ln(317,y+30,317,y+35,col,3);}
            txt(book.row[id].label,348,y+24,tab==PLAY?427:374,19,2,c[FG],0);
            txt(saveinfo[id],348,y+50,320,14,0,c[MUTED],0);
            if(tab==PLAY){
                pencil(EDITNAME+i);
            }else if(archive)button(REMOVE+i,TX(restore),14,0);
            else if(total(0)>1)button(REMOVE+i,TX(remove),14,0);
            else txt(TX(only),687,y+36,196,14,0,c[MUTED],2);
        }
        if(page||rowid(3)){
            wchar_t n[32];swprintf(n,32,L"%d / %d",page+1,(total(tab==SETTINGS&&archive)+2)/3);
            txt(n,696,434,78,14,1,c[MUTED],2);
            button(PREV,L"‹",24,0);button(NEXT,L"›",24,0);
        }
    }else{
        for(int i=0;i<5;i++){
            int y=184+46*i;ln(264,y+22,908,y+22,c[EDGE],1);
            txt(components[i],265,y,400,16,1,c[FG],0);
            txt(files[i]?TX(found):TX(missing),670,y,233,15,1,c[files[i]?GOOD:CAUTION],2);
        }
        rect(264,409,224,40,9,c[over==DOWNLOAD?HOVER:SURFACE],0);
        txt(L"VISE  /  GitHub",282,429,170,15,1,c[FG],0);
        arrow(453,424,c[FG]);
    }
    int ok=complete();
    circ(33,511,5,c[demo_mode?MUTED:ok?GOOD:CAUTION],0);
    wchar_t hint[110];swprintf(hint,110,L"Esc  /  %ls",TX(change));
    txt(demo_mode?TX(preview):ok?hint:TX(checkVise),52,511,650,15,1,c[MUTED],0);
    rect(727,485,181,51,10,c[ACCENT],0);
    if(over==START)rect(731,489,173,43,8,c[ONACC],1);
    if(tab==PLAY){
        triangle(772,504,c[ONACC]);txt(demo_mode?TX(done):TX(play),800,510,99,19,1,c[ONACC],0);
    }else{
        txt(TX(profiles),727,510,181,17,1,c[ONACC],1);
    }
    if(keyfocus>0&&areas[keyfocus].w){
        Box a=areas[keyfocus];rect(a.x-3,a.y-3,a.w+6,a.h+6,12,c[ACCENT],1);
    }
    rect(0,0,W-1,H-1,0,c[EDGE],1);
}
