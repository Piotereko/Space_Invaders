#include "Space_invaders.h"
#include <stdexcept>
#include <dwmapi.h>

std::wstring const invaders::s_class_name{ L"Space Invaders" };

bool invaders::register_class()
{
	WNDCLASSEXW desc{};
	if (GetClassInfoExW(m_instance, s_class_name.c_str(),
		&desc) != 0) return true;
	desc = { 
			.cbSize = sizeof(WNDCLASSEXW),
			.lpfnWndProc = window_proc_static,
			.hInstance = m_instance,
			.hCursor = LoadCursorW(nullptr, L"IDC_ARROW"),
			.hbrBackground = CreateSolidBrush(RGB(255,255,255)),
			.lpszClassName = s_class_name.c_str() };
	return RegisterClassExW(&desc) != 0;
}

LRESULT invaders::window_proc_static(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	invaders* app = nullptr;
	if (message == WM_NCCREATE)
	{
		auto p = reinterpret_cast<LPCREATESTRUCTW>(lparam);
		app = static_cast<invaders*>(p->lpCreateParams);
		SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
	}
	else {
		app = reinterpret_cast<invaders*>(GetWindowLongPtrW(window, GWLP_USERDATA));
	}

	if (app != nullptr) {
		return app->window_proc(window, message, wparam, lparam);
	}
	return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT invaders::window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message)
	{
	case WM_CLOSE:
		DestroyWindow(window);
		return 0;
	case WM_DESTROY:
		if (window == m_main)
			PostQuitMessage(EXIT_SUCCESS);
		return 0;
	case WM_ACTIVATE:
		update_transparency();
		return 0;
	}
	return DefWindowProcW(window, message, wparam, lparam);
}

void invaders::update_transparency()
{
	BYTE a = 255 * 40 / 100;
	SetLayeredWindowAttributes(m_main, 0, a,LWA_COLORKEY);
	if (GetActiveWindow() == m_main)
	{
		
	}
	else {
		BYTE a = 255 * 100 / 100;
		SetLayeredWindowAttributes(m_main, 0, a, LWA_ALPHA);
	}

}

HWND invaders::create_window(DWORD style, HWND parent, DWORD ex_style)
{
	RECT size{ 0, 0,800, 600};
	AdjustWindowRectEx(&size, style, false, 0);

	int window_width = size.right - size.left;
	int window_height = size.bottom - size.top;
	int screen_width = GetSystemMetrics(SM_CXSCREEN);
	int screen_height = GetSystemMetrics(SM_CYSCREEN);
	int pos_x = (screen_width - window_width) / 2;
	int pos_y = (screen_height - window_height) / 2;

	

	HWND window = CreateWindowExW(
		0,
		s_class_name.c_str(),
		L"Space Invaders", 
		style,
		
		pos_x,pos_y,
		window_width, window_height,
		nullptr, 
		nullptr,
		m_instance,
		this);
	SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
	return window;
}



invaders::invaders(HINSTANCE instance)
{
	register_class();
	DWORD main_style = WS_OVERLAPPEDWINDOW | WS_BORDER |WS_SYSMENU | WS_CAPTION | WS_MINIMIZEBOX| WS_EX_TOPMOST;
	m_main = create_window(main_style);
	

}

int invaders::run(int show_command)
{
	ShowWindow(m_main, show_command);
	MSG msg{};
	BOOL result = TRUE;
	while ((result = GetMessageW(&msg, nullptr, 0, 0)) != 0)
	{
		if (result == -1)
			return EXIT_FAILURE;
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
		/*if(GetForegroundWindow() == m_main)
		{
			BYTE a = 255 * 100 / 100;
			SetLayeredWindowAttributes(m_main, 0, a, LWA_ALPHA);
		}
		else {
			BYTE a = 255 * 40 / 100;
			SetLayeredWindowAttributes(m_main, 0, a, LWA_ALPHA);
		}*/
		if(GetFocus() == m_main)
		{
			BYTE a = 255 * 100 / 100;
			SetLayeredWindowAttributes(m_main, 0, a, LWA_ALPHA);
		}
		else {
			BYTE a = 255 * 40 / 100;
			SetLayeredWindowAttributes(m_main, 0, a, LWA_ALPHA);
		}

	}
	return EXIT_SUCCESS;
}
