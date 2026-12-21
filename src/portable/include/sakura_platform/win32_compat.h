/*! @file
	@brief 非 Windows 環境 (macOS など) 向けの Win32 互換定義

	Windows 以外でも OS に依存しないコア部分 (文字コード変換・メモリ管理・
	文字列ユーティリティなど) をビルドするための最小限の型・マクロ・関数を定義する。
	GUI や OS サービスを肩代わりするものではない。

	ここに定義を足すのは「移植の足場」としての一時的な措置であり、
	最終的には sakura_core 側を OS 非依存の型へ置き換えていく方針とする。
	(docs/macos-port.md 参照)
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#ifndef SAKURA_PLATFORM_WIN32_COMPAT_H_
#define SAKURA_PLATFORM_WIN32_COMPAT_H_
#pragma once

#ifdef _WIN32
#error "win32_compat.h は Windows 以外の環境専用です。"
#endif

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cwchar>

/*
	文字型について
	Windows の wchar_t は 16bit、macOS/Linux の wchar_t は 32bit である。
	sakura_core は wchar_t の配列に UTF-16 のコード単位を格納して扱っており、
	32bit の wchar_t でも「値として UTF-16 コード単位を保持する」限りは同じ動作になる。
	sizeof(wchar_t) == 2 を前提にバイト列と相互変換している箇所だけが移植対象となる。
*/
static_assert(sizeof(wchar_t) >= 2, "wchar_t must be able to hold UTF-16 code units.");

// ---- 定数・マクロ ----
#ifndef TRUE
#define TRUE  1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#define _MAX_PATH  260
#define _MAX_DRIVE 3
#define _MAX_DIR   256
#define _MAX_FNAME 256
#define _MAX_EXT   256

#define WINAPI
#define CALLBACK
#define APIENTRY
#define __stdcall
#define __cdecl
#define __fastcall
#define __thiscall
#define __vectorcall
#define _In_
#define _In_opt_
#define _In_z_
#define _Out_
#define _Out_opt_
#define _Inout_
#define _Inout_opt_
#define _In_reads_(n)
#define _Out_writes_(n)
#define _Out_writes_z_(n)
#define _Printf_format_string_
#define _Success_(expr)

#define CONST const
#define _T(x)     L##x
#define _TEXT(x)  L##x
#define TEXT(x)   L##x
#define __T(x)    L##x

#define LOBYTE(w)   ((BYTE)(((DWORD_PTR)(w)) & 0xff))
#define HIBYTE(w)   ((BYTE)((((DWORD_PTR)(w)) >> 8) & 0xff))
#define LOWORD(l)   ((WORD)(((DWORD_PTR)(l)) & 0xffff))
#define HIWORD(l)   ((WORD)((((DWORD_PTR)(l)) >> 16) & 0xffff))
#define MAKEWORD(a, b) ((WORD)(((BYTE)(((DWORD_PTR)(a)) & 0xff)) | ((WORD)((BYTE)(((DWORD_PTR)(b)) & 0xff))) << 8))
#define MAKELONG(a, b) ((LONG)(((WORD)(((DWORD_PTR)(a)) & 0xffff)) | ((DWORD)((WORD)(((DWORD_PTR)(b)) & 0xffff))) << 16))
#define RGB(r,g,b)  ((COLORREF)(((BYTE)(r)|((WORD)((BYTE)(g))<<8))|(((DWORD)(BYTE)(b))<<16)))
#define GetRValue(rgb) (LOBYTE(rgb))
#define GetGValue(rgb) (LOBYTE(((WORD)(rgb)) >> 8))
#define GetBValue(rgb) (LOBYTE((rgb)>>16))

#define S_OK    ((HRESULT)0L)
#define S_FALSE ((HRESULT)1L)
#define E_FAIL  ((HRESULT)0x80004005L)
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr)    (((HRESULT)(hr)) < 0)

#define UNREFERENCED_PARAMETER(P) ((void)(P))

#ifndef _countof
#define _countof(a) (sizeof(a) / sizeof((a)[0]))
#endif

// ---- コードページ ----
#define CP_ACP        0
#define CP_OEMCP      1
#define CP_UTF7       65000
#define CP_UTF8       65001

// ---- 基本型 (Windows のデータモデル LLP64 に合わせる。LONG/DWORD は 32bit) ----
typedef int                 BOOL;
typedef unsigned char       BYTE;
typedef unsigned short      WORD;
typedef std::uint32_t       DWORD;
typedef std::uint64_t       DWORD64;
typedef std::uint64_t       ULONGLONG;
typedef std::int64_t        LONGLONG;
typedef std::int32_t        LONG;
typedef std::uint32_t       ULONG;
typedef int                 INT;
typedef unsigned int        UINT;
typedef short               SHORT;
typedef unsigned short      USHORT;
typedef char                CHAR;
typedef unsigned char       UCHAR;
typedef wchar_t             WCHAR;
typedef WCHAR               TCHAR;   // sakura は常に UNICODE ビルド
typedef void                VOID;
typedef float               FLOAT;
typedef std::intptr_t       INT_PTR;
typedef std::uintptr_t      UINT_PTR;
typedef std::intptr_t       LONG_PTR;
typedef std::uintptr_t      ULONG_PTR;
typedef ULONG_PTR           DWORD_PTR;
typedef ULONG_PTR           SIZE_T;
typedef LONG_PTR            SSIZE_T;
typedef UINT_PTR            WPARAM;
typedef LONG_PTR            LPARAM;
typedef LONG_PTR            LRESULT;
typedef LONG                HRESULT;
typedef DWORD               COLORREF;
typedef DWORD               LCID;
typedef WORD                LANGID;
typedef WORD                ATOM;

typedef BOOL*               LPBOOL;
typedef BYTE*               LPBYTE;
typedef BYTE*               PBYTE;
typedef WORD*               LPWORD;
typedef DWORD*              LPDWORD;
typedef DWORD*              PDWORD;
typedef LONG*               LPLONG;
typedef INT*                LPINT;
typedef UINT*               LPUINT;
typedef void*               LPVOID;
typedef void*               PVOID;
typedef const void*         LPCVOID;
typedef CHAR*               LPSTR;
typedef CHAR*               PSTR;
typedef const CHAR*         LPCSTR;
typedef const CHAR*         PCSTR;
typedef WCHAR*              LPWSTR;
typedef WCHAR*              PWSTR;
typedef const WCHAR*        LPCWSTR;
typedef const WCHAR*        PCWSTR;
typedef TCHAR*              LPTSTR;
typedef const TCHAR*        LPCTSTR;
typedef COLORREF*           LPCOLORREF;

// ---- ハンドル (中身を持たない不透明ポインター) ----
#define SAKURA_DECLARE_HANDLE(name) struct name##__ { int unused; }; typedef struct name##__* name
typedef void* HANDLE;
SAKURA_DECLARE_HANDLE(HWND);
SAKURA_DECLARE_HANDLE(HINSTANCE);
SAKURA_DECLARE_HANDLE(HDC);
SAKURA_DECLARE_HANDLE(HFONT);
SAKURA_DECLARE_HANDLE(HBITMAP);
SAKURA_DECLARE_HANDLE(HBRUSH);
SAKURA_DECLARE_HANDLE(HPEN);
SAKURA_DECLARE_HANDLE(HICON);
SAKURA_DECLARE_HANDLE(HMENU);
SAKURA_DECLARE_HANDLE(HKEY);
SAKURA_DECLARE_HANDLE(HRGN);
SAKURA_DECLARE_HANDLE(HGLOBAL_TAG);
#undef SAKURA_DECLARE_HANDLE
typedef HINSTANCE HMODULE;
typedef HANDLE    HGLOBAL;
typedef HANDLE    HLOCAL;
typedef HICON     HCURSOR;
typedef void*     HGDIOBJ;

// ---- 構造体 ----
typedef struct tagPOINT { LONG x; LONG y; } POINT, *PPOINT, *LPPOINT;
typedef struct tagSIZE  { LONG cx; LONG cy; } SIZE, *PSIZE, *LPSIZE;
typedef struct tagRECT  { LONG left; LONG top; LONG right; LONG bottom; } RECT, *PRECT, *LPRECT;
typedef const RECT*  LPCRECT;
typedef struct tagPOINTS { SHORT x; SHORT y; } POINTS;
typedef struct _FILETIME { DWORD dwLowDateTime; DWORD dwHighDateTime; } FILETIME, *PFILETIME, *LPFILETIME;
typedef struct _SYSTEMTIME {
	WORD wYear; WORD wMonth; WORD wDayOfWeek; WORD wDay;
	WORD wHour; WORD wMinute; WORD wSecond; WORD wMilliseconds;
} SYSTEMTIME, *PSYSTEMTIME, *LPSYSTEMTIME;

#define INVALID_HANDLE_VALUE ((HANDLE)(LONG_PTR)-1)
struct HACCEL__ { int unused; }; typedef struct HACCEL__* HACCEL;

// ---- フォント ----
#define LF_FACESIZE 32
typedef struct tagLOGFONTW {
	LONG lfHeight; LONG lfWidth; LONG lfEscapement; LONG lfOrientation; LONG lfWeight;
	BYTE lfItalic; BYTE lfUnderline; BYTE lfStrikeOut; BYTE lfCharSet;
	BYTE lfOutPrecision; BYTE lfClipPrecision; BYTE lfQuality; BYTE lfPitchAndFamily;
	WCHAR lfFaceName[LF_FACESIZE];
} LOGFONTW, *PLOGFONTW, *LPLOGFONTW;
typedef LOGFONTW LOGFONT;
typedef LOGFONTW* LPLOGFONT;

// ---- メッセージボックス ----
#define MB_OK               0x00000000L
#define MB_OKCANCEL         0x00000001L
#define MB_ABORTRETRYIGNORE 0x00000002L
#define MB_YESNOCANCEL      0x00000003L
#define MB_YESNO            0x00000004L
#define MB_RETRYCANCEL      0x00000005L
#define MB_ICONHAND         0x00000010L
#define MB_ICONQUESTION     0x00000020L
#define MB_ICONEXCLAMATION  0x00000030L
#define MB_ICONASTERISK     0x00000040L
#define MB_ICONERROR        MB_ICONHAND
#define MB_ICONSTOP         MB_ICONHAND
#define MB_ICONWARNING      MB_ICONEXCLAMATION
#define MB_ICONINFORMATION  MB_ICONASTERISK
#define MB_TOPMOST          0x00040000L
#define IDOK      1
#define IDCANCEL  2
#define IDABORT   3
#define IDRETRY   4
#define IDIGNORE  5
#define IDYES     6
#define IDNO      7

/*
	Win32 API の宣言

	ここで宣言した関数のうち、移植済みのものは src/portable/src 以下に実装がある。
	実装のない関数を呼ぶコードはリンクエラーになるので、
	「どこが未移植か」をリンカーが教えてくれる。
*/
// コードページ変換 (src/portable/src/codepage_iconv.cpp)
#define MAX_DEFAULTCHAR 2
#define MAX_LEADBYTES   12
typedef struct _cpinfoexW {
	UINT  MaxCharSize;
	BYTE  DefaultChar[MAX_DEFAULTCHAR];
	BYTE  LeadByte[MAX_LEADBYTES];
	WCHAR UnicodeDefaultChar;
	UINT  CodePage;
	WCHAR CodePageName[MAX_PATH];
} CPINFOEXW, *LPCPINFOEXW;
typedef CPINFOEXW CPINFOEX;
BOOL GetCPInfoExW(UINT codePage, DWORD flags, LPCPINFOEXW cpInfo);
#define GetCPInfoEx GetCPInfoExW
#define WC_COMPOSITECHECK    0x00000200
#define WC_DISCARDNS         0x00000010
#define WC_SEPCHARS          0x00000020
#define WC_DEFAULTCHAR       0x00000040
#define MB_PRECOMPOSED       0x00000001
#define MB_ERR_INVALID_CHARS 0x00000008
#define WC_NO_BEST_FIT_CHARS 0x00000400
#define WC_ERR_INVALID_CHARS 0x00000080
BOOL IsValidCodePage(UINT codePage);
int MultiByteToWideChar(UINT codePage, DWORD flags, LPCSTR src, int srcLen, LPWSTR dst, int dstLen);
int WideCharToMultiByte(UINT codePage, DWORD flags, LPCWSTR src, int srcLen, LPSTR dst, int dstLen, LPCSTR defaultChar, LPBOOL usedDefaultChar);
UINT GetACP();
UINT GetOEMCP();

// 時刻
BOOL FileTimeToSystemTime(const FILETIME* fileTime, LPSYSTEMTIME systemTime);
BOOL FileTimeToLocalFileTime(const FILETIME* fileTime, LPFILETIME localFileTime);
void GetLocalTime(LPSYSTEMTIME systemTime);
void GetSystemTime(LPSYSTEMTIME systemTime);
DWORD GetTickCount();
ULONGLONG GetTickCount64();

// エラー
#define ERROR_SUCCESS                 0L
#define ERROR_FILE_NOT_FOUND          2L
#define ERROR_ACCESS_DENIED           5L
#define ERROR_INVALID_PARAMETER       87L
#define ERROR_INSUFFICIENT_BUFFER     122L
#define ERROR_INVALID_FLAGS           1004L
#define ERROR_NO_UNICODE_TRANSLATION  1113L
DWORD GetLastError();
void SetLastError(DWORD errorCode);

// スレッド
void Sleep(DWORD milliseconds);

// モジュール
BOOL FreeLibrary(HMODULE hModule);

// GDI (src/portable/src/gdi_fallback.cpp)
// 文字幅計算に必要な最小限のみ。実際のフォントは使わず、東アジアの文字幅の規則で
// 半角/全角の幅を返す仮の実装。macOS では CoreText による実装に置き換える予定。
#define FIXED_PITCH    0x01
#define VARIABLE_PITCH 0x02
#define DEFAULT_CHARSET   1
#define SHIFTJIS_CHARSET  128
#define FW_NORMAL 400
#define FW_BOLD   700
HDC CreateCompatibleDC(HDC hdc);
BOOL DeleteDC(HDC hdc);
HFONT CreateFontIndirectW(const LOGFONTW* lf);
#define CreateFontIndirect CreateFontIndirectW
BOOL DeleteObject(HGDIOBJ ho);
HGDIOBJ SelectObject(HDC hdc, HGDIOBJ h);
int GetObjectW(HANDLE h, int size, LPVOID obj);
#define GetObject GetObjectW
BOOL GetTextExtentPoint32W(HDC hdc, LPCWSTR str, int len, LPSIZE size);
#define GetTextExtentPoint32 GetTextExtentPoint32W

// 文字列 (src/portable/src/win32_compat.cpp)
LPWSTR CharPrevW(LPCWSTR start, LPCWSTR current);
LPWSTR CharNextW(LPCWSTR current);
#define CharPrev CharPrevW
#define CharNext CharNextW

// デバッグ
void DebugBreak();
void OutputDebugStringW(LPCWSTR str);
#define OutputDebugString OutputDebugStringW

// リソース (src/portable/src/load_string.cpp)
// Windows ヘッダーと同じく、LoadString をワイド文字版の名前に置き換える。
// sakura_core の CLoadString::LoadString() はこのマクロを前提にしている。
#define LoadString LoadStringW

// UI (未移植)
int MessageBoxW(HWND hWnd, LPCWSTR text, LPCWSTR caption, UINT type);
#define MessageBox MessageBoxW

#include "sakura_platform/crt_compat.h"

#endif /* SAKURA_PLATFORM_WIN32_COMPAT_H_ */
