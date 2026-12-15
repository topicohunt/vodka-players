"""Simulate VISE dispatch before its default action, including a host whose
copied profile entry goes straight to Photo Studio if Up reaches the game."""
from pathlib import Path
import tempfile,subprocess
from test_native import driver,shim,s,here
for f in ['pause.c','pair.h','icon_watch.c','icon_draw.h']:
    code=Path(f).read_text()
    assert not any(word in code for word in ('SendInput','keybd_event','PostMessage','return_settings','Sleep('))
shim=shim.replace('static int held,padbutton;', 'static int held,padbutton,stick;').replace('state->Gamepad.wButtons=padbutton;', 'state->Gamepad.wButtons=padbutton;state->Gamepad.sThumbLY=stick;')
i=driver.index('    pause_tap(NULL,VK_ESCAPE')
body=driver[:i]+r'''
    vise_pause_command_v1 move={.size=sizeof(move),.kind=VISE_PAUSE_CMD_UNKNOWN};
    vise_pause_command_v1 ok={.size=sizeof(ok),.kind=VISE_PAUSE_CMD_ACCEPT};
    data.icon_x=85;data.icon_y=906;
    vise_draw_api_v1 d={sizeof(d),NULL,2560,1440,rect,NULL,line,text,measure};
    #define FRAME(upperRow) do {clockms+=16;data.icon_stamp=clockms;data.upper=(upperRow);data.cover=data.upper!=0;data.focus_stamp=data.cover?0:clockms;frame(NULL,&d);}while(0)
    #define COMMAND(ev) descriptor.on_command(NULL,row,&(ev))
    #define INPUT(dir) do {held=which==0?((dir)==1?VK_UP:(dir)==2?VK_DOWN:0):which==1?((dir)==1?'W':(dir)==2?'S':0):0;padbutton=which==2?(dir):0;stick=which==3?((dir)==1?25000:(dir)==2?-25000:0):0;}while(0)
    for(int which=0;which<4;which++){
        for(int repeat=0;repeat<32;repeat++){
            clockms+=250;INPUT(0);FRAME(2);
            assert(!data.choice&&!activepage);
            FRAME(1);assert(data.choice==AT_SETTINGS&&activepage);
            INPUT(2);assert(COMMAND(move)&&data.choice==TO_PROFILE);
            for(int j=0;j<repeat;j++){FRAME(0);assert(COMMAND(move)&&data.choice==TO_PROFILE);}
            INPUT(0);FRAME(0);
            /* A consumed event cannot move the real game focus to Photo. */
            INPUT(1);int consumed=COMMAND(move);
            assert(consumed&&data.choice==AT_SETTINGS);
            for(int j=0;j<repeat;j++){FRAME(1);assert(COMMAND(move)&&data.choice==AT_SETTINGS);}
            INPUT(0);FRAME(1);
            if(repeat%2){
                INPUT(1);assert(!COMMAND(move)&&!data.choice&&!activepage);
                INPUT(0);FRAME(2);assert(!active);
            }else{
                assert(!COMMAND(ok)&&!data.choice&&!activepage&&!active);
            }
            /* Enter via an already focused cloned entry, e.g. mouse. */
            clockms+=90;FRAME(0);assert(data.choice==AT_PROFILE);
            INPUT(1);assert(COMMAND(move)&&data.choice==TO_SETTINGS);
            INPUT(0);FRAME(1);
            INPUT(2);assert(COMMAND(move)&&data.choice==AT_PROFILE);
            INPUT(0);FRAME(0);
            INPUT(1);assert(COMMAND(move)&&data.choice==TO_SETTINGS);
            INPUT(0);FRAME(1);INPUT(1);assert(!COMMAND(move)&&!activepage);
            INPUT(0);FRAME(2);assert(!data.choice&&!active&&!data.request);
        }
    }
    clockms+=150;FRAME(0);held=VK_UP;assert(COMMAND(move)&&data.choice==TO_SETTINGS);held=0;
    assert(!COMMAND(ok)&&!data.choice&&!activepage);
    assert(!descriptor.on_select(NULL,row)&&!active&&!data.request);
    clockms+=150;FRAME(1);held=VK_DOWN;assert(COMMAND(move));held=0;FRAME(0);
    assert(COMMAND(ok)&&active&&data.page_open&&menu.screen==PICK);
    paint(0,0);paint(VK_RETURN,0);assert(menu.screen==QUESTION&&!menu.yes&&!data.request);
    paint(0,0);paint(VK_ESCAPE,0);paint(0,0);paint(VK_ESCAPE,0);
    assert(!active&&!data.page_open&&!data.choice&&!data.request&&!activepage);
    held=0;clockms+=120;FRAME(1);held=VK_DOWN;assert(COMMAND(move));held=0;FRAME(0);
    for(int y=586;y<=650;y++)margin[y]=0xe2e2e2;
    assert(!COMMAND(ok)&&!active&&!data.choice&&!activepage);
    memset(margin,0,sizeof(margin));clockms+=150;FRAME(1);clockms+=120;assert(!COMMAND(move)&&!data.choice);
    FRAME(1);held=VK_LBUTTON;assert(!COMMAND(move)&&!activepage);held=0;
    clockms+=150;FRAME(1);held=VK_ESCAPE;assert(!COMMAND(move)&&!activepage);
    held=0;clockms+=150;FRAME(1);data.icon_stamp=0;frame(NULL,&d);assert(!data.choice&&!activepage);
    vise_plugin_shutdown(&host);assert(!session);
    puts("PASS: 256 navigation runs, both anchors, arrow keys, W/S, pad and stick, repeat suppression, Settings/Photo passthrough, Enter, Back, mouse and loss of focus");
}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'pair.c';p.write_text(shim+s+body)
    subprocess.run(['gcc','-O1','-fsanitize=undefined','-I',str(here),str(p),'-o',d+'/pair'],check=True)
    subprocess.run([d+'/pair'],check=True)
