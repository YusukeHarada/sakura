/*! @file
	@brief 非 Windows 環境向けの MSVC CRT 互換関数

	MSVC 固有の CRT 関数 (セキュア関数 *_s、大文字小文字を無視する比較、
	_snwprintf_s など) を POSIX の C ライブラリの上に実装する。

	注意: MSVC のワイド文字版 printf 系では %s が wchar_t* を意味するが、
	POSIX では char* を意味する。ここで提供する printf 系関数は
	書式を MSVC の解釈で受け取り、POSIX の書式に変換してから実行する。
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#ifndef SAKURA_PLATFORM_CRT_COMPAT_H_
#define SAKURA_PLATFORM_CRT_COMPAT_H_
#pragma once

#include <cerrno>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#include <utility>

typedef int errno_t;

#ifndef _TRUNCATE
#define _TRUNCATE ((size_t)-1)
#endif
#ifndef _HEAP_MAXREQ
#define _HEAP_MAXREQ (SIZE_MAX & ~static_cast<size_t>(0x1F))
#endif
#ifndef STRUNCATE
#define STRUNCATE 80
#endif

// ---- 文字列コピー・連結 (セキュア版) ----
errno_t strcpy_s(char* dst, size_t dstCount, const char* src) noexcept;
errno_t wcscpy_s(wchar_t* dst, size_t dstCount, const wchar_t* src) noexcept;
errno_t strncpy_s(char* dst, size_t dstCount, const char* src, size_t count) noexcept;
errno_t wcsncpy_s(wchar_t* dst, size_t dstCount, const wchar_t* src, size_t count) noexcept;
errno_t strcat_s(char* dst, size_t dstCount, const char* src) noexcept;
errno_t wcscat_s(wchar_t* dst, size_t dstCount, const wchar_t* src) noexcept;
errno_t strncat_s(char* dst, size_t dstCount, const char* src, size_t count) noexcept;
errno_t wcsncat_s(wchar_t* dst, size_t dstCount, const wchar_t* src, size_t count) noexcept;
errno_t memcpy_s(void* dst, size_t dstSize, const void* src, size_t count) noexcept;
errno_t wmemcpy_s(wchar_t* dst, size_t dstCount, const wchar_t* src, size_t count) noexcept;

template<size_t N> inline errno_t strcpy_s(char (&dst)[N], const char* src) noexcept { return strcpy_s(dst, N, src); }
template<size_t N> inline errno_t wcscpy_s(wchar_t (&dst)[N], const wchar_t* src) noexcept { return wcscpy_s(dst, N, src); }
template<size_t N> inline errno_t strcat_s(char (&dst)[N], const char* src) noexcept { return strcat_s(dst, N, src); }
template<size_t N> inline errno_t wcscat_s(wchar_t (&dst)[N], const wchar_t* src) noexcept { return wcscat_s(dst, N, src); }
template<size_t N> inline errno_t strncpy_s(char (&dst)[N], const char* src, size_t count) noexcept { return strncpy_s(dst, N, src, count); }
template<size_t N> inline errno_t wcsncpy_s(wchar_t (&dst)[N], const wchar_t* src, size_t count) noexcept { return wcsncpy_s(dst, N, src, count); }

// ---- 大文字小文字を無視する比較 (ASCII 範囲のみを畳み込む) ----
int _stricmp(const char* s1, const char* s2) noexcept;
int _strnicmp(const char* s1, const char* s2, size_t count) noexcept;
int _memicmp(const void* p1, const void* p2, size_t count) noexcept;
int _wcsicmp(const wchar_t* s1, const wchar_t* s2) noexcept;
int _wcsnicmp(const wchar_t* s1, const wchar_t* s2, size_t count) noexcept;

// ---- 変換 ----
long _wtol(const wchar_t* str) noexcept;
int _wtoi(const wchar_t* str) noexcept;
long long _wtoi64(const wchar_t* str) noexcept;
wchar_t* _wcsdup(const wchar_t* str) noexcept;
char* _strdup(const char* str) noexcept;
wchar_t* _wcslwr(wchar_t* str) noexcept;
wchar_t* _wcsupr(wchar_t* str) noexcept;

inline unsigned short _byteswap_ushort(unsigned short v) noexcept { return __builtin_bswap16(v); }
inline unsigned long  _byteswap_ulong (unsigned long  v) noexcept { return __builtin_bswap32(static_cast<uint32_t>(v)); }
inline unsigned long long _byteswap_uint64(unsigned long long v) noexcept { return __builtin_bswap64(v); }

// ---- マルチバイト (日本語) ----
/*
	MSVC のロケール付き関数のうち、Shift_JIS と JIS の相互変換だけを提供する。
	sakura は日本語ロケール固定で呼び出すため、ロケールは無視して
	コードページ 932 の規則で計算する。
*/
typedef struct sakura_locale_tag* _locale_t;
_locale_t _create_locale(int category, const char* locale) noexcept;
void _free_locale(_locale_t locale) noexcept;
unsigned int _mbcjmstojis_l(unsigned int c, _locale_t locale) noexcept;
unsigned int _mbcjistojms_l(unsigned int c, _locale_t locale) noexcept;

// ---- printf 系 (MSVC の書式解釈) ----
int _vsnprintf_s(char* buf, size_t bufCount, size_t maxCount, const char* format, va_list args) noexcept;
int _vsnwprintf_s(wchar_t* buf, size_t bufCount, size_t maxCount, const wchar_t* format, va_list args) noexcept;
template<size_t N> inline int _vsnwprintf_s(wchar_t (&buf)[N], size_t maxCount, const wchar_t* format, va_list args) noexcept { return _vsnwprintf_s(buf, N, maxCount, format, args); }
template<size_t N> inline int _vsnprintf_s(char (&buf)[N], size_t maxCount, const char* format, va_list args) noexcept { return _vsnprintf_s(buf, N, maxCount, format, args); }
int _snprintf_s(char* buf, size_t bufCount, size_t maxCount, const char* format, ...) noexcept;
int _snwprintf_s(wchar_t* buf, size_t bufCount, size_t maxCount, const wchar_t* format, ...) noexcept;
int swprintf_s(wchar_t* buf, size_t bufCount, const wchar_t* format, ...) noexcept;
int sprintf_s(char* buf, size_t bufCount, const char* format, ...) noexcept;
template<size_t N, typename... Args> inline int swprintf_s(wchar_t (&buf)[N], const wchar_t* format, Args&&... args) noexcept { return swprintf_s(buf, N, format, std::forward<Args>(args)...); }
template<size_t N, typename... Args> inline int sprintf_s(char (&buf)[N], const char* format, Args&&... args) noexcept { return sprintf_s(buf, N, format, std::forward<Args>(args)...); }
int _vswprintf(wchar_t* buf, const wchar_t* format, va_list args) noexcept;
int vswprintf_s(wchar_t* buf, size_t bufCount, const wchar_t* format, va_list args) noexcept;
int vsprintf_s(char* buf, size_t bufCount, const char* format, va_list args) noexcept;
template<size_t N> inline int vswprintf_s(wchar_t (&buf)[N], const wchar_t* format, va_list args) noexcept { return vswprintf_s(buf, N, format, args); }
template<size_t N> inline int vsprintf_s(char (&buf)[N], const char* format, va_list args) noexcept { return vsprintf_s(buf, N, format, args); }
int _vscprintf(const char* format, va_list args) noexcept;
int _vscwprintf(const wchar_t* format, va_list args) noexcept;

namespace sakura::platform {

/*!
	MSVC 解釈のワイド文字 printf 書式を POSIX 解釈に変換する。

	%s → %ls, %c → %lc, %S / %hs → %s, %C / %hc → %c,
	%I64d → %lld, %I32d → %d, %Id → %zd のように置き換える。
 */
std::wstring ConvertWideFormatToPosix(const wchar_t* format);

/*!
	MSVC 解釈のマルチバイト printf 書式を POSIX 解釈に変換する。

	%S → %ls, %C → %lc, %I64d → %lld などを置き換える。
 */
std::string ConvertNarrowFormatToPosix(const char* format);

} // namespace sakura::platform

#endif /* SAKURA_PLATFORM_CRT_COMPAT_H_ */
