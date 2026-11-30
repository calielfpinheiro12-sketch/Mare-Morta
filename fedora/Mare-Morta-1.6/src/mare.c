// Maré Morta | Autoria: calielfpinheiro12-sketch
#include "platform.h"
#include "icon.h"
#include "art.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>
#define W 640
#define H 360
#define NX 192
#define NY 40
#define RELAY_COUNT 6
#define CURE_SECONDS 20
#define CAP 180
#define PI 3.14159265f
enum {Z,PALM,BIKE,BUGGY,SERUM,AMMO,RELAY,EXIT};
enum {TITLE,PLAY,PAUSE,WIN,LOST};
typedef struct {float x,y,hp,wait,phase;int type,on,breed;} Thing;
static Thing things[CAP];
static int world[NY][NX],dist[NY][NX],mode,ride,done,kills,doses,shots,action,event,lastEvent,audioOn=1;
static float px,py,ang,height,vz,hp,infection,clockGame,eventTimer,eventLeft,noticeLeft,cool,flash,hurt,pathTimer,spawnTimer,lureX,lureY,bob;
static char notice[100];
static uint32_t screen[H][W],audioDev;
static float depth[W],eye,horizon;
static const unsigned *zframes[]={z0,z1,z2,z3};
static const unsigned *icons[]={z0,palm,bike,buggy,serum,ammo,relay,exitmark};
static float size[]={1.65,4.9,1.45,2.2,.85,.85,2.2,3.1};
static const char *places[]={"FEIRINHA","MEIRELES","MUCURIPE"};
static int clampi(int a,int lo,int hi){return a<lo?lo:a>hi?hi:a;}
static float rf(void){return (float)rand()/((float)RAND_MAX+1.f);}
static void msg(const char*s){snprintf(notice,sizeof notice,"%s",s);noticeLeft=4;}
#include "music.h"
enum { WALKER,RUNNER,FISHER };
static const float pace[]={1.f,1.52f,.77f};
static const int vitality[]={2,1,4},biteDamage[]={9,6,14};
static float nextGrowl;
static unsigned costumes[2][4][64*80];
static void costumes_init(void){
 for(int b=0;b<2;b++)for(int frame=0;frame<4;frame++)for(int y=0;y<80;y++)for(int x=0;x<64;x++){
   int sx=b==0?32+(x-32)*11/10:32+(x-32)*4/5;
   unsigned c=sx>=0&&sx<64?zframes[frame][y*64+sx]:0;
   if(c==0x167b79||c==0x39b49a)c=b==0?(y==34||y==35?0xffe5ac:0xe76c49):(y<32?0xffcc68:0xcaa14f);
   if(b==0&&y>=10&&y<=12&&x>21&&x<42)c=0xff875c;
   if(b==1&&((y>=3&&y<=9&&x>=21&&x<=42)||(y==10&&x>=15&&x<=48)))c=y==8?0x674638:0xe3bd77;
   if(b==1&&y>34&&y<51&&c==0xcaa14f&&(x+y)%7<2)c=0x786548;
   costumes[b][frame][y*64+x]=c;
 }
}
static void sound(int note,int length,int slide){
 if(!audioDev||!audioOn)return;
 int16_t buf[5000];int n=clampi(length*22,1,5000);float phase=0;
 for(int i=0;i<n;i++){float q=(float)i/n;phase+=(note+slide*q)/22050.f;buf[i]=(phase-floorf(phase)<.36f?1:-1)*1600*(1-q);}
 SDL_LockAudioDevice(audioDev);memcpy(effect,buf,n*sizeof *buf);effectLen=n;effectPos=0;SDL_UnlockAudioDevice(audioDev);
}
static int add(int type,float x,float y){
 for(int i=type==Z?CAP-24:0;i<(type==Z?CAP:CAP-24);i++)if(!things[i].on){things[i]=(Thing){x,y,2,0,rf()*6,type,1};return i;}
 return -1;
}
static int tile(int x,int y){return x>=0&&x<NX&&y>=0&&y<NY?world[y][x]:0;}
static int walk(int x,int y){return x>0&&x<NX-1&&y>=4&&y<NY-1&&!tile(x,y);}
static int fits(float x,float y,float r){
 return walk(floorf(x-r),floorf(y-r))&&walk(floorf(x+r),floorf(y-r))&&walk(floorf(x-r),floorf(y+r))&&walk(floorf(x+r),floorf(y+r));
}
static void move(float*x,float*y,float dx,float dy,float r){
 if(fits(*x+dx,*y,r))*x+=dx;
 if(fits(*x,*y+dy,r))*y+=dy;
}
static void add_zombie(float x,float y,int breed){
 int i=add(Z,x,y);
 if(i>=0){things[i].breed=breed;things[i].hp=vitality[breed];}
}
static int local_zombies(float radius){
 int count=0;
 for(int i=0;i<CAP;i++){
   Thing *t=&things[i];
   if(t->on&&t->type==Z&&hypotf(t->x-px,t->y-py)<=radius)count++;
 }
 return count;
}
static void spawn(void){
 int total=0,remote=-1;float farthest=38;
 for(int i=0;i<CAP;i++){
   Thing *t=&things[i];if(!t->on||t->type!=Z)continue;
   total++;float d=hypotf(t->x-px,t->y-py);
   if(d>farthest){remote=i;farthest=d;}
 }
 if(total>=24&&remote<0)return;
 for(int attempt=0;attempt<64;attempt++){
   float heading=rf()*2*PI,range=9+rf()*12;
   float x=px+range*cosf(heading),y=py+range*sinf(heading);
   if(!fits(x,y,.35))continue;
   if(total>=24)things[remote].on=0;
   add_zombie(x,y,rand()%3);return;
 }
}
static void reinforce(void){
 int target=8+(int)px/32;
 int missing=target-local_zombies(25);
 for(int i=0;i<missing&&i<4;i++)spawn();
}
static void init(void){
 if(audioDev){SDL_LockAudioDevice(audioDev);cursor=0;effectLen=effectPos=0;SDL_UnlockAudioDevice(audioDev);}
 memset(things,0,sizeof things);memset(world,0,sizeof world);
 for(int x=1;x<NX-1;x++)for(int y=36;y<NY;y++)world[y][x]=2+x/5%3;
 for(int x=9;x<NX-5;x+=12)for(int j=0;j<3;j++)for(int y=13;y<16;y++)world[y][x+j]=1;
 // Separate blocks leave through streets around a central square.
 for(int x=17;x<NX-9;x+=18){
   if(x==53||x==125)continue;
   for(int j=0;j<6;j++)for(int y=23;y<27;y++)world[y][x+j]=2+x%3;
 }
 px=17.5;py=11.5;ang=0;height=vz=0;hp=100;infection=-1;shots=18;doses=1;done=kills=0;ride=-1;
 clockGame=eventLeft=pathTimer=cool=flash=hurt=bob=0;event=-1;lastEvent=-1;eventTimer=13;spawnTimer=2;
 for(int x=4;x<NX-2;x+=6)add(PALM,x,6+(x%3)*.4);
 add(BIKE,21,10);add(BUGGY,40,20);add(RELAY,28,10);add(RELAY,56,26);add(RELAY,80,9);
 add(RELAY,101,33);add(RELAY,139,19);add(RELAY,174,10);
 add(BIKE,108,30);add(BUGGY,147,20);add(EXIT,186,6);for(int x=9;x<NX-4;x+=9){add(AMMO,x,11);add(SERUM,x+1,16);}
 for(int x=8;x<NX-5;x+=13){add(PALM,x,28);add(AMMO,x+1,29);}
 add_zombie(28,11.7,WALKER);add_zombie(30,18,RUNNER);add_zombie(35,11,FISHER);nextGrowl=3;for(int i=0;i<6;i++)spawn();
 msg("Rádio do cais: ligue as seis antenas. Procure o sinal amarelo!");
}
static void flow(void){
 int x=event==0&&eventLeft>0?(int)lureX:(int)px,y=event==0&&eventLeft>0?(int)lureY:(int)py;
 int queue[NX*NY],a=0,b=0;memset(dist,-1,sizeof dist);dist[y][x]=0;queue[b++]=y*NX+x;
 const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
 while(a<b){int p=queue[a++],cx=p%NX,cy=p/NX;
 for(int k=0;k<4;k++){int u=cx+dx[k],v=cy+dy[k];if(walk(u,v)&&dist[v][u]<0){dist[v][u]=dist[cy][cx]+1;queue[b++]=v*NX+u;}}}
}
static void chaos(int e){
 event=lastEvent=e;eventLeft=10;eventTimer=21+rf()*10;
 if(e==0){lureX=clampi((int)px+5,2,NX-3)+.5;lureY=10.5;msg("FORRÓ PIRATA! O paredão atrai a horda por 10 s.");}
 if(e==1){msg("MARÉ LUNAR! Seus pulos ficaram enormes por 10 s.");}
 if(e==2){for(int i=0;i<8;i++){float x=px+rf()*8-4,y=py+rf()*8-4;if(fits(x,y,.2))add(i%2?AMMO:SERUM,x,y);}msg("ENTREGA MALUCA! Caixas de suprimentos caíram por perto.");}
 if(e==3){for(int i=0;i<4;i++)spawn();msg("ARRASTÃO DE PATINS! A horda ganhou velocidade por 10 s.");}
 sound(430,170,320);pathTimer=0;
}
static int nearest(void){
 int best=-1,priority=-1;float range=2.3;
 for(int i=0;i<CAP;i++){
   Thing *t=&things[i];if(!t->on)continue;
   int goal=t->type==RELAY||t->type==EXIT;
   if(!goal&&t->type!=BIKE&&t->type!=BUGGY)continue;
   float d=hypotf(t->x-px,t->y-py);
   if(d<2.3&&(goal>priority||(goal==priority&&d<range))){
     priority=goal;range=d;best=i;
   }
 }
 return best;
}
static void interact(void){
 if(ride>=0){things[ride].x=px;things[ride].y=py;ride=-1;msg("A pé no calçadão.");return;}
 int i=nearest();
 if(i>=0&&(things[i].type==RELAY||things[i].type==EXIT)){
 if(things[i].type==RELAY){things[i].on=0;done++;sound(550,130,400);msg(done==RELAY_COUNT?"Sinal completo! Vá ao embarque verde no Mucuripe.":"Antena ligada! Siga para o próximo sinal amarelo.");}
 else if(done==RELAY_COUNT){mode=WIN;sound(600,210,400);}else msg("Rádio sem sinal. Ligue as seis antenas para embarcar.");return;}

 if(i>=0){ride=i;height=vz=0;msg(things[i].type==BIKE?"Bicicleta adquirida! E para descer.":"Buggy adquirido! Você pode atropelar a horda.");}
}
static void cure(void){
 if(ride>=0){msg("Desça com E antes de aplicar o soro com Q.");return;}
 if(!doses){msg("Sem soro. Procure uma caixa verde com a cruz.");return;}
 if(infection<0&&hp>=100){msg("Saúde completa. Soro guardado.");return;}
 doses--;infection=-1;hp=fminf(100,hp+35);msg("Soro aplicado. Infecção curada.");sound(340,110,240);}
static void attack(int pulse){
 if(cool>0)return;
 if(pulse&&!shots){msg("Sem cargas. Use F para golpear com o remo.");cool=.25;return;}
 if(pulse)shots--;action=pulse;cool=pulse?.27:.48;flash=.2;sound(pulse?700:150,85,pulse?-530:-65);
 float best=pulse?18:2.2;int hit=-1;
 for(int i=0;i<CAP;i++){Thing*t=things+i;if(!t->on||t->type!=Z)continue;
 float dx=t->x-px,dy=t->y-py,f=dx*cosf(ang)+dy*sinf(ang),side=fabsf(dy*cosf(ang)-dx*sinf(ang));
 if(f<=0||f>=best||side>(pulse?.43:.85)||height>1.5)continue;
 int clear=1;for(float k=.15;k<f;k+=.15)if(tile((int)(px+dx*k/f),(int)(py+dy*k/f))){clear=0;break;}
 if(clear){hit=i;best=f;}}
 if(hit>=0){Thing*t=things+hit;t->hp-=pulse?1:2;t->wait=.6;if(t->hp<=0){t->on=0;kills++;}}
}
static void jump(void){if(ride<0&&height==0)vz=event==1&&eventLeft>0?8.3:5.4;}
enum { KEY_A=4, KEY_D=7, KEY_S=22, KEY_W=26, RIGHT=79, LEFT=80, DOWN=81, UP=82 };
#include "xkeys.h"
static int panel,practice,xinput;
static char keyDisplay[5]="----";
static float stepSpeed,totalTravel;
static int requested;
static int pressed(const uint8_t *keys,int scan){return keys[scan]!=0;}
static void tick(float dt,const uint8_t*k){
 clockGame+=dt;eventLeft-=dt;eventTimer-=dt;cool-=dt;flash-=dt;hurt-=dt;noticeLeft-=dt;
 if(!practice&&eventTimer<=0){int e=rand()%4;if(e==lastEvent)e=(e+1+rand()%3)%4;chaos(e);}
 if(event==0&&eventLeft>0&&(int)(clockGame*4)!=(int)((clockGame-dt)*4)){
 static const int riff[8]={392,494,587,494,440,523,659,523};sound(riff[(int)(clockGame*4)%8],85,-25);}
 if(!practice&&(spawnTimer-=dt)<=0){reinforce();spawnTimer=2;}
 ang+=(pressed(k,RIGHT)-pressed(k,LEFT))*dt*2.2;
 int forward=pressed(k,KEY_W)||pressed(k,UP);
 int back=pressed(k,KEY_S)||pressed(k,DOWN);
 float fw=forward-back;
 float side=pressed(k,KEY_D)-pressed(k,KEY_A);
 float len=hypotf(fw,side);
 requested=len>0;stepSpeed=0;
 for(int i=0;i<4;i++)keyDisplay[i]=k[move_codes[i]]?"WASD"[i]:'-';
 if(len>0){float speed=ride<0?(k[225]||k[229]?4.7:3.2):(things[ride].type==BIKE?6.3:9.2);
 float dx=(cosf(ang)*fw-sinf(ang)*side)*speed*dt/len,dy=(sinf(ang)*fw+cosf(ang)*side)*speed*dt/len;
 float ox=px,oy=py;
 move(&px,&py,dx,dy,.25);
 float traveled=hypotf(px-ox,py-oy);
 totalTravel+=traveled;stepSpeed=dt>0?traveled/dt:0;bob+=dt*speed*2.2;}
 if(height>0||vz>0){vz-=12*dt;height=fmaxf(0,height+vz*dt);}
 if((pathTimer-=dt)<=0){flow();pathTimer=.25;}
 for(int i=0;i<CAP;i++){Thing*t=things+i;if(!t->on)continue;
 float dx=px-t->x,dy=py-t->y,d=hypotf(dx,dy);
 if((t->type==AMMO||t->type==SERUM)&&d<1.05){if(t->type==AMMO){shots+=8;msg("+8 cargas de pulso");}else{doses++;msg("+1 soro de cura");}t->on=0;sound(490,65,230);}
 if(t->type!=Z)continue;
 t->wait-=dt;if(ride>=0&&things[ride].type==BUGGY&&len>0&&d<1.05){t->on=0;kills++;continue;}
 if(d<.95&&height<.85&&t->wait<=0&&hurt<=0){hp-=biteDamage[t->breed];if(infection<0)infection=CURE_SECONDS;hurt=1.25;t->wait=1.7;msg(ride>=0?"Mordida! Desça com E e use o soro com Q.":"Mordida! Use Q para aplicar soro.");zvoice(t->breed,1,1);nextGrowl=3+rf()*3;}
 if(t->wait>.9)continue;
 int cx=t->x,cy=t->y,best=dist[cy][cx];float tx=px,ty=py;
 if(event==0&&eventLeft>0){tx=lureX;ty=lureY;}
 if(best>0){const int ax[]={1,0,-1,0},ay[]={0,1,0,-1};int start=i%4;
 for(int n=0;n<4;n++){int j=(start+n)%4,v=dist[cy+ay[j]][cx+ax[j]];if(v>=0&&v<best){best=v;tx=cx+ax[j]+.5;ty=cy+ay[j]+.5;}}}
 dx=tx-t->x;dy=ty-t->y;d=hypotf(dx,dy);float step=dt*(event==3&&eventLeft>0?2.3:1.1)*pace[t->breed]*(1+.12*sinf(t->phase));
 if(d>.06)move(&t->x,&t->y,dx*fminf(step,d)/d,dy*fminf(step,d)/d,.15);}
 if((nextGrowl-=dt)<=0){
   int best=-1;float weight=0,range=0;
   for(int i=CAP-24;i<CAP;i++){
     Thing *t=&things[i];if(!t->on)continue;
     float d=hypotf(t->x-px,t->y-py);
     if(d<15){float w=(16-d)*(.5f+rf());if(w>weight){weight=w;best=i;range=d;}}
   }
   if(best>=0)zvoice(things[best].breed,0,1-range/18);
   nextGrowl=best>=0?4+rf()*5:1;
 }
 if(infection>=0){infection-=dt;if(infection<=0)mode=LOST;}
 if(hp<=0)mode=LOST;
}
static unsigned mix(unsigned a,unsigned b,float t){
 int u=clampi(t*256,0,256),v=256-u;
 return (((((a>>16)&255)*v+((b>>16)&255)*u)>>8)<<16)|(((((a>>8)&255)*v+((b>>8)&255)*u)>>8)<<8)|(((a&255)*v+(b&255)*u)>>8);
}
static void rect(int x,int y,int w,int h,unsigned c){
 int a=clampi(x,0,W),b=clampi(x+w,0,W),end=clampi(y+h,0,H);
 for(int j=clampi(y,0,H);j<end;j++)for(int i=a;i<b;i++)screen[j][i]=c;
}
static void txt(int x,int y,const char*s,int scale,unsigned c){
 for(;*s;s++,x+=9*scale){unsigned n=(unsigned char)*s;
 for(int j=0;j<16;j++)for(int i=0;i<10;i++)if(fontpix[(n/16*16+j)*160+n%16*10+i])rect(x+i*scale,y+j*scale,scale,scale,c);}
}
static void poly4(int ax,int ay,int bx,int by,int cx,int cy,int dx,int dy,unsigned color){
 int xs[]={ax,bx,cx,dx},ys[]={ay,by,cy,dy};
 for(int y=clampi(fmin(fmin(ay,by),fmin(cy,dy)),0,H);y<clampi(fmax(fmax(ay,by),fmax(cy,dy)),0,H);y++){
 int a=W,b=-1;for(int k=0;k<4;k++){int n=(k+1)%4;if((ys[k]<=y&&ys[n]>y)||(ys[n]<=y&&ys[k]>y)){int x=xs[k]+(y-ys[k])*(xs[n]-xs[k])/(ys[n]-ys[k]);if(x<a)a=x;if(x>b)b=x;}}
 if(b>=a)rect(a,y,b-a+1,1,color);}
}
static void scene(void){
 float cs=cosf(ang),sn=sinf(ang),focal=345;
 horizon=H*.47;eye=.99+height+(ride>=0?.22:0)+.025*sinf(bob);
 int hz=horizon;
 for(int y=0;y<hz;y++)rect(0,y,W,1,mix(0x505586,0xffb282,(float)y/hz));
 for(int x=0;x<W;x++){
 float plane=(x-W/2)/focal,rayX=cs-sn*plane,rayY=sn+cs*plane;
 float angle=atan2f(rayY,rayX),u=(angle+PI)/(2*PI)*1536;
 float sun=remainderf(angle+.35,2*PI)*focal;
 if(fabsf(sun)<17){int s=sqrtf(289-sun*sun);rect(x,hz-32-s,1,2*s,0xffe39c);}
 int idx=(int)u/14,shape=(idx*73+11)%29+5;
 if(rayY>-.04||rayX<-.86){rect(x,hz-shape,1,shape,0x906f84);if(((int)u%5)==1)for(int j=hz-shape+4;j<hz;j+=7)rect(x,j,1,2,0xf4b384);}
 }
 for(int y=hz;y<H;y++){
 float dd=fminf(220,eye*focal/fmaxf(.5,y+.5-horizon)),sx=px+dd*(cs+sn*(W/2)/focal),sy=py+dd*(sn-cs*(W/2)/focal);
 float ix=-dd*sn/focal,iy=dd*cs/focal;int fog=dd>22;
 for(int x=0;x<W;x++,sx+=ix,sy+=iy){
 unsigned c;
 if(sy<3.7){int wave=(int)(sy*9+clockGame*1.5+(int)(sx*2)*.07)&7;c=sy>3.0?0x87c7b4:0x378c91;if(wave==1||wave==2)c=sy>3?0xf9dec0:0x6ab3ad;}
 else if(sy<8){c=(((int)(sx*3)^(int)(sy*7))&15)==0?0xd8aa83:0xe8c29a;}
 else if(sy<13||sy>=18){int row=(int)(sy*2);int pattern=((int)(sx*2)+(row&3))&7;c=pattern<2?0x596475:0xcbad9f;if((int)(sx*12)%12==0)c=mix(c,0x725e66,.14);}
 else {c=sy<13.13||sy>17.87?0xefc881:0x515462;if(fabsf(sy-15.55)<.06&&((int)sx%4)<2)c=0xe5b57e;}
 screen[y][x]=fog?mix(c,0xcd9e94,fminf(.68,(dd-22)/110)):c;}}
 for(int x=0;x<W;x++){
 float plane=(x-W/2)/focal,rx=cs-sn*plane,ry=sn+cs*plane;
 int mx=px,my=py,stepX=rx<0?-1:1,stepY=ry<0?-1:1,side=0,t=0;
 float ax=1/fmaxf(.00001,fabsf(rx)),ay=1/fmaxf(.00001,fabsf(ry)),tx=(rx<0?px-mx:mx+1-px)*ax,ty=(ry<0?py-my:my+1-py)*ay,d=1000;
 for(int j=0;j<NX+NY;j++){if(tx<ty){d=tx;tx+=ax;mx+=stepX;side=0;}else{d=ty;ty+=ay;my+=stepY;side=1;}
 if(mx<0||my<0||mx>=NX||my>=NY)break;if((t=tile(mx,my)))break;}
 depth[x]=t?d:1000;if(!t)continue;
 float wallH=t==1?2.2:4.5+t*.8,base=horizon+eye*focal/d;
 int top=clampi(base-wallH*focal/d,0,H),bot=clampi(base,0,H);
 float u=side?px+d*rx:py+d*ry;u-=floorf(u);
 for(int y=top;y<bot;y++){float z=(base-y)*d/focal;unsigned c;
 if(t==1){c=z>1.8?((int)(u*4)%2?0xf79253:0xffdb96):z>1.64?0x255158:z>.94?0x284751:z>.82?0xdf9359:0x29918a;if(z>.95&&z<1.64&&u<.08)c=0x8a6c5e;}
 else{c=t==2?0xc88981:t==3?0x93a99c:0xd5a66e;if(fmodf(z,1.18f)>.42&&u>.18&&u<.84)c=0x4e6877;if(fmodf(z,1.18f)<.11)c=0xe4bda2;}
 if(!side)c=mix(c,0x303648,.2);screen[y][x]=mix(c,0xc09290,fminf(.6,d/95));}}
 int order[CAP],n=0;float ds[CAP],ss[CAP];
 for(int i=0;i<CAP;i++){Thing*t=things+i;if(!t->on||i==ride)continue;float dx=t->x-px,dy=t->y-py;
 ds[i]=dx*cs+dy*sn;ss[i]=dy*cs-dx*sn;if(ds[i]<.14||fabsf(ss[i])>ds[i]+size[t->type])continue;
 int k=n++;while(k>0&&ds[order[k-1]]<ds[i]){order[k]=order[k-1];k--;}order[k]=i;}
 for(int j=0;j<n;j++){int i=order[j];Thing*t=things+i;float d=ds[i],high=size[t->type]*focal/d,wide=high*.8,base=horizon+eye*focal/d;
 float left=W/2+ss[i]*focal/d-wide/2,top=base-high;
 int frame=(int)(clockGame*5*pace[t->breed]+t->phase)&3;
 const unsigned *sp=t->type!=Z?icons[t->type]:t->breed?costumes[t->breed-1][frame]:zframes[frame];
 for(int x=clampi(left,0,W);x<clampi(left+wide+1,0,W);x++){if(d>depth[x])continue;int sx=clampi((x-left)*64/wide,0,63);
 for(int y=clampi(top,0,H);y<clampi(base,0,H);y++){unsigned c=sp[clampi((y-top)*80/high,0,79)*64+sx];if(c)screen[y][x]=c;}}}
}
#define INK 0x142a35
#define ICE 0xece8d2
#define MINT 0x86dfbd
#define GOLD 0xffbf64
static void draw(void){
 scene();char s[100];
 if(mode==PLAY||mode==PAUSE){
 if(ride>=0){poly4(130,360,211,305,228,303,199,360,INK);poly4(196,307,445,307,463,318,181,318,0x467979);if(things[ride].type==BUGGY)poly4(0,340,640,340,640,359,0,359,0xd36850);}
 else{int shift=flash>0?-(int)(flash*110):0;
 poly4(448,360,466,302+shift,500,284+shift,530,360,0xb17463);
 poly4(461,317+shift,431,278+shift,464,253+shift,511,295+shift,0x233c49);
 poly4(431,278+shift,416,254+shift,440,238+shift,465,252+shift,0x5e9390);
 poly4(420,255+shift,439,243+shift,450,245+shift,429,260+shift,MINT);
 if(flash>0&&!action)poly4(490,360,300,207,308,194,525,350,0xc38757);
 if(flash>.10&&action)poly4(423,251,402,232,414,233,403,210,GOLD);}
 rect(315,179,3,2,ICE);rect(323,179,3,2,ICE);rect(319,174,2,3,ICE);rect(319,183,2,3,ICE);
 rect(12,10,250,34,INK);rect(12,10,3,34,GOLD);
 snprintf(s,sizeof s,"%s  /  ANTENAS %d/%d",places[px<65?0:px<130?1:2],done,RELAY_COUNT);txt(22,19,s,1,ICE);
 int target=-1;float best=999;for(int i=0;i<CAP;i++)if(things[i].on&&things[i].type==(done==RELAY_COUNT?EXIT:RELAY)){
 float d=hypotf(things[i].x-px,things[i].y-py);if(d<best){best=d;target=i;}}
 if(target>=0){float a=remainderf(atan2f(things[target].y-py,things[target].x-px)-ang,2*PI);
 snprintf(s,sizeof s,"%s %dm %s",done==RELAY_COUNT?"CAIS":"ANTENA",(int)ceilf(best),fabsf(a)<.22?"EM FRENTE":a<0?"< ESQ":"DIR >");
 int b=strlen(s)*9+18;rect(W-b-12,10,b,31,INK);txt(W-b-3,17,s,1,GOLD);}
 rect(12,H-35,399,25,INK);snprintf(s,sizeof s,"VIDA %02d   SORO %d [Q]   PULSOS %d",clampi(hp,0,100),doses,shots);txt(21,H-31,s,1,MINT);
 if(infection>=0){snprintf(s,sizeof s,"MORDIDA   %02ds",(int)ceilf(infection));rect(12,49,138,25,0x8e3d48);txt(19,53,s,1,ICE);}
 if(noticeLeft>0){int w=9*strlen(notice)+12;rect((W-w)/2,80,w,22,INK);txt((W-w)/2+6,83,notice,1,ICE);}
 int i=nearest();const char *prompt=NULL;
 if(ride>=0)prompt="E  DESCER";
 else if(i>=0){int t=things[i].type;prompt=t==RELAY?"E  LIGAR ANTENA":t==EXIT?"E  CHAMAR JANGADA":ride>=0?"E  DESCER":t==BIKE?"E  PEGAR BICICLETA":"E  PEGAR BUGGY";}
 if(prompt){int w=strlen(prompt)*9+14;rect((W-w)/2,H-69,w,23,INK);txt((W-w)/2+7,H-66,prompt,1,GOLD);}
 if(hurt>.85){rect(0,0,W,4,0xec6256);rect(0,H-4,W,4,0xec6256);}
 }
 if(mode!=PLAY){int w=mode==TITLE?465:450;rect(22,21,w,318,INK);rect(22,21,5,318,0xf4a660);
 txt(45,40,"FORTALEZA   /   CEARÁ",1,MINT);
 if(mode==TITLE){txt(42,64,"MARÉ",4,ICE);txt(42,125,"MORTA",4,GOLD);
 txt(45,198,"Ligue seis antenas na Beira-Mar e alcance",1,ICE);txt(45,216,"a jangada no Mucuripe antes da horda.",1,ICE);
 txt(45,249,"WASD andar   Mouse mirar   Espaço pular",1,MINT);
 txt(45,267,"Clique pulso   F remo   Q soro   E usar",1,MINT);
 txt(45,301,"[ ENTER ]   ENTRAR NO CALÇADÃO",1,GOLD);}
 else {txt(45,81,mode==WIN?"RESGATE!":mode==LOST?"FIM DE LINHA":"PAUSA",3,GOLD);
 if(mode==PAUSE){txt(45,155,"Setas também movem e giram a câmera.",1,ICE);txt(45,178,"Shift corre. Ctrl dispara. M alterna som.",1,ICE);}
 else{txt(45,153,mode==WIN?"A jangada deixou o cais. Você escapou!":"O rádio perdeu seu sinal na Beira-Mar.",1,ICE);snprintf(s,sizeof s,"%d antenas  /  %d zumbis  /  %ds",done,kills,(int)clockGame);txt(45,186,s,1,MINT);}
 txt(45,263,mode==PAUSE?"[ ENTER ]   CONTINUAR":"[ ENTER ]   NOVA PARTIDA",1,GOLD);txt(45,291,"[ ESC ]     SAIR",1,ICE);}}
}
static void test(void){
 uint8_t keys[512]={0};srand(123);init();mode=PLAY;
 flow();
 for(int y=0;y<NY;y++)for(int x=0;x<NX;x++)if(walk(x,y))assert(dist[y][x]>=0);
 for(int i=0;i<CAP;i++)things[i].on=0;
 const float startX=px,startY=py;
 const int letters[]={KEY_W,KEY_S,KEY_A,KEY_D};
 const int xs[]={1,-1,0,0},ys[]={0,0,-1,1};
 for(int heading=0;heading<4;heading++)for(int j=0;j<4;j++){
   ang=heading*PI/2;px=startX;py=startY;keys[letters[j]]=1;
   for(int frame=0;frame<30;frame++)tick(1.f/60,keys);
   keys[letters[j]]=0;
   assert(fabsf(px-startX-1.6f*(xs[j]*cosf(ang)-ys[j]*sinf(ang)))<.01);
   assert(fabsf(py-startY-1.6f*(xs[j]*sinf(ang)+ys[j]*cosf(ang)))<.01);
 }
 init();mode=PLAY;for(int i=0;i<CAP;i++)things[i].on=0;
 px=8;py=14.5;int i=add(Z,13,14.5);
 for(int n=0;n<720&&infection<0;n++)tick(1.f/60,keys);
 assert(infection>0&&hp<100);cure();assert(doses==0&&infection<0);
 things[i].on=0;px=5;py=10;ang=0;i=add(Z,px+1.2,py);attack(1);assert(things[i].hp==1&&shots==17);cool=0;attack(0);assert(!things[i].on);
 px=8;py=14.5;i=add(Z,13,14.5);cool=0;attack(1);assert(things[i].hp==2);things[i].on=0;
 jump();tick(.03,keys);assert(height>0);
 for(int j=0;j<4;j++){chaos(j);assert(event==j);}
 init();mode=PLAY;px=21;py=10;interact();assert(ride>=0&&things[ride].type==BIKE);interact();assert(ride<0);
 for(int vehicle=0;vehicle<2;vehicle++){
   init();mode=PLAY;px=vehicle?40:21;py=vehicle?20:10;interact();assert(ride>=0);
   px=28;py=10;infection=12;hp=65;cure();
   assert(infection==12&&hp==65&&doses==1);
   interact();assert(ride<0&&done==0);interact();assert(done==1);
   cure();assert(infection<0&&doses==0&&hp==100);
 }
 init();mode=PLAY;
 for(int i=0;i<CAP;i++)if(things[i].type==Z)things[i].on=0;
 add(Z,px+.1,py);tick(.01,keys);assert(infection>19.9&&infection<=20);
 for(int i=0;i<CAP;i++)if(things[i].type==Z)things[i].on=0;
 spawnTimer=eventTimer=100;for(int i=0;i<398;i++)tick(.05,keys);
 assert(mode==PLAY);for(int i=0;i<3;i++)tick(.05,keys);assert(mode==LOST);
 init();mode=PLAY;flow();
 for(int i=0;i<CAP;i++)if(things[i].on)assert(dist[(int)things[i].y][(int)things[i].x]>=0);
 for(int j=0;j<CAP;j++)if(things[j].on&&things[j].type==RELAY){px=things[j].x;py=things[j].y;interact();}
 assert(done==RELAY_COUNT);px=186;py=6;interact();assert(mode==WIN);init();mode=PLAY;infection=.01;tick(.02,keys);assert(mode==LOST);
 for(int seed=0;seed<30;seed++){
   srand(seed);init();
   for(int station=17;station<=187;station+=34){
     px=station;py=10;
     for(int cycle=0;cycle<5;cycle++)reinforce();
     assert(local_zombies(25)>=8+station/32);
     assert(local_zombies(999)<=24);
   }
 }
 puts("OK: rotas, mordida, cura, combate, cobertura, pulo, eventos, veiculos e finais.");
}
static int game_key(int scan,int symbol){
 switch(symbol){
 case 'a':return KEY_A;case 'd':return KEY_D;
 case 's':return KEY_S;case 'w':return KEY_W;
 default:return scan;
 }
}
static void send_test_key(int down,int scan,int symbol){
 Event ev={0};ev.type=down?0x300:0x301;ev.raw[12]=down;
 memcpy(ev.raw+16,&scan,4);memcpy(ev.raw+20,&symbol,4);
 assert(SDL_PushEvent(&ev)==1);
}
int main(int argc,char**argv){
 int musicTest=argc>1&&!strcmp(argv[1],"--music-test");
 int pausedAt=-1;
 int inputTest=argc>1&&!strcmp(argv[1],"--input-test");
 practice=argc>1&&!strcmp(argv[1],"--teste-movimento");
 xinput=argc>1&&(!strcmp(argv[1],"--x11")||(practice&&argc>2&&!strcmp(argv[2],"--x11")));
 if(xinput)SDL_setenv("SDL_VIDEODRIVER","x11",1);
 int smoke=argc>1&&!strcmp(argv[1],"--smoke-test");
 if(argc>1&&!strcmp(argv[1],"--self-test")){test();return 0;}
 SDL_setenv("SDL_VIDEO_WAYLAND_WMCLASS","mare-morta",0);
 SDL_setenv("SDL_VIDEO_X11_WMCLASS","mare-morta",0);
 if(SDL_Init(0x20)){fprintf(stderr,"SDL: %s\n",SDL_GetError());return 1;}
 SDL_Window*win=SDL_CreateWindow("Mare Morta 1.6 | calielfpinheiro12-sketch",0x2fff0000,0x2fff0000,960,540,0x24);
 if(win){
   SDL_Surface *icon=SDL_CreateRGBSurfaceFrom(app_icon,96,96,32,96*4,0xff0000,0xff00,0xff,0xff000000);
   if(icon){SDL_SetWindowIcon(win,icon);SDL_FreeSurface(icon);}
 }
 SDL_Renderer*r=win?SDL_CreateRenderer(win,-1,6):NULL;if(win&&!r)r=SDL_CreateRenderer(win,-1,1);
 SDL_Texture*texture=r?SDL_CreateTexture(r,0x16362004,1,W,H):NULL;
 if(!texture){fprintf(stderr,"Video: %s\n",SDL_GetError());SDL_Quit();return 1;}
 SDL_RenderSetLogicalSize(r,W,H);
 extern int SDL_InitSubSystem(uint32_t);
 if(!SDL_InitSubSystem(0x10)){AudioSpec spec={0};spec.freq=22050;spec.format=0x8010;spec.channels=1;spec.samples=512;compose();spec.callback=mix_audio;
 audioDev=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);if(audioDev)SDL_PauseAudioDevice(audioDev,0);}
 costumes_init();srand((unsigned)time(NULL));init();mode=TITLE;
 if(xinput&&!open_xkeys()){fprintf(stderr,"Entrada X11 indisponivel nesta sessao.\n");SDL_Quit();return 2;}
 if(practice){
   mode=PLAY;panel=1;px=90;py=19;noticeLeft=0;
   for(int i=0;i<CAP;i++)if(things[i].type==Z)things[i].on=0;
 }
 uint8_t bindings[512]={0},held[512]={0};
 const int sampleKeys[]={KEY_A,KEY_D,KEY_S,KEY_W};
 const char sampleLetters[]="adsw";
 float testX=0,testY=0;
 uint32_t last=SDL_GetTicks();int run=1,frames=0,mouseMode=-1;
 while(run){uint32_t start=SDL_GetTicks();float dt=fminf(.05,(start-last)/1000.f);last=start;
 if(inputTest){
   dt=1.f/60;
   if(frames==0)send_test_key(1,40,13);
   if(frames>0){
     int step=(frames-1)%90,which=(frames-1)/90;
     int scan=which==2?100:sampleKeys[which];
     if(step==0){testX=px;testY=py;send_test_key(1,scan,sampleLetters[which]);}
     if(step==60)send_test_key(0,scan,sampleLetters[which]);
   }
 }
 if(musicTest){
   if(frames==0||frames==26)send_test_key(1,40,13);
   if(frames==10)send_test_key(1,41,27);
 }
 uint8_t tapped[512]={0};
 Event ev;while(SDL_PollEvent(&ev)){
 if(ev.type==0x100)run=0;
 if(ev.type==0x200&&ev.raw[12]==13&&mode==PLAY)mode=PAUSE;
 if(ev.type!=0x300&&ev.type!=0x301)continue;
 int key,symbol;memcpy(&key,ev.raw+16,4);memcpy(&symbol,ev.raw+20,4);
 if(key<=0||key>=512)continue;
 if(ev.type==0x301){
   if(bindings[key]){held[bindings[key]]--;bindings[key]=0;}
   continue;
 }
 if(ev.raw[13])continue;
 int control=game_key(key,symbol);
 if(mode==PLAY&&control>0&&control<256&&!bindings[key]){
   bindings[key]=control;held[control]++;tapped[control]=1;
 }
 {
 if(key==60){panel=!panel;}
 else if(key==41){if(mode==PLAY&&!practice)mode=PAUSE;else run=0;}
 else if(key==40&&mode!=PLAY){if(mode!=PAUSE)init();mode=PLAY;}
 else if(key==16){audioOn=!audioOn;msg(audioOn?"Som ligado":"Som desligado");}
 else if(mode==PLAY){if(key==8)interact();if(key==20)cure();if(key==44)jump();if(key==9)attack(0);}}
 }
 int active=mode==PLAY;if(mouseMode!=active){SDL_SetRelativeMouseMode(active);SDL_GetRelativeMouseState(NULL,NULL);mouseMode=active;}
 if(!active){memset(bindings,0,sizeof bindings);memset(held,0,sizeof held);}
 for(int i=0;i<512;i++)tapped[i]|=held[i];
 if(active&&SDL_GetKeyboardFocus()==win){
   if(xinput)physical_move_keys(tapped);
   else{
     int count=0;const uint8_t *physical=SDL_GetKeyboardState(&count);
     for(int i=0;i<4;i++){
       int scan=SDL_GetScancodeFromKey("wasd"[i]);
       if(scan>0&&scan<count&&physical[scan])tapped[move_codes[i]]=1;
     }
   }
 }
 const uint8_t*k=tapped;int dx=0;uint32_t buttons=SDL_GetRelativeMouseState(&dx,NULL);
 if(active){ang+=dx*.003;if((buttons&1)||k[224])attack(1);if(buttons&4)attack(0);tick(dt,k);}
 audio_state();
 draw();
 if(panel&&active){char row[96];
   rect(12,105,428,62,INK);
   snprintf(row,sizeof row,"1.6  %s   TECLAS [%s]",xinput?"X11 DIRETO":"SDL",keyDisplay);txt(18,108,row,1,MINT);
   snprintf(row,sizeof row,"%.2f m/s   %.2f m percorridos",stepSpeed,totalTravel);txt(18,127,row,1,ICE);
   txt(18,146,requested?(stepSpeed<.01?"Bloqueado":"Em movimento"):"Sem comando de movimento",1,GOLD);
 }
 SDL_UpdateTexture(texture,NULL,screen,W*4);SDL_RenderClear(r);SDL_RenderCopy(r,texture,NULL,NULL);SDL_RenderPresent(r);
 if(inputTest){
   if(frames>0){
     int which=(frames-1)/90,step=(frames-1)%90;
     float travel=3.2f*(step>=59?60:step+1)/60;
     const int dx[]={0,0,-1,1},dy[]={-1,1,0,0};
     assert(mode==PLAY&&fabsf(px-testX-travel*dx[which])<.003f);
     assert(fabsf(py-testY-travel*dy[which])<.003f);
   }
   if(++frames==361){puts("WASD: 60 held frames and 30 released frames per key passed.");run=0;}
 }
 if(musicTest){
   assert(audioDev);SDL_LockAudioDevice(audioDev);
   if(frames==10){assert(mode==PAUSE&&cursor>0);pausedAt=cursor;}
   if(frames>10&&frames<26)assert(!playing&&cursor==pausedAt);
   if(frames==34)assert(mode==PLAY&&cursor>pausedAt);
   SDL_UnlockAudioDevice(audioDev);
   if(++frames==35){puts("OK: Enter, trilha, Esc, pausa e retomada.");run=0;}
 }
 if(smoke){frames++;if(frames==1)mode=PLAY;if(frames>=4)run=0;}
 uint32_t elapsed=SDL_GetTicks()-start;if(elapsed<16)SDL_Delay(16-elapsed);}
 if(xd)close_display(xd);if(xlib)dlclose(xlib);SDL_Quit();return 0;
}
