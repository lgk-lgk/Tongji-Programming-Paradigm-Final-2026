#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <filesystem>
#include <iterator>

#include "AppDelegate.h"

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
  wchar_t executable[MAX_PATH]{};
  const DWORD capacity = static_cast<DWORD>(std::size(executable));
  const DWORD length = GetModuleFileNameW(nullptr, executable, capacity);
  if (length == 0 || length >= capacity) {
    MessageBoxW(nullptr, L"Use a shorter path for the executable folder.",
                L"CocosEnvironmentTest", MB_OK | MB_ICONERROR);
    return 1;
  }

  const auto directory = std::filesystem::path(executable).parent_path();
  if (!SetCurrentDirectoryW(directory.c_str()) ||
      GetFileAttributesW(L"Resources\\heading.txt") == INVALID_FILE_ATTRIBUTES) {
    MessageBoxW(nullptr, L"Keep Resources\\heading.txt next to the application.",
                L"CocosEnvironmentTest", MB_OK | MB_ICONERROR);
    return 1;
  }

  AppDelegate app;
  return cocos2d::Application::getInstance()->run();
}