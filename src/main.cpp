#include <d3d11.h>
#include <windows.h>
#include <thread>
#include "DirectXPainter.hpp"

DirectXPainter* painter = nullptr;

LRESULT CALLBACK
WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {

	switch (uMsg) {
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	case WM_SIZE: {
		if (painter) {
			WORD height = HIWORD(lParam);
			WORD width = LOWORD(lParam);
			try {
				painter->onResize(width, height);
			} catch (char* e) {
				MessageBoxA(nullptr, e, "Error", MB_ICONERROR);
				return -1;
			}
		}
	default: {
		return DefWindowProc(hWnd, uMsg, wParam, lParam);
	}
	}
	}
}

int WINAPI WinMain(HINSTANCE hInstance,
				   HINSTANCE hPrevInstance,
				   LPSTR lpCmdLine,
				   int nCmdShow) {
	WNDCLASSEX wc = {0};
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WndProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = hInstance;
	wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
	wc.hCursor = LoadCursor(0, IDC_ARROW);
	wc.hbrBackground = nullptr;
	wc.lpszMenuName = nullptr;
	wc.lpszClassName = L"WinGdi";
	wc.hIconSm = wc.hIcon;

	if (!RegisterClassEx(&wc)) {
		return -1;
	}

	HWND hWnd = CreateWindowEx(WS_EX_LAYERED | WS_EX_TRANSPARENT,
							   L"WinGdi",
							   L"Transparent",
							   WS_POPUP,
							   CW_USEDEFAULT,
							   CW_USEDEFAULT,
							   800,
							   600,
							   0,
							   0,
							   hInstance,
							   0);

	if (!hWnd) {
		UnregisterClass(wc.lpszClassName, wc.hInstance);
		return -1;
	}

	// 指定透明色
	SetLayeredWindowAttributes(hWnd, RGB(0, 0, 0), 0, LWA_COLORKEY);

	// 任务栏不显示该窗口
	SetWindowLong(hWnd,
				  GWL_EXSTYLE,
				  GetWindowLong(hWnd, GWL_EXSTYLE) & ~WS_EX_APPWINDOW | WS_EX_TOOLWINDOW);

	// HWND_TOPMOST参数使窗口始终保持在最顶层
	SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);


	painter = new DirectXPainter(hWnd);

	std::vector<DirectXPainter::Vertex> vertices = {
		{DirectX::XMFLOAT3(-1.0f, -1.0f, 0.0f), DirectX::XMFLOAT4(1.0f, 0.0f, 0.0f, 1.0f)},
		{DirectX::XMFLOAT3(1.0f, 1.0f, 0.0f), DirectX::XMFLOAT4(0.0f, 1.0f, 0.0f, 1.0f)},
		{DirectX::XMFLOAT3(1.0f, -1.0f, 0.0f), DirectX::XMFLOAT4(0.0f, 0.0f, 1.0f, 1.0f)},
		{DirectX::XMFLOAT3(1.0f, -1.0f, -2.0f), DirectX::XMFLOAT4(1.0f, 0.0f, 1.0f, 1.0f)}};

	std::vector<FACE> indices = {FACE(0, 1, 2), FACE(0, 1, 3), FACE(0, 2, 3), FACE(1, 2, 3)};

	DirectXPainter::Geometry geometry = {vertices, indices};

	painter->CreateGeometry(geometry);

	std::thread renderThread([]() {
		while (1) {
			try {
				painter->Render(); // 内部应先 Clear/绘制，再 Present
			} catch (char* e) {
				MessageBoxA(nullptr, e, "Error", MB_ICONERROR);
			}
		}
	});

	std::thread rotateThread([]() {
		while (1) {
			Sleep(100);
			painter->RotateWorld(0.01f, 0.01f, 0.01f);
		}
	});

	renderThread.detach();
	rotateThread.detach();

	MSG msg{};

	while (GetMessage(&msg, hWnd, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return 0;
}
