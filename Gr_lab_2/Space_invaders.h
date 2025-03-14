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
	HWND create_window(DWORD style, HWND parent = nullptr,
		DWORD ex_style = 0);
	HINSTANCE m_instance;
	HWND m_main;

	void update_transparency();
	

public:
	invaders(HINSTANCE instance);
	int run(int show_command);
};
