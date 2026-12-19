// Aurora · System Pulse  —  入口
// Copyright (c) 2026 323z 版权所有 · 元宝辅助生成 · MIT 版权保护
// SPDX-License-Identifier: MIT
#include "common.h"
#include "core/application.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance;
    (void)lpCmdLine;
    aurora::Application app;
    return app.Run(hInstance, nCmdShow);
}
