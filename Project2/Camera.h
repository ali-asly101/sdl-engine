#pragma once
struct Camera {
    float x = 0, y = 0;
    int screenW, screenH;

    Camera(int w, int h) : screenW(w), screenH(h) {}

    void follow(float targetX, float targetY) {
        x = targetX - screenW / 2.0f;
        y = targetY - screenH / 2.0f;
    }
};