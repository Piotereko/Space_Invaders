#include "Space_invaders.h"
#include <stdexcept>
#include <dwmapi.h>

#define ID_TIMER_ENEMY 1
#define ID_TIMER_BULLET 2
#define ID_TIMER_PLAYER_ANIMATION 3
#define ID_TIMER_ENEMY_ANIMATION  4
#define BULLET_SPEED 15

std::wstring const invaders::s_class_name{ L"Space Invaders" };

bool invaders::register_class()
{
	WNDCLASSEXW desc{};
	if (GetClassInfoExW(m_instance, s_class_name.c_str(), &desc) != 0)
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
		case ID_TIMER_BULLET:
			move_bullet();
			break;
		case ID_TIMER_PLAYER_ANIMATION:
			update_player_animation();
			break;
		case ID_TIMER_ENEMY_ANIMATION:
			update_enemy_animation();
			break;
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
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(window, &ps);

		// --- Draw the player sprite (manually) ---
		if (h_player)
		{
			// Where is the child window 'h_player' on the parent?
			RECT rc;
			GetWindowRect(h_player, &rc);
			MapWindowPoints(HWND_DESKTOP, window, (LPPOINT)&rc, 2);

			// Load the full sprite sheet from file
			// (You could load this once at startup for efficiency.)
			HDC memDC = CreateCompatibleDC(hdc);
			HBITMAP playerBitmap = (HBITMAP)LoadImageW(
				m_instance,
				L"ShipSprite.bmp",   // Multiple frames laid out horizontally
				IMAGE_BITMAP,
				0, 0,
				LR_LOADFROMFILE
			);
			HGDIOBJ oldBmp = SelectObject(memDC, playerBitmap);

			// Suppose each frame is 50x50; 'player_frame' picks the offset
			// If you have 4 frames horizontally, offset = player_frame * 50
			int frame_width = 50;
			int frame_height = 50;
			int offset_x = player_frame * frame_width;

			// Copy that frame from the sprite sheet to the parent window
			BitBlt(
				hdc,
				rc.left, rc.top,
				frame_width, frame_height,
				memDC,
				offset_x, 0,    // source offset in sprite sheet
				SRCCOPY
			);

			SelectObject(memDC, oldBmp);
			DeleteObject(playerBitmap);
			DeleteDC(memDC);
		}

		// --- Draw the enemy sprite (manually) ---
		if (h_enemy)
		{
			RECT rc;
			GetWindowRect(h_enemy, &rc);
			MapWindowPoints(HWND_DESKTOP, window, (LPPOINT)&rc, 2);

			HDC memDC = CreateCompatibleDC(hdc);
			HBITMAP enemyBitmap = (HBITMAP)LoadImageW(
				m_instance,
				L"InvaderSprite.bmp",  // Multiple frames laid out horizontally
				IMAGE_BITMAP,
				0, 0,
				LR_LOADFROMFILE
			);
			HGDIOBJ oldBmp = SelectObject(memDC, enemyBitmap);

			// Suppose each frame is 50x40 for the enemy
			int frame_width = 50;
			int frame_height = 40;
			int offset_x = enemy_frame * frame_width;

			BitBlt(
				hdc,
				rc.left, rc.top,
				frame_width, frame_height,
				memDC,
				offset_x, 0,  // source offset for the enemy sprite
				SRCCOPY
			);

			SelectObject(memDC, oldBmp);
			DeleteObject(enemyBitmap);
			DeleteDC(memDC);
		}

		EndPaint(window, &ps);
	}
	return 0;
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
		pos_x, pos_y,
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
		nullptr, 
		WS_CHILD | WS_VISIBLE|SS_BITMAP,
		player_x, 450,
		50, 50,
		m_main,
		nullptr,
		m_instance,
		NULL
	);


	SetWindowLongPtr(h_player, GWLP_USERDATA, (LONG_PTR)CreateSolidBrush(RGB(255, 0, 0)));

	player_frame = 0;
	SetTimer(m_main, ID_TIMER_PLAYER_ANIMATION, 100, nullptr);
}

void invaders::create_enemy()
{
	enemy_x = 375;
	int enemy_width = 50;
	int enemy_height = 40;
	int rows = 3;
	int columns = 7;
	for (int i = 0; i < rows; i++)
	{
		for (int j = 0; j < columns; j++)
		{
			int pos_x = j * (enemy_width + 10) + 225 - 30;
			int pos_y = i * (enemy_height + 10) + 75;
			HWND h_enemy = CreateWindowExW(
				0,
				L"STATIC",
				nullptr,
				WS_CHILD | WS_VISIBLE | SS_BITMAP,
				pos_x,pos_y,
				enemy_width,enemy_height,
				m_main,
				nullptr,
				m_instance,
				nullptr
			);

			enemy new_enemy;
			new_enemy.hwnd = h_enemy;
			new_enemy.x = pos_x;
			new_enemy.y = pos_y;
			enemies.push_back(new_enemy);
		}
	}

	for(int i = 0; i < enemies.size(); i++)
	{
		SetWindowPos(enemies[i].hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
	}

	//SetWindowLongPtr(h_enemy, GWLP_USERDATA, (LONG_PTR)CreateSolidBrush(RGB(70, 70, 255)));
	enemy_frame = 0;
	SetTimer(m_main, ID_TIMER_ENEMY_ANIMATION, 500, nullptr); 
	SetTimer(m_main, ID_TIMER_ENEMY, 500, nullptr);
}

void invaders::move_enemy()
{
	RECT rc;
	GetWindowRect(h_enemy, &rc);
	MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&rc, 2);

	int new_x = rc.left + (enemy_direction * 25);

	if (new_x < 200 || new_x > 500)
		enemy_direction *= -1;

	MoveWindow(h_enemy, new_x, rc.top, 50, 40, TRUE);
}

void invaders::move_player(int direction)
{
	RECT rc;
	GetWindowRect(h_player, &rc);
	MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&rc, 2);

	int new_x = rc.left + (direction * 10);
	if (new_x >= 10 && new_x <= 730) {
		MoveWindow(h_player, new_x, rc.top, 50, 50, TRUE);
	}

}



void invaders::shoot_bullet()
{

	RECT rc;
	GetWindowRect(h_player, &rc);
	MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&rc, 2);

	HWND new_bullet = CreateWindowExW(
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

	SetWindowLongPtr(new_bullet, GWLP_USERDATA, (LONG_PTR)CreateSolidBrush(RGB(0, 0, 0)));

	bullets.push_back(new_bullet);

}

void invaders::move_bullet()
{
	for (auto it = bullets.begin(); it != bullets.end(); )
	{
		HWND bullet = *it;
		RECT rc;
		GetWindowRect(bullet, &rc);
		MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&rc, 2);

		int new_y = rc.top - BULLET_SPEED;
		if (new_y > 0)
		{
			MoveWindow(bullet, rc.left, new_y, 5, 15, TRUE);
			RECT enemy_rc;
			GetWindowRect(h_enemy, &enemy_rc);
			MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&enemy_rc, 2);

			if (IntersectRect(&rc, &rc, &enemy_rc)) 
			{
				DestroyWindow(bullet);
				it = bullets.erase(it); 
				DestroyWindow(h_enemy); 
			}
			else
			{
				++it;
			}
		}
		else
		{
			DestroyWindow(bullet);
			it = bullets.erase(it);
		}
	}

}

void invaders::update_player_animation()
{
	player_frame = (player_frame + 1) % 4;
	InvalidateRect(m_main, nullptr, TRUE);
}

void invaders::update_enemy_animation()
{
	enemy_frame = (enemy_frame + 1) % 4;
	InvalidateRect(m_main, nullptr, TRUE);
}


invaders::invaders(HINSTANCE instance)
{
	register_class();
	DWORD main_style = WS_OVERLAPPED | WS_SYSMENU | WS_CAPTION | WS_MINIMIZEBOX;
	m_main = create_window(main_style);

	create_player();
	create_enemy();
	SetTimer(m_main, ID_TIMER_BULLET, 50, NULL);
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
