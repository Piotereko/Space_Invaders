#pragma once
#include <Windows.h>
#include <string>
#include <vector>
#include <commdlg.h>
#include <algorithm>

class invaders
{
private:
	bool register_class();
	static std::wstring const s_class_name;
	static LRESULT CALLBACK window_proc_static(
		HWND window, UINT message,
		WPARAM wparam, LPARAM lparam);
	LRESULT window_proc(
		HWND window, UINT message,
		WPARAM wparam, LPARAM lparam);
	
	HWND create_window();

	HINSTANCE m_instance;
	HWND m_main;
	HWND h_player;
	HWND h_enemy;
	std::vector<HWND> bullets;
	int player_x;
	int enemy_x;
	int enemy_direction = 1;

	int score = 0;

	wchar_t imageFilePath[MAX_PATH];
	COLORREF backgroundColor = RGB(255, 255, 255);
	HBITMAP  backgroundImage = nullptr;
	int backgroundmode = 0;
	int background = 0;
	int mainWidth = 800;
	int mainHeight = 600;

	int player_frame = 0;
	int enemy_frame = 0;

	HBITMAP BMPlayer = nullptr;
	HBITMAP BMPEnemy = nullptr;

	struct enemy
	{
		HWND hwnd;
		int x;
		int y;
	};

	struct GameConfig {
		int width = 800;
		int height = 600;
		int background = 0; // 0=solid, 1=image
		int backgroundMode = 0; // 0=center, 1=fill, 2=tile, 3=fit
		COLORREF bgColor = RGB(255, 255, 255);
		wchar_t bgImagePath[MAX_PATH] = { 0 };
		int highScore = 0;
	};

	std::vector<enemy> enemies;

	void UpdateMenuChecks_BG(HMENU menu, int backgroundMode);
	void create_player();
	void create_enemy();
	void StartNewGame();

	void RenderSprites(HDC hdc);

	void move_enemy();
	void move_player(int direction);

	void shoot_bullet();
	void move_bullet();

	GameConfig config;
	void LoadConfig();
	void SaveConfig();
	void SaveScore();

public:
	invaders(HINSTANCE instance);
	int run(int show_command);
};
