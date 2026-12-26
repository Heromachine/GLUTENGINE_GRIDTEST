// The game opens "./res/..." and "Grid.txt" while its globals are being built,
// so move to the program's own folder before that happens.
#include <unistd.h>
#include <climits>
#include <cstring>

__attribute__((constructor(101))) static void enterGameFolder()
{
	char path[PATH_MAX];
	ssize_t n = readlink("/proc/self/exe", path, sizeof(path) - 1);
	if (n <= 0) return;
	path[n] = 0;
	if (char *slash = strrchr(path, '/')) { *slash = 0; if (chdir(path) != 0) return; }
}
