
void updateGame() {
    SceCtrlData pad;
    sceCtrlReadBufferPositive(&pad, 1);

    if (pad.Buttons & PSP_CTRL_START)
        sceKernelExitGame();

    float ax = ((int)pad.Lx - 128) / 128.0f;
    float ay = ((int)pad.Ly - 128) / 128.0f;

    if (fabsf(ax) < 0.18f) ax = 0;
    if (fabsf(ay) < 0.18f) ay = 0;

    float forward = -ay;
    float side = ax;

    float inputLength = sqrtf(forward * forward + side * side);

    if (inputLength > 1.0f) {
        forward /= inputLength;
        side /= inputLength;
    }

    float speed = 0.10f;

    if (inputLength > 0.05f) {
        /* Gerakan mengikuti arah analog */
        float dx = sinf(playerYaw) * forward
                 + cosf(playerYaw) * side;

        float dz = -cosf(playerYaw) * forward
                 + sinf(playerYaw) * side;

        playerX += dx * speed;
        playerZ += dz * speed;

        /* Arah hadap mengikuti input analog */
        float desiredYaw = atan2f(side, forward);

        /* Putar secara halus ke arah tujuan */
        float difference = desiredYaw - playerYaw;

        while (difference > PI)
            difference -= 2.0f * PI;

        while (difference < -PI)
            difference += 2.0f * PI;

        playerYaw += difference * 0.20f;

        walkTime += 0.18f;
    }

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

    /* Kamera mengikuti dari belakang */
    float targetX = playerX + sinf(playerYaw) * 6.0f;
    float targetZ = playerZ + cosf(playerYaw) * 6.0f;

    camX += (targetX - camX) * 0.12f;
    camY += (3.0f + playerY - camY) * 0.12f;
    camZ += (targetZ - camZ) * 0.12f;
}
