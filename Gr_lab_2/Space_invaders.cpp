#include "Space_invaders.h"
#include <stdexcept>
#include <dwmapi.h>

#define ID_TIMER_ENEMY 1
#define ID_TIMER_BULLET 2
#define BULLET_SPEED 15

std::wstring const invaders::s_class_name{ L"Space Invaders" };

bool invaders::register_class()
{
	WNDCLASSEXW desc{};
	if (GetClassInfoExW(m_instance, s_class_name.c_str(),&desc) != 0) 
		return true;
	desc = { 
			.cbSize = sizeof(WNDCLASSEXW),
			.lpfnWndProc = window_proc_static,
			.hInstance = m_instance,
			.hCursor = LoadCursorW(nullptr, IDC_ARROW),
			.hbrBackground = CreateSolidBrush(RGB(255,255,255)),
			.lpszClassName = s_class_name.c_str() 
	};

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
		if (LOWORD(wparam) == WA_INACTIVE)
			SetLayeredWindowAttributes(window, 0, (BYTE)(255 * 0.4), LWA_ALPHA);
		else
			SetLayeredWindowAttributes(window, 0, 255, LWA_ALPHA);
		return 0;

	case WM_TIMER:
		switch (wparam)
		{
		case ID_TIMER_ENEMY:
			move_enemy();
			break;
		case WM_TIMER:
			switch (wparam)
			{
				

				case ID_TIMER_BULLET:
				{
					//HWND hBullet = (HWND)window;
					RECT rc;
					GetWindowRect(h_bullet, &rc);
					MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&rc, 2);

					if (rc.top <= 0)
					{
						KillTimer(h_bullet, ID_TIMER_BULLET);
						DestroyWindow(h_bullet);
					}
					else
					{
						MoveWindow(h_bullet, rc.left, rc.top - BULLET_SPEED, 5, 15, TRUE);
					}
					return 0;
				}
				case ID_TIMER_ENEMY:
					move_enemy();
					break;
			}
			return 0;
		
		}
	
		return 0;
	
	case WM_KEYDOWN:
		switch (wparam)
		{
			case VK_LEFT:
				move_player(-1);
				break;
			case VK_RIGHT:
				move_player(1);
				break;
			case VK_SPACE:
				shoot_bullet();
				break;
		}
		return 0;
	
	case WM_CTLCOLORSTATIC:
	{
		HWND hwndControl = (HWND)lparam; 
		HBRUSH hBrush = (HBRUSH)GetWindowLongPtr(hwndControl, GWLP_USERDATA);

		if (hBrush) {
			SetBkMode((HDC)wparam, TRANSPARENT);
			return (LRESULT)hBrush; 
		}
		break;
	}

	}
	return DefWindowProcW(window, message, wparam, lparam);
}



HWND invaders::create_window(DWORD style)
{
	int screen_width = GetSystemMetrics(SM_CXSCREEN);
	int screen_height = GetSystemMetrics(SM_CYSCREEN);
	int pos_x = (screen_width - 800) / 2;
	int pos_y = (screen_height - 600) / 2;


	HWND window = CreateWindowExW(
		WS_EX_TOPMOST | WS_EX_LAYERED,
		s_class_name.c_str(),
		L"Space Invaders", 
		style,
		pos_x,pos_y,
		800, 600,
		nullptr, 
		nullptr,
		m_instance,
		this);
	SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
	return window;
}

void invaders::create_player()
{
	player_x = 375;
	h_player = CreateWindowExW(
		0,
		L"STATIC",
		NULL,
		WS_CHILD | WS_VISIBLE,
		player_x, 450,
		50, 50,
		m_main,
		nullptr,
		m_instance,
		NULL
	);
	SetWindowLongPtr(h_player, GWLP_USERDATA, (LONG_PTR)CreateSolidBrush(RGB(255,0, 0)));
}

void invaders::create_enemy()
{
	enemy_x = 375;
	h_enemy = CreateWindowExW(
		0,
		L"STATIC",
		NULL,
		WS_CHILD | WS_VISIBLE,
		enemy_x, 150,
		50, 40,
		m_main,
		nullptr,
		m_instance,
		NULL
	);
	SetWindowLongPtr(h_enemy, GWLP_USERDATA, (LONG_PTR)CreateSolidBrush(RGB(70,70, 255)));
	SetTimer(m_main, ID_TIMER_ENEMY, 500, NULL);
}

void invaders::move_enemy()
{
	RECT rc;
	GetWindowRect(h_enemy, &rc);
	MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&rc, 2);

	int new_x = rc.left + (enemy_direction * 25);

	if (new_x < 50 || new_x > 700)
		enemy_direction *= -1;

	MoveWindow(h_enemy, new_x, rc.top, 50, 40, TRUE);
}

void invaders::move_player(int direction)
{
	RECT rc;
	GetWindowRect(h_player, &rc);
	MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&rc, 2);

	int new_x = rc.left + (direction * 10);
	if (new_x >= 10 && new_x <= 730)
		MoveWindow(h_player, new_x, rc.top, 50, 50, TRUE);

}



void invaders::shoot_bullet()
{
	RECT rc;
	GetWindowRect(h_player, &rc);
	MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&rc, 2);

	HWND h_bullet = CreateWindowExW(
		0,
		L"STATIC",
		NULL,
		WS_CHILD | WS_VISIBLE,
		rc.left + 23, rc.top - 15,
		5, 15,
		m_main,
		nullptr,
		m_instance,
		NULL
	);

	SetWindowLongPtr(h_bullet, GWLP_USERDATA, (LONG_PTR)CreateSolidBrush(RGB(0, 0, 0)));
	SetTimer(h_bullet, ID_TIMER_BULLET, 50, NULL);
}



invaders::invaders(HINSTANCE instance)
{
	register_class();
	DWORD main_style = WS_OVERLAPPED|WS_SYSMENU | WS_CAPTION | WS_MINIMIZEBOX;
	m_main = create_window(main_style);
	
	create_player();
	create_enemy();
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

	}
	return EXIT_SUCCESS;
}
