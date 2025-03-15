#pragma once
#include <Windows.h>
#include <string>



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
	HWND create_window(DWORD style);

	HINSTANCE m_instance;
	HWND m_main;
	HWND h_player;
	HWND h_enemy;
	HWND h_bullet;
	int player_x;
	int enemy_x;
	int enemy_direction =1;

	void create_player();
	void create_enemy();

	void move_enemy();
	void move_player(int direction);

	void shoot_bullet();
	

public:
	invaders(HINSTANCE instance);
	int run(int show_command);
};
