/*! @file
	@brief 非 Windows 環境向けの MSVC CRT 互換関数の実装
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#include "sakura_platform/crt_compat.h"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cwctype>
#include <vector>

namespace {

template<typename C>
constexpr C ToLowerAscii(C c) noexcept
{
	return (C('A') <= c && c <= C('Z')) ? C(c - C('A') + C('a')) : c;
}

template<typename C>
constexpr C ToUpperAscii(C c) noexcept
{
	return (C('a') <= c && c <= C('z')) ? C(c - C('a') + C('A')) : c;
}

template<typename C>
size_t StrLen(const C* s) noexcept
{
	size_t n = 0;
	while (s[n]) ++n;
	return n;
}

/*!
	strncpy_s / wcsncpy_s 共通実装 (MSVC の仕様に準拠)

	- count == _TRUNCATE のとき、入りきらない分は切り詰めて STRUNCATE を返す。
	- それ以外で入りきらないときは dst を空にして ERANGE を返す。
 */
template<typename C>
errno_t StrNCpyS(C* dst, size_t dstCount, const C* src, size_t count) noexcept
{
	if (!dst || dstCount == 0) return EINVAL;
	if (!src) { dst[0] = C(0); return count == 0 ? 0 : EINVAL; }

	size_t srcLen = 0;
	while (srcLen < count && src[srcLen]) ++srcLen;

	if (srcLen < dstCount) {
		std::copy_n(src, srcLen, dst);
		dst[srcLen] = C(0);
		return 0;
	}
	if (count == _TRUNCATE) {
		std::copy_n(src, dstCount - 1, dst);
		dst[dstCount - 1] = C(0);
		return STRUNCATE;
	}
	dst[0] = C(0);
	return ERANGE;
}

template<typename C>
errno_t StrNCatS(C* dst, size_t dstCount, const C* src, size_t count) noexcept
{
	if (!dst || dstCount == 0) return EINVAL;
	size_t dstLen = 0;
	while (dstLen < dstCount && dst[dstLen]) ++dstLen;
	if (dstLen == dstCount) { dst[0] = C(0); return EINVAL; }
	const errno_t ret = StrNCpyS(dst + dstLen, dstCount - dstLen, src, count);
	if (ret == ERANGE) dst[0] = C(0);
	return ret;
}

template<typename C>
int StrNICmp(const C* s1, const C* s2, size_t count) noexcept
{
	for (size_t i = 0; i < count; ++i) {
		const auto c1 = ToLowerAscii(s1[i]);
		const auto c2 = ToLowerAscii(s2[i]);
		if (c1 != c2) {
			using U = std::make_unsigned_t<C>;
			return static_cast<U>(c1) < static_cast<U>(c2) ? -1 : 1;
		}
		if (c1 == C(0)) break;
	}
	return 0;
}

/*!
	MSVC 解釈の printf 書式を POSIX 解釈へ変換する共通実装

	@param wide  ワイド文字版 printf の書式なら true
 */
template<typename C>
std::basic_string<C> ConvertFormat(const C* format, bool wide)
{
	std::basic_string<C> out;
	if (!format) return out;

	const C* p = format;
	while (*p) {
		if (*p != C('%')) { out.push_back(*p++); continue; }

		out.push_back(*p++);
		if (*p == C('%')) { out.push_back(*p++); continue; }

		// フラグ・幅・精度
		while (*p == C('-') || *p == C('+') || *p == C(' ') || *p == C('#') || *p == C('0')) {
			out.push_back(*p++);
		}
		while (*p && ((C('0') <= *p && *p <= C('9')) || *p == C('*') || *p == C('.'))) {
			out.push_back(*p++);
		}

		// サイズ指定子
		enum class Size { None, Short, Long, LongLong, SizeT } size = Size::None;
		std::basic_string<C> sizeText;
		if (*p == C('I')) {
			if (p[1] == C('6') && p[2] == C('4')) { size = Size::LongLong; p += 3; }
			else if (p[1] == C('3') && p[2] == C('2')) { size = Size::None; p += 3; }
			else { size = Size::SizeT; p += 1; }
		} else if (*p == C('h')) {
			if (p[1] == C('h')) { sizeText.push_back(*p++); }
			sizeText.push_back(*p++);
			size = Size::Short;
		} else if (*p == C('l')) {
			sizeText.push_back(*p++);
			if (*p == C('l')) { sizeText.push_back(*p++); size = Size::LongLong; }
			else size = Size::Long;
		} else if (*p == C('w')) {
			p++;
			size = Size::Long;
			sizeText.push_back(C('l'));
		} else if (*p == C('z') || *p == C('j') || *p == C('t') || *p == C('L') || *p == C('q')) {
			sizeText.push_back(*p++);
		}

		const C conv = *p;
		if (!conv) { out += sizeText; break; }
		p++;

		switch (conv) {
		case C('s'):
		case C('c'):
			if (size == Size::Short) {
				out.push_back(conv);           // 常にマルチバイト
			} else if (size == Size::Long) {
				out.push_back(C('l'));
				out.push_back(conv);           // 常にワイド
			} else if (wide) {
				out.push_back(C('l'));
				out.push_back(conv);           // ワイド版の既定はワイド
			} else {
				out.push_back(conv);
			}
			break;
		case C('S'):
		case C('C'):
			// 「反対側」の文字型を表す MSVC 拡張
			if (size == Size::Long || !wide) {
				out.push_back(C('l'));
			}
			out.push_back(conv == C('S') ? C('s') : C('c'));
			break;
		default:
			if (size == Size::LongLong) {
				out.push_back(C('l'));
				out.push_back(C('l'));
			} else if (size == Size::SizeT) {
				out.push_back(C('z'));
			} else {
				out += sizeText;
			}
			out.push_back(conv);
			break;
		}
	}
	return out;
}

} // namespace

namespace sakura::platform {

std::wstring ConvertWideFormatToPosix(const wchar_t* format)
{
	return ConvertFormat<wchar_t>(format, true);
}

std::string ConvertNarrowFormatToPosix(const char* format)
{
	return ConvertFormat<char>(format, false);
}

} // namespace sakura::platform

errno_t strcpy_s(char* dst, size_t dstCount, const char* src) noexcept { return StrNCpyS(dst, dstCount, src, src ? StrLen(src) : 0); }
errno_t wcscpy_s(wchar_t* dst, size_t dstCount, const wchar_t* src) noexcept { return StrNCpyS(dst, dstCount, src, src ? StrLen(src) : 0); }
errno_t strncpy_s(char* dst, size_t dstCount, const char* src, size_t count) noexcept { return StrNCpyS(dst, dstCount, src, count); }
errno_t wcsncpy_s(wchar_t* dst, size_t dstCount, const wchar_t* src, size_t count) noexcept { return StrNCpyS(dst, dstCount, src, count); }
errno_t strcat_s(char* dst, size_t dstCount, const char* src) noexcept { return StrNCatS(dst, dstCount, src, src ? StrLen(src) : 0); }
errno_t wcscat_s(wchar_t* dst, size_t dstCount, const wchar_t* src) noexcept { return StrNCatS(dst, dstCount, src, src ? StrLen(src) : 0); }
errno_t strncat_s(char* dst, size_t dstCount, const char* src, size_t count) noexcept { return StrNCatS(dst, dstCount, src, count); }
errno_t wcsncat_s(wchar_t* dst, size_t dstCount, const wchar_t* src, size_t count) noexcept { return StrNCatS(dst, dstCount, src, count); }

errno_t memcpy_s(void* dst, size_t dstSize, const void* src, size_t count) noexcept
{
	if (count == 0) return 0;
	if (!dst) return EINVAL;
	if (!src || dstSize < count) { std::memset(dst, 0, dstSize); return src ? ERANGE : EINVAL; }
	std::memcpy(dst, src, count);
	return 0;
}

errno_t wmemcpy_s(wchar_t* dst, size_t dstCount, const wchar_t* src, size_t count) noexcept
{
	return memcpy_s(dst, dstCount * sizeof(wchar_t), src, count * sizeof(wchar_t));
}

int _stricmp(const char* s1, const char* s2) noexcept { return StrNICmp(s1, s2, SIZE_MAX); }
int _strnicmp(const char* s1, const char* s2, size_t count) noexcept { return StrNICmp(s1, s2, count); }
int _wcsicmp(const wchar_t* s1, const wchar_t* s2) noexcept { return StrNICmp(s1, s2, SIZE_MAX); }
int _wcsnicmp(const wchar_t* s1, const wchar_t* s2, size_t count) noexcept { return StrNICmp(s1, s2, count); }

int _memicmp(const void* p1, const void* p2, size_t count) noexcept
{
	const auto* a = static_cast<const unsigned char*>(p1);
	const auto* b = static_cast<const unsigned char*>(p2);
	for (size_t i = 0; i < count; ++i) {
		const auto c1 = ToLowerAscii(a[i]);
		const auto c2 = ToLowerAscii(b[i]);
		if (c1 != c2) return c1 < c2 ? -1 : 1;
	}
	return 0;
}

long _wtol(const wchar_t* str) noexcept { return std::wcstol(str, nullptr, 10); }
int _wtoi(const wchar_t* str) noexcept { return static_cast<int>(std::wcstol(str, nullptr, 10)); }
long long _wtoi64(const wchar_t* str) noexcept { return std::wcstoll(str, nullptr, 10); }

wchar_t* _wcsdup(const wchar_t* str) noexcept
{
	if (!str) return nullptr;
	const size_t n = StrLen(str) + 1;
	auto* p = static_cast<wchar_t*>(std::malloc(n * sizeof(wchar_t)));
	if (p) std::copy_n(str, n, p);
	return p;
}

char* _strdup(const char* str) noexcept { return str ? ::strdup(str) : nullptr; }

wchar_t* _wcslwr(wchar_t* str) noexcept
{
	for (wchar_t* p = str; p && *p; ++p) *p = static_cast<wchar_t>(std::towlower(static_cast<wint_t>(*p)));
	return str;
}

wchar_t* _wcsupr(wchar_t* str) noexcept
{
	for (wchar_t* p = str; p && *p; ++p) *p = static_cast<wchar_t>(std::towupper(static_cast<wint_t>(*p)));
	return str;
}

int _vsnprintf_s(char* buf, size_t bufCount, size_t maxCount, const char* format, va_list args) noexcept
{
	if (!buf || bufCount == 0 || !format) return -1;
	const auto fmt = sakura::platform::ConvertNarrowFormatToPosix(format);
	const size_t limit = (maxCount == _TRUNCATE) ? bufCount : std::min(bufCount, maxCount + 1);
	va_list copy;
	va_copy(copy, args);
	const int ret = std::vsnprintf(buf, limit, fmt.c_str(), copy);
	va_end(copy);
	if (ret < 0) { buf[0] = '\0'; return -1; }
	if (static_cast<size_t>(ret) >= limit) {
		if (maxCount != _TRUNCATE && limit == bufCount) { buf[0] = '\0'; }
		return -1;
	}
	return ret;
}

int _vsnwprintf_s(wchar_t* buf, size_t bufCount, size_t maxCount, const wchar_t* format, va_list args) noexcept
{
	if (!buf || bufCount == 0 || !format) return -1;
	const auto fmt = sakura::platform::ConvertWideFormatToPosix(format);
	const size_t limit = (maxCount == _TRUNCATE) ? bufCount : std::min(bufCount, maxCount + 1);
	va_list copy;
	va_copy(copy, args);
	const int ret = std::vswprintf(buf, limit, fmt.c_str(), copy);
	va_end(copy);
	if (ret < 0) {
		// POSIX の vswprintf は切り詰め時に -1 を返す。内容は保証されないので終端だけは付けておく。
		buf[limit - 1] = L'\0';
		if (maxCount != _TRUNCATE) buf[0] = L'\0';
		return -1;
	}
	return ret;
}

int _snprintf_s(char* buf, size_t bufCount, size_t maxCount, const char* format, ...) noexcept
{
	va_list args;
	va_start(args, format);
	const int ret = _vsnprintf_s(buf, bufCount, maxCount, format, args);
	va_end(args);
	return ret;
}

int _snwprintf_s(wchar_t* buf, size_t bufCount, size_t maxCount, const wchar_t* format, ...) noexcept
{
	va_list args;
	va_start(args, format);
	const int ret = _vsnwprintf_s(buf, bufCount, maxCount, format, args);
	va_end(args);
	return ret;
}

int _vscprintf(const char* format, va_list args) noexcept
{
	const auto fmt = sakura::platform::ConvertNarrowFormatToPosix(format);
	va_list copy;
	va_copy(copy, args);
	const int ret = std::vsnprintf(nullptr, 0, fmt.c_str(), copy);
	va_end(copy);
	return ret;
}

int _vscwprintf(const wchar_t* format, va_list args) noexcept
{
	// vswprintf は必要文字数を返さないので、バッファを広げながら試す。
	const auto fmt = sakura::platform::ConvertWideFormatToPosix(format);
	for (size_t size = 256; size <= (size_t(1) << 26); size *= 2) {
		std::vector<wchar_t> buf(size);
		va_list copy;
		va_copy(copy, args);
		const int ret = std::vswprintf(buf.data(), size, fmt.c_str(), copy);
		va_end(copy);
		if (ret >= 0) return ret;
	}
	return -1;
}

int _vswprintf(wchar_t* buf, const wchar_t* format, va_list args) noexcept
{
	// 書き込み先のサイズが不明な旧 API。十分大きいと仮定する。
	const auto fmt = sakura::platform::ConvertWideFormatToPosix(format);
	va_list copy;
	va_copy(copy, args);
	const int ret = std::vswprintf(buf, INT_MAX / sizeof(wchar_t), fmt.c_str(), copy);
	va_end(copy);
	return ret;
}

int vswprintf_s(wchar_t* buf, size_t bufCount, const wchar_t* format, va_list args) noexcept
{
	return _vsnwprintf_s(buf, bufCount, _TRUNCATE, format, args);
}

int vsprintf_s(char* buf, size_t bufCount, const char* format, va_list args) noexcept
{
	return _vsnprintf_s(buf, bufCount, _TRUNCATE, format, args);
}

// ---- Shift_JIS ⇔ JIS ----

namespace {
struct sakura_locale_dummy {};
sakura_locale_dummy g_dummyLocale;
} // namespace

_locale_t _create_locale([[maybe_unused]] int category, [[maybe_unused]] const char* locale) noexcept
{
	return reinterpret_cast<_locale_t>(&g_dummyLocale);
}

void _free_locale([[maybe_unused]] _locale_t locale) noexcept
{
}

/*!
	Shift_JIS の 2 バイト文字を JIS X 0208 のコードに変換する。

	MSVC の _mbcjmstojis と同じく、変換できない場合は 0 を返す。
	対象は第 1 バイト 0x81～0x9F, 0xE0～0xFC、第 2 バイト 0x40～0x7E, 0x80～0xFC。
	結果が JIS の範囲 (0x2121～0x7E7E) を超えるもの (IBM 拡張文字など) も 0 を返す。
 */
unsigned int _mbcjmstojis_l(unsigned int c, [[maybe_unused]] _locale_t locale) noexcept
{
	unsigned int hi = (c >> 8) & 0xFF;
	unsigned int lo = c & 0xFF;
	const bool leadOk = (0x81 <= hi && hi <= 0x9F) || (0xE0 <= hi && hi <= 0xFC);
	const bool trailOk = (0x40 <= lo && lo <= 0x7E) || (0x80 <= lo && lo <= 0xFC);
	if (c > 0xFFFF || !leadOk || !trailOk) return 0;

	hi -= (hi <= 0x9F) ? 0x71 : 0xB1;
	hi = hi * 2 + 1;
	if (lo > 0x7F) lo -= 1;
	if (lo >= 0x9E) {
		lo -= 0x7D;
		hi += 1;
	} else {
		lo -= 0x1F;
	}
	if (hi < 0x21 || 0x7E < hi || lo < 0x21 || 0x7E < lo) return 0;
	return (hi << 8) | lo;
}

/*!
	JIS X 0208 のコードを Shift_JIS に変換する。

	MSVC の _mbcjistojms と同じく、変換できない場合は 0 を返す。
 */
unsigned int _mbcjistojms_l(unsigned int c, [[maybe_unused]] _locale_t locale) noexcept
{
	unsigned int hi = (c >> 8) & 0xFF;
	unsigned int lo = c & 0xFF;
	if (c > 0xFFFF || hi < 0x21 || 0x7E < hi || lo < 0x21 || 0x7E < lo) return 0;

	if (hi & 1) {
		lo += (lo <= 0x5F) ? 0x1F : 0x20;
	} else {
		lo += 0x7E;
	}
	hi = ((hi + 1) >> 1) + ((hi <= 0x5E) ? 0x70 : 0xB0);
	return (hi << 8) | lo;
}

int swprintf_s(wchar_t* buf, size_t bufCount, const wchar_t* format, ...) noexcept
{
	va_list args;
	va_start(args, format);
	const int ret = _vsnwprintf_s(buf, bufCount, _TRUNCATE, format, args);
	va_end(args);
	return ret;
}

int sprintf_s(char* buf, size_t bufCount, const char* format, ...) noexcept
{
	va_list args;
	va_start(args, format);
	const int ret = _vsnprintf_s(buf, bufCount, _TRUNCATE, format, args);
	va_end(args);
	return ret;
}
