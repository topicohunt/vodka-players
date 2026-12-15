#ifndef VP_SESSION
#define VP_SESSION
#include <stdint.h>
/* One anonymous inherited Windows mapping per launch. No save files or
   shared pending-choice files. The parent validates every target ID. */
#define VP_VERSION 0x56510001u
#define VP_COUNT 24
#define VP_ENV L"VODKAPLAYERS_SESSION_1_0"
/* Two monochrome coverage masks of the game's own captions. Only kept
   in this game's anonymous mapping. No background images or font files. */
#define MAX_SPANS 24576
typedef struct {uint16_t x,w;uint8_t y,alpha;} RowSpan;
typedef struct {int n,x0,y0; RowSpan spans[MAX_SPANS];} RowMask;
enum { AUTO_ROW=0, AT_SETTINGS, TO_PROFILE, AT_PROFILE, TO_SETTINGS };
typedef struct {int id;char name[100];} Profile;
typedef struct {
    uint32_t version;
    int count,owner;
    volatile LONG request,failed;
    LONG language;volatile LONG paused,hud_seen;
    Profile list[VP_COUNT];
    volatile LONG icon_stamp,icon_x,icon_y,icon_hint;
    volatile LONG menu_stage,cover;
    volatile LONG rail[12];
    volatile LONG focus_stamp,repair,page_open;
    volatile LONG upper,choice,mask_height;
    RowMask caption[2];
} Session;
#endif
