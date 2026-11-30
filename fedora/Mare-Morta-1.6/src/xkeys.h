// Maré Morta | Autoria: calielfpinheiro12-sketch
// Optional X11 input path. Read only the four movement keys and only while
// the game owns keyboard focus. No dependency on X11 in the normal mode.
#include <dlfcn.h>
typedef struct _XDisplay XDisplay;
static void *xlib;
static XDisplay *xd;
static int (*query_keys)(XDisplay *,char *);
static unsigned char (*to_code)(XDisplay *,unsigned long);
static int (*close_display)(XDisplay *);
static unsigned char xcodes[4];
static const int move_codes[4]={KEY_W,KEY_A,KEY_S,KEY_D};
static int open_xkeys(void){
 xlib=dlopen("libX11.so.6",RTLD_NOW);
 if(!xlib)return 0;
 XDisplay *(*open_display)(const char *)=dlsym(xlib,"XOpenDisplay");
 query_keys=dlsym(xlib,"XQueryKeymap");
 to_code=dlsym(xlib,"XKeysymToKeycode");close_display=dlsym(xlib,"XCloseDisplay");
 if(!open_display||!query_keys||!to_code||!close_display)return 0;
 xd=open_display(NULL);if(!xd)return 0;
 for(int i=0;i<4;i++){xcodes[i]=to_code(xd,"wasd"[i]);if(!xcodes[i])return 0;}
 return 1;
}
static void physical_move_keys(uint8_t *keys){
 unsigned char bits[32]={0};query_keys(xd,(char *)bits);
 for(int i=0;i<4;i++)keys[move_codes[i]]=(bits[xcodes[i]/8]>>(xcodes[i]%8))&1;
}
