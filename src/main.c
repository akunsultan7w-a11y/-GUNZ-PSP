
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <math.h>

PSP_MODULE_INFO("GUNZ_PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define BUF_WIDTH 512
#define SCR_WIDTH 480
#define SCR_HEIGHT 272

#define DEADZONE 18
#define MOVE_SPEED 0.075f

static unsigned int __attribute__((aligned(16)))
list[262144];

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

static float playerX = 0.0f;
static float playerY = 0.0f;
static float playerZ = 0.0f;

static float velocityY = 0.0f;
static float walkTime = 0.0f;
static float moveAmount = 0.0f;

static float cameraYaw = 0.0f;
static float cameraPitch = 0.12f;

static int onGround = 1;

static Vertex cube[] = {
    // Front
    {0xFF5555FF,-0.5f,-0.5f,0.5f},
    {0xFF5555FF,0.5f,-0.5f,0.5f},
    {0xFF5555FF,0.5f,0.5f,0.5f},
    {0xFF5555FF,-0.5f,-0.5f,0.5f},
    {0xFF5555FF,0.5f,0.5f,0.5f},
    {0xFF5555FF,-0.5f,0.5f,0.5f},

    // Back
    {0xFF5555FF,0.5f,-0.5f,-0.5f},
    {0xFF5555FF,-0.5f,-0.5f,-0.5f},
    {0xFF5555FF,-0.5f,0.5f,-0.5f},
    {0xFF5555FF,0.5f,-0.5f,-0.5f},
    {0xFF5555FF,-0.5f,0.5f,-0.5f},
    {0xFF5555FF,0.5f,0.5f,-0.5f},

    // Left
    {0xFF55AA55,-0.5f,-0.5f,-0.5f},
    {0xFF55AA55,-0.5f,-0.5f,0.5f},
    {0xFF55AA55,-0.5f,0.5f,0.5f},
    {0xFF55AA55,-0.5f,-0.5f,-0.5f},
    {0xFF55AA55,-0.5f,0.5f,0.5f},
    {0xFF55AA55,-0.5f,0.5f,-0.5f},

    // Right
    {0xFF55AA55,0.5f,-0.5f,0.5f},
    {0xFF55AA55,0.5f,-0.5f,-0.5f},
    {0xFF55AA55,0.5f,0.5f,-0.5f},
    {0xFF55AA55,0.5f,-0.5f,0.5f},
    {0xFF55AA55,0.5f,0.5f,-0.5f},
    {0xFF55AA55,0.5f,0.5f,0.5f},

    // Top
    {0xFFAAAAAA,-0.5f,0.5f,0.5f},
    {0xFFAAAAAA,0.5f,0.5f,0.5f},
    {0xFFAAAAAA,0.5f,0.5f,-0.5f},
    {0xFFAAAAAA,-0.5f,0.5f,0.5f},
    {0xFFAAAAAA,0.5f,0.5f,-0.5f},
    {0xFFAAAAAA,-0.5f,0.5f,-0.5f},

    // Bottom
    {0xFF777777,-0.5f,-0.5f,-0.5f},
    {0xFF777777,0.5f,-0.5f,-0.5f},
    {0xFF777777,0.5f,-0.5f,0.5f},
    {0xFF777777,-0.5f,-0.5f,-0.5f},
    {0xFF777777,0.5f,-0.5f,0.5f},
    {0xFF777777,-0.5f,-0.5f,0.5f}
};

void drawCube(float x, float y, float z,
              float sx, float sy, float sz) {

    sceGumPushMatrix();

    ScePspFVector3 pos = {x, y, z};
    ScePspFVector3 scale = {sx, sy, sz};

    sceGumTranslate(&pos);
    sceGumScale(&scale);

    sceGumDrawArray(
        GU_TRIANGLES,
        GU_COLOR_8888 |
        GU_VERTEX_32BITF |
        GU_TRANSFORM_3D,
        36, 0, cube
    );

    sceGumPopMatrix();
}

void drawCharacter(void) {

    float swing =
        sinf(walkTime) * 0.35f * moveAmount;

    // Body
    drawCube(playerX, playerY + 1.15f,
             playerZ, 0.55f, 0.85f, 0.35f);

    // Head
    drawCube(playerX, playerY + 1.85f,
             playerZ, 0.38f, 0.38f, 0.38f);

    // Arms
    drawCube(playerX - 0.43f,
             playerY + 1.15f + swing,
             playerZ, 0.22f, 0.75f, 0.22f);

    drawCube(playerX + 0.43f,
             playerY + 1.15f - swing,
             playerZ, 0.22f, 0.75f, 0.22f);

    // Legs
    drawCube(playerX - 0.17f,
             playerY + 0.4f - swing,
             playerZ, 0.23f, 0.75f, 0.25f);

    drawCube(playerX + 0.17f,
             playerY + 0.4f + swing,
             playerZ, 0.23f, 0.75f, 0.25f);
}

int main(void) {

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    sceGuInit();

    sceGuStart(GU_DIRECT, list);

    sceGuDrawBuffer(
        GU_PSM_8888, (void*)0, BUF_WIDTH
    );

    sceGuDispBuffer(
        SCR_WIDTH, SCR_HEIGHT,
        (void*)0x88000, BUF_WIDTH
    );

    sceGuDepthBuffer(
        (void*)0x110000, BUF_WIDTH
    );

    sceGuOffset(
        2048 - SCR_WIDTH / 2,
        2048 - SCR_HEIGHT / 2
    );

    sceGuViewport(
        2048, 2048, SCR_WIDTH, SCR_HEIGHT
    );

    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCR_WIDTH, SCR_HEIGHT);

    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuDisable(GU_CULL_FACE);

    sceGuFinish();
    sceGuSync(0, 0);

    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    SceCtrlData pad;

    while (1) {

        sceCtrlReadBufferPositive(&pad, 1);

        if (pad.Buttons & PSP_CTRL_START)
            break;

        float stickX = (pad.Lx - 128) / 128.0f;
        float stickY = (pad.Ly - 128) / 128.0f;

        if (fabsf(stickX) < DEADZONE / 128.0f)
            stickX = 0.0f;

        if (fabsf(stickY) < DEADZONE / 128.0f)
            stickY = 0.0f;

        moveAmount = 0.0f;

        // L + analog = camera control
        if (pad.Buttons & PSP_CTRL_LTRIGGER) {

            cameraYaw += stickX * 0.045f;
            cameraPitch -= stickY * 0.025f;

            if (cameraPitch > 0.65f)
                cameraPitch = 0.65f;

            if (cameraPitch < -0.20f)
                cameraPitch = -0.20f;

        } else {

            // Analog movement relative to camera
            float forward = -stickY;
            float right = stickX;

            float dx =
                right * cosf(cameraYaw) +
                forward * sinf(cameraYaw);

            float dz =
                right * sinf(cameraYaw) -
                forward * cosf(cameraYaw);

            playerX += dx * MOVE_SPEED;
            playerZ += dz * MOVE_SPEED;

            moveAmount = sqrtf(
                stickX * stickX +
                stickY * stickY
            );

            if (moveAmount > 1.0f)
                moveAmount = 1.0f;
        }

        if (moveAmount > 0.0f)
            walkTime += 0.18f;

        // Jump
        if ((pad.Buttons & PSP_CTRL_CROSS) && onGround) {
            velocityY = 0.18f;
            onGround = 0;
        }

        playerY += velocityY;
        velocityY -= 0.008f;

        if (playerY <= 0.0f) {
            playerY = 0.0f;
            velocityY = 0.0f;
            onGround = 1;
        }

        // Camera position
        float distance = 7.0f;

        float horizontal =
            distance * cosf(cameraPitch);

        float cameraX =
            playerX - sinf(cameraYaw) * horizontal;

        float cameraY =
            playerY + 1.5f +
            distance * sinf(cameraPitch);

        float cameraZ =
            playerZ + cosf(cameraYaw) * horizontal;

        ScePspFVector3 camera = {
            cameraX, cameraY, cameraZ
        };

        ScePspFVector3 target = {
            playerX, playerY + 1.0f, playerZ
        };

        ScePspFVector3 up = {
            0.0f, 1.0f, 0.0f
        };

        sceGuStart(GU_DIRECT, list);

        sceGuClearColor(0xFF777777);
        sceGuClearDepth(0);

        sceGuClear(
            GU_COLOR_BUFFER_BIT |
            GU_DEPTH_BUFFER_BIT
        );

        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();

        sceGumPerspective(
            60.0f, 16.0f / 9.0f,
            0.5f, 100.0f
        );

        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();

        sceGumLookAt(&camera, &target, &up);

        sceGumMatrixMode(GU_MODEL);
        sceGumLoadIdentity();

        // Ground
        drawCube(
            0.0f, -0.25f, 0.0f,
            30.0f, 0.5f, 30.0f
        );

        // City obstacles
        drawCube(
            2.0f, 0.7f, -3.0f,
            2.0f, 1.4f, 1.0f
        );

        drawCube(
            -3.0f, 1.0f, -5.0f,
            2.0f, 2.0f, 1.0f
        );

        drawCube(
            0.0f, 1.5f, -9.0f,
            3.0f, 3.0f, 1.0f
        );

        // Player
        drawCharacter();

        sceGuFinish();
        sceGuSync(0, 0);

        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();
    sceKernelExitGame();

    return 0;
}
