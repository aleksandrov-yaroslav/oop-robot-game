#ifdef _WIN32
#include <windows.h>
#endif
#include "core/Application.h"

int main() {
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);
#endif

	Application app;
	app.run();
	return 0;
}
