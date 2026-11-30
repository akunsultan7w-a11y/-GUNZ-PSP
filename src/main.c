
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <math.h>

PSP_MODULE_INFO("GUNZ_PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define PI 3.14159265f
#define SCREEN_W 480
#define SCREEN_H 272

static unsigned int __attribute__((aligned(16))) list[262144];

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

float playerX = 0.0f;
float playerY = 0.0f;
float playerZ = 0.0f;
float playerYaw = 0.0f;

float camX = 0.0f;
float camY = 3.0f;
float camZ = 7.0f;

float jumpSpeed = 0.0f;
int grounded = 1;
float walkTime = 0.0f;

Vertex cube[36];

void initCube() {
    float p[8][3] = {
        {-0.5f,-0.5f,-0.5f},
        { 0.5f,-0.5f,-0.5f},
        { 0.5f, 0.5f,-0.5f},
        {-0.5f, 0.5f,-0.5f},
        {-0.5f,-0.5f, 0.5f},
        { 0.5f,-0.5f, 0.5f},
        { 0.5f, 0.5f, 0.5f},
        {-0.5f, 0.5f, 0.5f}
    };

    int faces[6][6] = {
        {0,1,2,0,2,3},
        {5,4,7,5,7,6},
        {4,0,3,4,3,7},
        {1,5,6,1,6,2},
        {3,2,6,3,6,7},
        {4,5,1,4,1,0}
    };

    unsigned int colors[6] = {
        0xff3030ff, 0xff2020cc,
        0xff3030aa, 0xff3030aa,
        0xff505050, 0xff202020
    };

    int n = 0;

    for (int f = 0; f < 6; f++) {
        for (int j = 0; j < 6; j++) {
            int v = faces[f][j];

            cube[n].color = colors[f];
            cube[n].x = p[v][0];
            cube[n].y = p[v][1];
            cube[n].z = p[v][2];

            n++;
        }
    }
}

void drawCube(float x, float y, float z,
              float sx, float sy, float sz,
              unsigned int color) {

    Vertex temp[36];

    for (int i = 0; i < 36; i++) {
        temp[i].color = color;
        temp[i].x = cube[i].x;
        temp[i].y = cube[i].y;
        temp[i].z = cube[i].z;
    }

    sceGumPushMatrix();

    ScePspFVector3 pos = {x, y, z};
    ScePspFVector3 scale = {sx, sy, sz};

    sceGumTranslate(&pos);
    sceGumScale(&scale);

    sceGumDrawArray(
        GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        36, 0, temp
    );

    sceGumPopMatrix();
}

void drawPlayer() {
    sceGumPushMatrix();

    ScePspFVector3 pos = {
        playerX, playerY, playerZ
    };

    sceGumTranslate(&pos);
    sceGumRotateY(playerYaw);

    float swing = sinf(walkTime) * 0.25f;

    drawCube(
        0, 1.15f, 0,
        0.48f, 0.75f, 0.28f,
        0xff333333
    );

    drawCube(
        0, 1.72f, 0,
        0.38f, 0.38f, 0.38f,
        0xffbbbbbb
    );

    sceGumPushMatrix();

    ScePspFVector3 armL = {-0.34f, 1.22f, 0};
    sceGumTranslate(&armL);
    sceGumRotateX(swing);

    drawCube(
        0, -0.25f, 0,
        0.18f, 0.55f, 0.18f,
        0xff555555
    );

    sceGumPopMatrix();

    sceGumPushMatrix();

    ScePspFVector3 armR = {0.34f, 1.22f, 0};
    sceGumTranslate(&armR);
    sceGumRotateX(-swing);

    drawCube(
        0, -0.25f, 0,
        0.18f, 0.55f, 0.18f,
        0xff555555
    );

    sceGumPopMatrix();

    sceGumPushMatrix();

    ScePspFVector3 legL = {-0.14f, 0.65f, 0};
    sceGumTranslate(&legL);
    sceGumRotateX(-swing);

    drawCube(
        0, -0.25f, 0,
        0.20f, 0.55f, 0.22f,
        0xff222222
    );

    sceGumPopMatrix();

    sceGumPushMatrix();

    ScePspFVector3 legR = {0.14f, 0.65f, 0};
    sceGumTranslate(&legR);
    sceGumRotateX(swing);

    drawCube(
        0, -0.25f, 0,
        0.20f, 0.55f, 0.22f,
        0xff222222
    );

    sceGumPopMatrix();

    sceGumPopMatrix();
}

void drawWorld() {
    drawCube(
        0, -0.25f, 0,
        40, 0.5f, 40,
        0xff557744
    );

    drawCube(
        0, 1.5f, -8,
        8, 3, 1,
        0xff777777
    );

    drawCube(
        -8, 1.5f, -8,
        1, 3, 8,
        0xff888888
    );

    drawCube(
        8, 1.5f, -8,
        1, 3, 8,
        0xff888888
    );

    drawCube(
        -5, 1, -3,
        2, 2, 2,
        0xff7777aa
    );

    drawCube(
        5, 1, -5,
        2, 2, 2,
        0xffaa7777
    );

    drawCube(
        0, 1, -12,
        3, 2, 2,
        0xff777777
    );
}

void updateGame() {
    SceCtrlData pad;

    sceCtrlReadBufferPositive(&pad, 1);

    if (pad.Buttons & PSP_CTRL_START)
        sceKernelExitGame();

    float ax = ((int)pad.Lx - 128) / 128.0f;
    float ay = ((int)pad.Ly - 128) / 128.0f;

    if (fabsf(ax) < 0.18f) ax = 0;
    if (fabsf(ay) < 0.18f) ay = 0;

    float side = ax;
    float forward = -ay;

    float length = sqrtf(
        side * side + forward * forward
    );

    if (length > 1.0f) {
        side /= length;
        forward /= length;
    }

    float dx = side;
    float dz = -forward;

    if (length > 0.05f) {
        /* Gerakan langsung mengikuti analog */
        playerX += dx * 0.10f;
        playerZ += dz * 0.10f;

        /* Arah hadap langsung mengikuti analog */
        playerYaw = atan2f(dx, -dz);

        walkTime += 0.18f;
    }

    /* Melompat dengan tombol X */
    if ((pad.Buttons & PSP_CTRL_CROSS) && grounded) {
        jumpSpeed = 0.20f;
        grounded = 0;
    }

    if (!grounded) {
        playerY += jumpSpeed;
        jumpSpeed -= 0.012f;

        if (playerY <= 0) {
            playerY = 0;
            jumpSpeed = 0;
            grounded = 1;
        }
    }

    /* Kamera mengikuti arah hadap karakter */
    float targetX =
        playerX + sinf(playerYaw) * 6.0f;

    float targetZ =
        playerZ + cosf(playerYaw) * 6.0f;

    camX += (targetX - camX) * 0.12f;
    camY += (3.0f + playerY - camY) * 0.12f;
    camZ += (targetZ - camZ) * 0.12f;
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    initCube();

    sceGuInit();

    sceGuStart(GU_DIRECT, list);

    sceGuDrawBuffer(
        GU_PSM_8888, (void*)0, 512
    );

    sceGuDispBuffer(
        SCREEN_W, SCREEN_H, (void*)0x88000, 512
    );

    sceGuDepthBuffer(
        (void*)0x110000, 512
    );

    sceGuOffset(
        2048 - (SCREEN_W / 2),
        2048 - (SCREEN_H / 2)
    );

    sceGuViewport(2048, 2048, SCREEN_W, SCREEN_H);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCREEN_W, SCREEN_H);

    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_DEPTH_TEST);

    sceGuDepthFunc(GU_GEQUAL);
    sceGuShadeModel(GU_SMOOTH);
    sceGuFrontFace(GU_CCW);
    sceGuEnable(GU_CULL_FACE);

    sceGuFinish();
    sceGuSync(0, 0);

    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    while (1) {
        updateGame();

        sceGuStart(GU_DIRECT, list);

        sceGuClearColor(0xff87b8e8);
        sceGuClearDepth(0);

        sceGuClear(
            GU_COLOR_BUFFER_BIT |
            GU_DEPTH_BUFFER_BIT
        );

        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();

        sceGumPerspective(
            65.0f,
            16.0f / 9.0f,
            0.5f,
            100.0f
        );

        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();

        ScePspFVector3 camera = {
            camX, camY, camZ
        };

        ScePspFVector3 target = {
            playerX, playerY + 1.0f, playerZ
        };

        ScePspFVector3 up = {
            0, 1, 0
        };

        sceGumLookAt(
            &camera,
            &target,
            &up
        );

        sceGumMatrixMode(GU_MODEL);
        sceGumLoadIdentity();

        sceGumUpdateMatrix();

        drawWorld();
        drawPlayer();

        sceGuFinish();
        sceGuSync(0, 0);

        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();

    return 0;
}
