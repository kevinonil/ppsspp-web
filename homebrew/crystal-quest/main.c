#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("Crystal Quest", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define SCREEN_W 480
#define SCREEN_H 272
#define PI 3.14159265358979323846f
#define CRYSTAL_COUNT 10

static unsigned int __attribute__((aligned(16))) list[262144];
static unsigned int __attribute__((aligned(16))) frameA[512 * 272];
static unsigned int __attribute__((aligned(16))) frameB[512 * 272];
static unsigned short __attribute__((aligned(16))) depth[512 * 272];

typedef struct { unsigned int color; float x, y, z; } Vertex;
static const Vertex cube[] = {
 {0xff536f91,-.5f,-.5f,.5f},{0xff536f91,.5f,-.5f,.5f},{0xff536f91,.5f,.5f,.5f},
 {0xff536f91,-.5f,-.5f,.5f},{0xff536f91,.5f,.5f,.5f},{0xff536f91,-.5f,.5f,.5f},
 {0xff354b68,.5f,-.5f,-.5f},{0xff354b68,-.5f,-.5f,-.5f},{0xff354b68,-.5f,.5f,-.5f},
 {0xff354b68,.5f,-.5f,-.5f},{0xff354b68,-.5f,.5f,-.5f},{0xff354b68,.5f,.5f,-.5f},
 {0xff7294a8,-.5f,.5f,.5f},{0xff7294a8,.5f,.5f,.5f},{0xff7294a8,.5f,.5f,-.5f},
 {0xff7294a8,-.5f,.5f,.5f},{0xff7294a8,.5f,.5f,-.5f},{0xff7294a8,-.5f,.5f,-.5f},
 {0xff29384e,-.5f,-.5f,-.5f},{0xff29384e,.5f,-.5f,-.5f},{0xff29384e,.5f,-.5f,.5f},
 {0xff29384e,-.5f,-.5f,-.5f},{0xff29384e,.5f,-.5f,.5f},{0xff29384e,-.5f,-.5f,.5f},
 {0xff587c72,.5f,-.5f,.5f},{0xff587c72,.5f,-.5f,-.5f},{0xff587c72,.5f,.5f,-.5f},
 {0xff587c72,.5f,-.5f,.5f},{0xff587c72,.5f,.5f,-.5f},{0xff587c72,.5f,.5f,.5f},
 {0xff8ba88a,-.5f,-.5f,-.5f},{0xff8ba88a,-.5f,-.5f,.5f},{0xff8ba88a,-.5f,.5f,.5f},
 {0xff8ba88a,-.5f,-.5f,-.5f},{0xff8ba88a,-.5f,.5f,.5f},{0xff8ba88a,-.5f,.5f,-.5f}
};
static const Vertex crystal[] = {
 {0xff5fffff,0,.7f,0},{0xff5fffff,-.35f,0,.35f},{0xff5fffff,.35f,0,.35f},
 {0xff3adfff,0,.7f,0},{0xff3adfff,.35f,0,.35f},{0xff3adfff,.35f,0,-.35f},
 {0xff8affff,0,.7f,0},{0xff8affff,.35f,0,-.35f},{0xff8affff,-.35f,0,-.35f},
 {0xff55d8ff,0,.7f,0},{0xff55d8ff,-.35f,0,-.35f},{0xff55d8ff,-.35f,0,.35f},
 {0xff2696c9,0,-.7f,0},{0xff2696c9,.35f,0,.35f},{0xff2696c9,-.35f,0,.35f},
 {0xff2696c9,0,-.7f,0},{0xff2696c9,.35f,0,-.35f},{0xff2696c9,.35f,0,.35f},
 {0xff2696c9,0,-.7f,0},{0xff2696c9,-.35f,0,-.35f},{0xff2696c9,.35f,0,-.35f},
 {0xff2696c9,0,-.7f,0},{0xff2696c9,-.35f,0,.35f},{0xff2696c9,-.35f,0,-.35f}
};

typedef struct { float x,z; int found; } Crystal;
static Crystal crystals[CRYSTAL_COUNT] = {
 {-5,-7,0},{-1,-10,0},{4,-8,0},{7,-3,0},{-7,-1,0},
 {-3,3,0},{3,4,0},{8,5,0},{-8,7,0},{0,9,0}
};
static float px=0, pz=0, yaw=0, jump=0, jumpV=0, anim=0;
static int foundCount=0, gameState=0, paused=0;
static int oldButtons=0;

static void drawMesh(const Vertex *v, int count) {
 sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, count, 0, v);
}
static void box(float x,float y,float z,float sx,float sy,float sz,unsigned int tint) {
 (void)tint;
 sceGumPushMatrix();
 ScePspFVector3 p={x,y,z}, s={sx,sy,sz};
 sceGumTranslate(&p); sceGumScale(&s);
 drawMesh(cube,36);
 sceGumPopMatrix();
}
static void tree(float x,float z,float size) {
 box(x,.65f*size,z,.22f*size,1.3f*size,.22f*size,0);
 box(x,1.65f*size,z,.95f*size,1.15f*size,.95f*size,0);
 box(x,2.25f*size,z,.68f*size,.9f*size,.68f*size,0);
}
static void drawCrystal(float x,float z,float t) {
 sceGumPushMatrix();
 ScePspFVector3 p={x,1.05f+sinf(t*2.0f)*.13f,z};
 sceGumTranslate(&p);
 ScePspFVector3 r={0,t*1.25f,0}; sceGumRotateXYZ(&r);
 ScePspFVector3 s={.72f,.72f,.72f}; sceGumScale(&s);
 drawMesh(crystal,24);
 sceGumPopMatrix();
}
static void drawPlayer(void) {
 sceGumPushMatrix();
 ScePspFVector3 p={px,.55f+jump,pz}; sceGumTranslate(&p);
 ScePspFVector3 r={0,yaw,0}; sceGumRotateXYZ(&r);
 box(0,.15f,0,.55f,.82f,.34f,0);
 box(0,.78f,0,.38f,.38f,.38f,0);
 box(-.36f,.18f,0,.16f,.58f,.18f,0);
 box(.36f,.18f,0,.16f,.58f,.18f,0);
 box(-.16f,-.48f,0,.18f,.48f,.2f,0);
 box(.16f,-.48f,0,.18f,.48f,.2f,0);
 sceGumPopMatrix();
}
static void drawWorld(float time) {
 sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity();
 ScePspFVector3 eye={px+ sinf(yaw)*7.0f,4.0f+jump,pz+cosf(yaw)*7.0f};
 ScePspFVector3 target={px,1.0f+jump,pz-1.0f};
 ScePspFVector3 up={0,1,0};
 sceGumLookAt(&eye,&target,&up);
 sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
 box(0,-.35f,0,24,.55f,28,0);
 /* stepping stones and low ruins */
 box(-8,.1f,-5,2,.8f,2,0); box(8,.1f,2,2,.8f,2,0);
 box(0,.05f,11,4,.45f,2,0);
 tree(-9,-9,1.1f); tree(-7,-6,.8f); tree(9,-9,1.1f); tree(7,-6,.8f);
 tree(-10,2,.9f); tree(10,8,1.0f); tree(-7,10,1.0f); tree(6,11,.85f);
 tree(-3,-12,.75f); tree(4,-13,.8f); tree(12,0,.8f); tree(-12,7,.8f);
 for(int i=0;i<CRYSTAL_COUNT;i++) if(!crystals[i].found) drawCrystal(crystals[i].x,crystals[i].z,time+i*.4f);
 drawPlayer();
}
static void begin3d(void) {
 sceGuStart(GU_DIRECT,list);
 sceGuDrawBuffer(GU_PSM_8888,frameA,512);
 sceGuDispBuffer(SCREEN_W,SCREEN_H,frameB,512);
 sceGuDepthBuffer(depth,512);
 sceGuOffset(2048-SCREEN_W/2,2048-SCREEN_H/2);
 sceGuViewport(2048,2048,SCREEN_W,SCREEN_H);
 sceGuDepthRange(65535,0);
 sceGuScissor(0,0,SCREEN_W,SCREEN_H);
 sceGuEnable(GU_SCISSOR_TEST); sceGuEnable(GU_DEPTH_TEST);
 sceGuDepthFunc(GU_GEQUAL); sceGuFrontFace(GU_CW);
 sceGuShadeModel(GU_SMOOTH); sceGuEnable(GU_CULL_FACE);
 sceGuEnable(GU_CLIP_PLANES);
 sceGuClearColor(0xffc7a77b); sceGuClearDepth(0);
 sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);
 sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
 sceGumPerspective(52.0f,16.0f/9.0f,0.5f,100.0f);
 sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity();
 sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
}
static void end3d(void) { sceGuFinish(); sceGuSync(0,0); sceDisplayWaitVblankStart(); sceGuSwapBuffers(); }
static void resetGame(void) {
 px=0; pz=0; yaw=0; jump=0; jumpV=0; foundCount=0; paused=0;
 for(int i=0;i<CRYSTAL_COUNT;i++) crystals[i].found=0;
}
static void updateGame(float dt) {
 SceCtrlData pad; sceCtrlReadBufferPositive(&pad,1);
 int pressed=pad.Buttons & ~oldButtons; oldButtons=pad.Buttons;
 if(pressed & PSP_CTRL_START) paused=!paused;
 if(pressed & PSP_CTRL_SELECT) { gameState=0; paused=0; return; }
 if(paused) return;
 float ax=(pad.Lx-128)/128.0f, az=(pad.Ly-128)/128.0f;
 float mag=sqrtf(ax*ax+az*az);
 if(mag>.16f) {
   if(mag>1) { ax/=mag; az/=mag; }
   float speed=4.0f*dt;
   px += ax*speed; pz += az*speed;
   yaw=atan2f(ax,-az);
   anim+=dt*10.0f;
 }
 if(pressed & PSP_CTRL_CROSS && jump<.02f) jumpV=5.0f;
 jump += jumpV*dt; jumpV-=12.0f*dt;
 if(jump<0){jump=0;jumpV=0;}
 if(px < -10.5f) px=-10.5f; if(px>10.5f) px=10.5f;
 if(pz < -13.0f) pz=-13.0f; if(pz>12.0f) pz=12.0f;
 for(int i=0;i<CRYSTAL_COUNT;i++) if(!crystals[i].found) {
   float dx=px-crystals[i].x, dz=pz-crystals[i].z;
   if(dx*dx+dz*dz<1.35f) { crystals[i].found=1; foundCount++; }
 }
 if(foundCount==CRYSTAL_COUNT) gameState=2;
}
int main(void) {
 sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
 sceGuInit();
 sceGuStart(GU_DIRECT,list); sceGuDrawBuffer(GU_PSM_8888,frameA,512);
 sceGuDispBuffer(SCREEN_W,SCREEN_H,frameB,512); sceGuDepthBuffer(depth,512);
 sceGuOffset(2048-SCREEN_W/2,2048-SCREEN_H/2); sceGuViewport(2048,2048,SCREEN_W,SCREEN_H);
 sceGuEnable(GU_SCISSOR_TEST); sceGuScissor(0,0,SCREEN_W,SCREEN_H);
 sceGuFinish(); sceGuSync(0,0); sceDisplayWaitVblankStart(); sceGuDisplay(GU_TRUE);
 pspDebugScreenInit();
 pspDebugScreenSetTextColor(0xffffffff);
 unsigned int last=sceKernelGetSystemTimeLow();
 while(1) {
   unsigned int now=sceKernelGetSystemTimeLow();
   float dt=(now-last)/1000000.0f; last=now; if(dt>.05f)dt=.05f;
   SceCtrlData pad; sceCtrlReadBufferPositive(&pad,1);
   int pressed=pad.Buttons & ~oldButtons;
   if(gameState==0) {
     if(pressed & PSP_CTRL_START) { resetGame(); gameState=1; }
   } else if(gameState==1) updateGame(dt);
   else if(gameState==2 && (pressed & (PSP_CTRL_START|PSP_CTRL_CROSS))) { resetGame(); gameState=1; }
   oldButtons=pad.Buttons;
   begin3d(); drawWorld(now/1000000.0f); end3d();
   pspDebugScreenSetXY(1,1);
   if(gameState==0) {
     pspDebugScreenPrintf("                 CRYSTAL QUEST\n\n");
     pspDebugScreenPrintf("       A tiny PSP island adventure\n\n");
     pspDebugScreenPrintf("       Collect all 10 glowing crystals.\n\n");
     pspDebugScreenPrintf("       ANALOG STICK  - Move\n");
     pspDebugScreenPrintf("       X             - Jump\n");
     pspDebugScreenPrintf("       START         - Begin adventure\n");
   } else if(gameState==1) {
     pspDebugScreenPrintf("  CRYSTALS: %02d / %02d       START: Pause   SELECT: Menu",foundCount,CRYSTAL_COUNT);
     if(paused) { pspDebugScreenSetXY(17,12); pspDebugScreenPrintf("PAUSED\n\n START to continue"); }
   } else {
     pspDebugScreenSetXY(15,9); pspDebugScreenPrintf("ISLAND RESTORED!\n\n");
     pspDebugScreenPrintf("You found every crystal.\n\n");
     pspDebugScreenPrintf("Press X or START to play again.");
   }
   sceDisplayWaitVblankStart();
 }
 sceGuTerm();
 sceKernelExitGame();
 return 0;
}
