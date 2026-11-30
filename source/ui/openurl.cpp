// openUrl (): own file, so <windows.h> (and its min/max macros) stays out of the UI code.
#include "openurl.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#endif

namespace UptempoKick {

void openUrl (const std::string& url)
{
#if defined(_WIN32)
	const int n = MultiByteToWideChar (CP_UTF8, 0, url.c_str (), -1, nullptr, 0);
	if (n <= 0)
		return;
	std::wstring w (static_cast<size_t> (n), L'\0');
	MultiByteToWideChar (CP_UTF8, 0, url.c_str (), -1, w.data (), n);
	ShellExecuteW (nullptr, L"open", w.c_str (), nullptr, nullptr, SW_SHOWNORMAL);
#else
	(void)url;
#endif
}

} // namespace UptempoKick
