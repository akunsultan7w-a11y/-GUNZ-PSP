#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspctrl.h>
#include <math.h>
#include "texture_data.h"

PSP_MODULE_INFO("GunZPSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(2048);

#define W 480
#define H 272

static unsigned int __attribute__((aligned(16))) list[262144];
static float playerX = 0.0f, playerZ = 24.0f, yaw = 0.0f, camYaw = 0.0f;

typedef struct { float u,v; unsigned int color; float x,y,z; } Vertex;

static void setupTexture(const unsigned short *data) {
    sceGuTexMode(GU_PSM_5650,0,0,0);
    sceGuTexImage(0,32,32,32,data);
    sceGuTexFilter(GU_LINEAR,GU_LINEAR);
    sceGuTexWrap(GU_REPEAT,GU_REPEAT);
    sceGuTexFunc(GU_TFX_MODULATE,GU_TCC_RGB);
    sceGuEnable(GU_TEXTURE_2D);
}

static void quad(const unsigned short *tex,
 float x0,float y0,float z0,float x1,float y1,float z1,
 float x2,float y2,float z2,float x3,float y3,float z3,
 float ru,float rv) {
    Vertex *v=(Vertex*)sceGuGetMemory(4*sizeof(Vertex));
    const float uv[8]={0,0,ru,0,0,rv,ru,rv};
    const float p[12]={x0,y0,z0,x1,y1,z1,x2,y2,z2,x3,y3,z3};
    int i;
    for(i=0;i<4;i++){
        v[i].u=uv[i*2]; v[i].v=uv[i*2+1]; v[i].color=0xFFFFFFFF;
        v[i].x=p[i*3]; v[i].y=p[i*3+1]; v[i].z=p[i*3+2];
    }
    setupTexture(tex);
    sceGuDrawArray(GU_TRIANGLE_STRIP,
      GU_TEXTURE_32BITF|GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D,
      4,0,v);
}

static void solidQuad(unsigned int color,
 float x0,float y0,float z0,float x1,float y1,float z1,
 float x2,float y2,float z2,float x3,float y3,float z3) {
    sceGuDisable(GU_TEXTURE_2D);
    Vertex *v=(Vertex*)sceGuGetMemory(4*sizeof(Vertex));
    const float p[12]={x0,y0,z0,x1,y1,z1,x2,y2,z2,x3,y3,z3};
    int i;
    for(i=0;i<4;i++){
        v[i].u=v[i].v=0; v[i].color=color;
        v[i].x=p[i*3]; v[i].y=p[i*3+1]; v[i].z=p[i*3+2];
    }
    sceGuDrawArray(GU_TRIANGLE_STRIP,
      GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D,4,0,v);
}

static void box(float x,float z,float w,float d,float h,
 const unsigned short *wall) {
    float x1=x+w,z1=z+d;
    quad(wall,x,0,z1,x1,0,z1,x,h,z1,x1,h,z1,w/3.0f,h/2.0f);
    quad(wall,x1,0,z,x,0,z,x1,h,z,x,h,z,w/3.0f,h/2.0f);
    quad(wall,x1,0,z1,x1,0,z,x1,h,z1,x1,h,z,d/3.0f,h/2.0f);
    quad(wall,x,0,z,x,0,z1,x,h,z,x,h,z1,d/3.0f,h/2.0f);
    solidQuad(0xFF777777,x,h,z,x1,h,z,x,h,z1,x1,h,z1);
}

/* Repeated windows and facade details on the front face (positive Z). */
static void frontFacade(float x,float z,float w,float h,int floors,int columns) {
    float gapX=0.42f, gapY=0.42f;
    float usableW=w-1.0f;
    float usableH=h-1.1f;
    float winW=(usableW-(columns-1)*gapX)/columns;
    float floorH=usableH/floors;
    int r,c;
    for(r=0;r<floors;r++) {
        float y0=0.55f+r*floorH;
        for(c=0;c<columns;c++) {
            float wx=x+0.5f+c*(winW+gapX);
            float wy=y0+0.18f;
            float ww=winW;
            float wh=floorH-0.42f;
            quad(tex_glass,wx,wy,z+0.035f,wx+ww,wy,z+0.035f,
                 wx,wy+wh,z+0.035f,wx+ww,wy+wh,z+0.035f,1,1);
            /* Window sill */
            solidQuad(0xFFB0B0A8,wx-0.05f,wy-0.07f,z+0.07f,
                wx+ww+0.05f,wy-0.07f,z+0.07f,
                wx-0.05f,wy-0.01f,z+0.07f,
                wx+ww+0.05f,wy-0.01f,z+0.07f);
        }
        /* Horizontal floor divider */
        solidQuad(0xFF777777,x,0.38f+(r+1)*floorH,z+0.06f,
            x+w,0.38f+(r+1)*floorH,z+0.06f,
            x,0.48f+(r+1)*floorH,z+0.06f,
            x+w,0.48f+(r+1)*floorH,z+0.06f);
    }
    /* Ground-floor entrance */
    solidQuad(0xFF343A40,x+w*0.43f,0.0f,z+0.09f,
        x+w*0.57f,0.0f,z+0.09f,
        x+w*0.43f,1.55f,z+0.09f,
        x+w*0.57f,1.55f,z+0.09f);
    solidQuad(0xFFB9B5A8,x+w*0.405f,1.55f,z+0.11f,
        x+w*0.595f,1.55f,z+0.11f,
        x+w*0.405f,1.68f,z+0.11f,
        x+w*0.595f,1.68f,z+0.11f);
}

/* Short parapet walls sit only above the roofline. */
static void roofDetails(float x,float z,float w,float d,float h) {
    float y0=h, y1=h+0.28f;
    unsigned int c=0xFF8C8C86;
    solidQuad(c,x,y0,z,x+w,y0,z,x,y1,z,x+w,y1,z);
    solidQuad(c,x+w,y0,z+d,x,y0,z+d,x+w,y1,z+d,x,y1,z+d);
    solidQuad(c,x+w,y0,z,x+w,y0,z+d,x+w,y1,z,x+w,y1,z+d);
    solidQuad(c,x,y0,z+d,x,y0,z,x,y1,z+d,x,y1,z);
}

/* Complete city building: textured shell, windows, entrance and roof edge. */
static void building(float x,float z,float w,float d,float h,
 const unsigned short *wall,int floors,int columns) {
    box(x,z,w,d,h,wall);
    frontFacade(x,z+d,w,h,floors,columns);
    roofDetails(x,z,w,d,h);
}

static void roadMarkings(void) {
    /* Main crossing lane lines */
    solidQuad(0xFFE4D7A0,-70,0.055f,-5.5f,70,0.055f,-5.5f,
        -70,0.055f,-5.15f,70,0.055f,-5.15f);
    solidQuad(0xFFE4D7A0,-70,0.055f,5.15f,70,0.055f,5.15f,
        -70,0.055f,5.5f,70,0.055f,5.5f);
    solidQuad(0xFFE4D7A0,-5.5f,0.06f,-70,-5.15f,0.06f,-70,
        -5.5f,0.06f,70,-5.15f,0.06f,70);
    solidQuad(0xFFE4D7A0,5.15f,0.06f,-70,5.5f,0.06f,-70,
        5.15f,0.06f,70,5.5f,0.06f,70);
}

static void ground(void) {
    quad(tex_asphalt,-70,0,-70,70,0,-70,-70,0,70,70,0,70,35,35);
    /* Sidewalk strips around building blocks */
    solidQuad(0xFF888780,-70,0.025f,-70,70,0.025f,-70,
        -70,0.025f,-66,70,0.025f,-66);
    solidQuad(0xFF888780,-70,0.025f,66,70,0.025f,66,
        -70,0.025f,70,70,0.025f,70);
    solidQuad(0xFF888780,-70,0.025f,-70,-66,0.025f,-70,
        -70,0.025f,70,-66,0.025f,70);
    solidQuad(0xFF888780,66,0.025f,-70,70,0.025f,-70,
        66,0.025f,70,70,0.025f,70);
    roadMarkings();
}

static void city(void) {
    ground();

    /* Central avenue: low-rise commercial buildings */
    building(-29,-29,17,17,12,tex_concrete,3,4);
    building(12,-30,16,18,17,tex_brick,4,4);
    building(-30,12,18,16,10,tex_brick,2,4);
    building(12,12,18,17,14,tex_concrete,3,4);

    /* Taller perimeter skyline */
    building(-53,-15,13,20,22,tex_concrete,5,3);
    building(40,-17,14,22,18,tex_brick,4,3);
    building(-15,40,19,13,16,tex_brick,3,4);
    building(18,40,18,13,23,tex_concrete,5,4);
    building(-53,20,13,15,11,tex_brick,2,3);
    building(40,20,13,15,16,tex_concrete,3,3);

    /* Extra street-corner structures for a fuller urban arena */
    building(-53,-48,13,12,14,tex_brick,3,3);
    building(40,-49,13,12,12,tex_concrete,2,3);
    building(-52,43,12,12,18,tex_concrete,4,3);
    building(41,43,12,12,13,tex_brick,3,3);
}

static void playerPlaceholder(void) {
    sceGuDisable(GU_TEXTURE_2D);
    Vertex *v=(Vertex*)sceGuGetMemory(4*sizeof(Vertex));
    float p[12]={playerX-.45f,0,playerZ,playerX+.45f,0,playerZ,
      playerX-.45f,1.8f,playerZ,playerX+.45f,1.8f,playerZ};
    int i;
    for(i=0;i<4;i++){v[i].u=v[i].v=0;v[i].color=0xFF222222;
      v[i].x=p[i*3];v[i].y=p[i*3+1];v[i].z=p[i*3+2];}
    sceGuDrawArray(GU_TRIANGLE_STRIP,GU_COLOR_8888|GU_VERTEX_32BITF|
      GU_TRANSFORM_3D,4,0,v);
}

static void update(void) {
    SceCtrlData pad; sceCtrlReadBufferPositive(&pad,1);
    float sx=0,sy=0;
    if(pad.Lx<115)sx=(115-pad.Lx)/115.0f;
    if(pad.Lx>140)sx=-(pad.Lx-140)/115.0f;
    if(pad.Ly<115)sy=(115-pad.Ly)/115.0f;
    if(pad.Ly>140)sy=-(pad.Ly-140)/115.0f;
    float speed=(pad.Buttons&PSP_CTRL_CROSS)?0.24f:0.13f;
    playerX+=(sx*cosf(yaw)+sy*sinf(yaw))*speed;
    playerZ+=(sx*sinf(yaw)-sy*cosf(yaw))*speed;
    if(pad.Buttons&PSP_CTRL_LEFT)camYaw+=0.035f;
    if(pad.Buttons&PSP_CTRL_RIGHT)camYaw-=0.035f;
    yaw=camYaw;
    if(playerX>66)playerX=66;if(playerX< -66)playerX=-66;
    if(playerZ>66)playerZ=66;if(playerZ< -66)playerZ=-66;
}

int main(void) {
    sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    sceGuInit();
    sceGuStart(GU_DIRECT,list);
    sceGuDrawBuffer(GU_PSM_5650,(void*)0,W);
    sceGuDispBuffer(W,H,(void*)0x88000,W);
    sceGuDepthBuffer((void*)0x110000,W);
    sceGuOffset(2048-(W/2),2048-(H/2)); sceGuViewport(2048,2048,W,H);
    sceGuDepthRange(65535,0); sceGuScissor(0,0,W,H);
    sceGuEnable(GU_SCISSOR_TEST); sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_LEQUAL); sceGuFrontFace(GU_CW);
    sceGuEnable(GU_CULL_FACE);
    sceGuFinish(); sceGuSync(0,0); sceDisplayWaitVblankStart(); sceGuDisplay(GU_TRUE);
    for(;;) {
        update();
        sceGuStart(GU_DIRECT,list);
        sceGuClearColor(0xFF7893A5); sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);
        sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
        sceGumPerspective(58.0f,(float)W/(float)H,0.5f,220.0f);
        ScePspFVector3 eye={playerX+sinf(camYaw)*10.0f,6.0f,playerZ+cosf(camYaw)*10.0f};
        ScePspFVector3 target={playerX,1.2f,playerZ},up={0,1,0};
        sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity(); sceGumLookAt(&eye,&target,&up);
        sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
        city(); playerPlaceholder();
        sceGuFinish(); sceGuSync(0,0); sceDisplayWaitVblankStart(); sceGuSwapBuffers();
    }
    sceGuTerm(); sceKernelExitGame(); return 0;
}

