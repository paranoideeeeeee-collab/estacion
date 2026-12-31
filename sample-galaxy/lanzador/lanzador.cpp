// Sample Galaxy.exe: lo unico que hace es abrir el motor (galaxia.dll) mas nuevo que haya.
// Trae un motor de fabrica por dentro: con ese se instala, y a ese regresa si una actualizacion sale mal.
#include <windows.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <cstdio>
using Txt = std::wstring; typedef int (__cdecl *Corre) (const wchar_t* exe, const wchar_t* modulo, int modo);
static Txt variable (const wchar_t* n) { wchar_t b[2048]; const DWORD k = GetEnvironmentVariableW (n, b, 2048); return k && k < 2048 ? Txt (b) : Txt(); }
static bool hay (const Txt& f) { const DWORD a = GetFileAttributesW (f.c_str()); return a != INVALID_FILE_ATTRIBUTES && ! (a & FILE_ATTRIBUTE_DIRECTORY); }
static void crea (const Txt& d) { for (size_t i = 3; i <= d.size(); ++i) if (i == d.size() || d[i] == L'\\') CreateDirectoryW (d.substr (0, i).c_str(), nullptr); }
static Txt lee (const Txt& f) { HANDLE h = CreateFileW (f.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); if (h == INVALID_HANDLE_VALUE) return {}; char b[256] {}; DWORD n = 0; ReadFile (h, b, 255, &n, nullptr); CloseHandle (h); return Txt (b, b + n); }
static bool escribe (const Txt& f, const void* d, DWORD n) { HANDLE h = CreateFileW (f.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (h == INVALID_HANDLE_VALUE) return false; DWORD k = 0; const bool ok = WriteFile (h, d, n, &k, nullptr) && k == n; CloseHandle (h); if (! ok) DeleteFileW (f.c_str()); return ok; }
static std::vector<int> partes (const Txt& v) { std::vector<int> r; int n = 0; bool d = false; for (wchar_t c : v + L".") { if (c >= L'0' && c <= L'9') { n = n * 10 + (c - L'0'); d = true; } else if (c == L'.' && d) { r.push_back (n); n = 0; d = false; } else return {}; } return r; }
static bool igualTexto (const Txt& a, const Txt& b) { return CompareStringOrdinal (a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_EQUAL; }

static bool sacaDeFabrica (const Txt& destino)                                       // el motor que viene dentro de este exe
{
    HRSRC r = FindResourceW (nullptr, L"MOTOR", MAKEINTRESOURCEW (10)); if (! r) return false; const DWORD n = SizeofResource (nullptr, r); const void* d = LockResource (LoadResource (nullptr, r)); WIN32_FILE_ATTRIBUTE_DATA a; if (GetFileAttributesExW (destino.c_str(), GetFileExInfoStandard, &a) && a.nFileSizeLow == n) return true; return d && escribe (destino, d, n);
}
static int abre (const Txt& exe, const Txt& dll, int modo, bool& cargo) { HMODULE m = LoadLibraryW (dll.c_str()); auto f = m ? reinterpret_cast<Corre> (reinterpret_cast<void*> (GetProcAddress (m, "galaxia_corre"))) : nullptr; cargo = f != nullptr; return f ? f (exe.c_str(), dll.c_str(), modo) : -1; }

int WINAPI wWinMain (HINSTANCE, HINSTANCE, LPWSTR, int)
{
    wchar_t b[4096] {}; GetModuleFileNameW (nullptr, b, 4095); const Txt exe (b), casa = variable (L"LOCALAPPDATA") + L"\\Programs\\Sample Galaxy", mio = casa + L"\\Sample Galaxy.exe", motores = casa + L"\\motor"; int modo = igualTexto (exe, mio) ? 0 : 1;          // 0 abrir, 1 instalar, 2 quitar
    int n = 0; if (auto** a = CommandLineToArgvW (GetCommandLineW(), &n)) { for (int i = 1; i < n; ++i) { if (! wcscmp (a[i], L"--quitar")) modo = 2; if (! wcscmp (a[i], L"--espera") && i + 1 < n) if (HANDLE h = OpenProcess (SYNCHRONIZE, FALSE, (DWORD) _wtoi (a[i + 1]))) { WaitForSingleObject (h, 15000); CloseHandle (h); } } LocalFree (a); }
    if (modo == 2 && igualTexto (exe, mio))                                           // para quitar: sigue una copia desde la carpeta temporal
    {
        const Txt t = variable (L"TEMP") + L"\\Sample Galaxy quitar"; crea (t); const Txt c = t + L"\\Quitar Sample Galaxy.exe"; Txt o = L"\"" + c + L"\" --quitar --espera " + std::to_wstring (GetCurrentProcessId()); STARTUPINFOW si {}; si.cb = sizeof (si); PROCESS_INFORMATION pi {}; if (CopyFileW (exe.c_str(), c.c_str(), FALSE) && CreateProcessW (nullptr, &o[0], nullptr, nullptr, FALSE, 0, nullptr, t.c_str(), &si, &pi)) { CloseHandle (pi.hThread); CloseHandle (pi.hProcess); return 0; } MessageBoxW (nullptr, L"No pude preparar la desinstalación.", L"Sample Galaxy", MB_ICONERROR); return 1;
    }
    bool cargo = false; const Txt fabrica = L"" MOTOR_VERSION; if (modo != 0) { const Txt t = variable (L"TEMP") + L"\\Sample Galaxy " + fabrica + L" " + std::to_wstring (GetCurrentProcessId()); crea (t); const Txt d = t + L"\\galaxia.dll"; int r = -1; if (sacaDeFabrica (d)) r = abre (exe, d, modo, cargo); if (! cargo) MessageBoxW (nullptr, L"No pude preparar la instalación. Revisa que haya espacio en el disco C.", L"Sample Galaxy", MB_ICONERROR); return r; }
    // la version mas nueva que este completa y que no haya fallado dos veces al abrir
    Txt mejor; std::vector<int> vm; WIN32_FIND_DATAW w; HANDLE h = FindFirstFileW ((motores + L"\\*").c_str(), &w); if (h != INVALID_HANDLE_VALUE) { do { const Txt v = w.cFileName; const auto p = partes (v); const Txt d = motores + L"\\" + v; if (p.empty() || ! hay (d + L"\\listo") || ! hay (d + L"\\galaxia.dll")) continue; if (_wtoi (lee (d + L"\\intentos").c_str()) >= 2) continue; if (p > vm) { vm = p; mejor = v; } } while (FindNextFileW (h, &w)); FindClose (h); }
    if (! mejor.empty() && vm >= partes (fabrica)) { const Txt d = motores + L"\\" + mejor; const std::string k = std::to_string (_wtoi (lee (d + L"\\intentos").c_str()) + 1); escribe (d + L"\\intentos", k.data(), (DWORD) k.size()); const int r = abre (exe, d + L"\\galaxia.dll", modo, cargo); if (cargo) return r; }          // el motor borra "intentos" cuando ya abrio bien
    const Txt d = motores + L"\\" + fabrica; crea (d); int r = -1; if (sacaDeFabrica (d + L"\\galaxia.dll")) { escribe (d + L"\\listo", "1", 1); r = abre (exe, d + L"\\galaxia.dll", modo, cargo); } if (! cargo) MessageBoxW (nullptr, L"No pude abrir Sample Galaxy. Vuelve a instalarlo; tus favoritos están guardados aparte y no se pierden.", L"Sample Galaxy", MB_ICONERROR); return r;
}
