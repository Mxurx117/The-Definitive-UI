#pragma once
// Navegacion por teclado: flechas mueven el cursor (al boton mas cercano si hay
// lista de botones, o a pasos si no la hay). Enter equivale a clic izquierdo.
#include <windows.h>

namespace KeyNav
{
    inline bool Focused()
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        return pid == GetCurrentProcessId();
    }

    inline bool Down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

    inline bool Enter() { return Focused() && Down(VK_RETURN) && !Down(VK_MENU); }

    // rects y (screenW, screenH) en el mismo espacio de coordenadas
    template <class Rect>
    void Update(const Rect* rects, int count, float screenW, float screenH)
    {
        static const int keys[4] = { VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN };
        static bool was[4] = {};
        int dir = -1;
        for (int i = 0; i < 4; ++i)
        {
            const bool now = Down(keys[i]);
            if (now && !was[i]) dir = i;
            was[i] = now;
        }
        if (dir < 0 || !Focused() || screenW <= 0.0f || screenH <= 0.0f)
            return;

        HWND wnd = GetForegroundWindow();
        RECT client{};
        POINT p{};
        if (!GetClientRect(wnd, &client) || !GetCursorPos(&p) || !ScreenToClient(wnd, &p) ||
            client.right <= 0 || client.bottom <= 0)
            return;

        const float kx = screenW / client.right, ky = screenH / client.bottom;
        const float x = p.x * kx, y = p.y * ky;
        const float dx = dir == 0 ? -1.0f : dir == 1 ? 1.0f : 0.0f;
        const float dy = dir == 2 ? -1.0f : dir == 3 ? 1.0f : 0.0f;

        float tx = x + dx * screenW * 0.025f, ty = y + dy * screenH * 0.025f;
        float best = 1.0e30f;
        for (int i = 0; i < count; ++i)
        {
            const float cx = 0.5f * (rects[i].left + rects[i].right);
            const float cy = 0.5f * (rects[i].top + rects[i].bottom);
            const float along = (cx - x) * dx + (cy - y) * dy;
            const float side = (cx - x) * dy - (cy - y) * dx;
            const float score = along + 2.0f * (side < 0.0f ? -side : side);
            if (along > 4.0f && score < best)
            {
                best = score;
                tx = cx;
                ty = cy;
            }
        }

        POINT t{ static_cast<LONG>(tx / kx), static_cast<LONG>(ty / ky) };
        if (ClientToScreen(wnd, &t))
            SetCursorPos(t.x, t.y);
    }
}
