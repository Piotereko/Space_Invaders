#include <Windows.h>
#include "Space_invaders.h"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int show_command)
{
	invaders app{ instance };
	return app.run(show_command);
}