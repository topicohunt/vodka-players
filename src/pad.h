/* Shared XInput fallback for the launcher and the pause page. */
static unsigned pad_state(void){
    unsigned v=0;
    XINPUT_STATE s;
#ifdef _WIN32
    static volatile LONG absent[4];
    DWORD now=GetTickCount();
#endif
    for(DWORD j=0;j<4;j++){
#ifdef _WIN32
        DWORD when=(DWORD)absent[j];
        if(when&&now-when<850u)continue;
#endif
        if(XInputGetState(j,&s)!=ERROR_SUCCESS){
#ifdef _WIN32
            absent[j]=(LONG)now;
#endif
            continue;
        }
#ifdef _WIN32
        absent[j]=0;
#endif
        WORD b=s.Gamepad.wButtons;
        if((b&XINPUT_GAMEPAD_DPAD_UP)||s.Gamepad.sThumbLY>18000)v|=NAV_UP;
        if((b&XINPUT_GAMEPAD_DPAD_DOWN)||s.Gamepad.sThumbLY< -18000)v|=NAV_DOWN;
        if((b&XINPUT_GAMEPAD_DPAD_LEFT)||s.Gamepad.sThumbLX< -18000)v|=NAV_LEFT;
        if((b&XINPUT_GAMEPAD_DPAD_RIGHT)||s.Gamepad.sThumbLX>18000)v|=NAV_RIGHT;
        if(b&XINPUT_GAMEPAD_A)v|=OK_KEY;
        if(b&XINPUT_GAMEPAD_B)v|=RETURN_KEY;
        if(v){break;}
    }
    return v;
}
