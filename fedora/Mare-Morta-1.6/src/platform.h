// Maré Morta | Autoria: calielfpinheiro12-sketch
// Subset of the stable SDL2 public C ABI used by this game.
#include <stdint.h>
typedef struct SDL_Window SDL_Window;
typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture SDL_Texture;
typedef union { uint32_t type; unsigned char raw[56]; uint64_t align; } Event;
extern int SDL_Init(uint32_t), SDL_PollEvent(Event*), SDL_SetRelativeMouseMode(int);
extern const char *SDL_GetError(void);
extern SDL_Window* SDL_CreateWindow(const char*,int,int,int,int,uint32_t);
extern SDL_Renderer* SDL_CreateRenderer(SDL_Window*,int,uint32_t);
extern SDL_Texture* SDL_CreateTexture(SDL_Renderer*,uint32_t,int,int,int);
extern int SDL_RenderSetLogicalSize(SDL_Renderer*,int,int), SDL_UpdateTexture(SDL_Texture*,const void*,const void*,int),SDL_RenderCopy(SDL_Renderer*,SDL_Texture*,const void*,const void*),SDL_RenderClear(SDL_Renderer*);
extern void SDL_RenderPresent(SDL_Renderer*),SDL_Quit(void),SDL_Delay(uint32_t);
extern const uint8_t* SDL_GetKeyboardState(int*);
extern uint32_t SDL_GetRelativeMouseState(int*,int*), SDL_GetTicks(void);
typedef struct {int freq; uint16_t format; uint8_t channels,silence; uint16_t samples,padding; uint32_t size; void (*callback)(void*,uint8_t*,int); void *userdata;} AudioSpec;
extern uint32_t SDL_OpenAudioDevice(const char*,int,const AudioSpec*,AudioSpec*,int);
extern void SDL_PauseAudioDevice(uint32_t,int),SDL_ClearQueuedAudio(uint32_t);
extern int SDL_QueueAudio(uint32_t,const void*,uint32_t);

extern int SDL_GetScancodeFromKey(int32_t key);
extern int SDL_PushEvent(Event *event);

extern SDL_Window *SDL_GetKeyboardFocus(void);
extern int SDL_setenv(const char*,const char*,int);

extern void SDL_LockAudioDevice(uint32_t),SDL_UnlockAudioDevice(uint32_t);

typedef struct SDL_Surface SDL_Surface;
extern SDL_Surface *SDL_CreateRGBSurfaceFrom(void*,int,int,int,int,uint32_t,uint32_t,uint32_t,uint32_t);
extern void SDL_SetWindowIcon(SDL_Window *,SDL_Surface *);
extern void SDL_FreeSurface(SDL_Surface *);
