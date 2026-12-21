/*! @file
	@brief Win32 API 代替実装のテスト
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#include "StdAfx.h"
#include "sakura_platform/win32_compat.h"

#include <gmock/gmock.h>

using ::testing::ElementsAre;
using ::testing::StrEq;

namespace {

std::wstring MbToWide(UINT cp, std::string_view src, DWORD flags = 0)
{
	const int n = ::MultiByteToWideChar(cp, flags, src.data(), static_cast<int>(src.size()), nullptr, 0);
	std::wstring out(static_cast<size_t>(std::max(n, 0)), L'\0');
	if (n > 0) ::MultiByteToWideChar(cp, flags, src.data(), static_cast<int>(src.size()), out.data(), n);
	return out;
}

std::string WideToMb(UINT cp, std::wstring_view src, BOOL* usedDefault = nullptr)
{
	const int n = ::WideCharToMultiByte(cp, 0, src.data(), static_cast<int>(src.size()), nullptr, 0, nullptr, nullptr);
	std::string out(static_cast<size_t>(std::max(n, 0)), '\0');
	if (n > 0) ::WideCharToMultiByte(cp, 0, src.data(), static_cast<int>(src.size()), out.data(), n, nullptr, usedDefault);
	return out;
}

} // namespace

TEST(CodePage, IsValidCodePage)
{
	EXPECT_TRUE(::IsValidCodePage(932));
	EXPECT_TRUE(::IsValidCodePage(CP_UTF8));
	EXPECT_TRUE(::IsValidCodePage(1252));
	EXPECT_FALSE(::IsValidCodePage(12345));
}

TEST(CodePage, ShiftJisRoundTrip)
{
	const std::string sjis = "\x93\xfa\x96\x7b\x8c\xea";	// 日本語
	EXPECT_THAT(MbToWide(932, sjis), StrEq(L"日本語"));
	EXPECT_EQ(sjis, WideToMb(932, L"日本語"));
}

TEST(CodePage, Cp932VendorExtensions)
{
	// ①(NEC 特殊文字) と ～(全角チルダ) が CP932 の対応表どおりに変換されること
	EXPECT_THAT(MbToWide(932, "\x87\x40\x81\x60"), StrEq(L"①～"));
}

TEST(CodePage, Utf8SupplementaryCharacterBecomesSurrogatePair)
{
	// 𠮷 (U+20BB7) は UTF-16 のサロゲートペアになる
	const auto w = MbToWide(CP_UTF8, "\xf0\xa0\xae\xb7");
	ASSERT_EQ(2u, w.size());
	EXPECT_EQ(0xD842, static_cast<int>(w[0]));
	EXPECT_EQ(0xDFB7, static_cast<int>(w[1]));
	EXPECT_EQ("\xf0\xa0\xae\xb7", WideToMb(CP_UTF8, w));
}

TEST(CodePage, NullTerminatedInputIncludesTerminator)
{
	wchar_t buf[8]{};
	EXPECT_EQ(4, ::MultiByteToWideChar(CP_UTF8, 0, "abc", -1, buf, 8));
	EXPECT_THAT(buf, StrEq(L"abc"));
}

TEST(CodePage, InsufficientBuffer)
{
	wchar_t buf[2]{};
	EXPECT_EQ(0, ::MultiByteToWideChar(CP_UTF8, 0, "abc", 3, buf, 2));
	EXPECT_EQ(static_cast<DWORD>(ERROR_INSUFFICIENT_BUFFER), ::GetLastError());
}

TEST(CodePage, InvalidBytes)
{
	// 既定では U+FFFD に置き換える
	EXPECT_THAT(MbToWide(CP_UTF8, "a\xff" "b"), StrEq(L"a\xfffd" L"b"));
	// MB_ERR_INVALID_CHARS 指定時は失敗する
	EXPECT_THAT(MbToWide(CP_UTF8, "a\xff" "b", MB_ERR_INVALID_CHARS), StrEq(L""));
	EXPECT_EQ(static_cast<DWORD>(ERROR_NO_UNICODE_TRANSLATION), ::GetLastError());
}

TEST(CodePage, UnmappableCharacterUsesDefaultChar)
{
	BOOL usedDefault = FALSE;
	EXPECT_EQ("a?b", WideToMb(932, L"a\u00e9b", &usedDefault));	// é は CP932 にない
	EXPECT_TRUE(usedDefault);
}

TEST(CodePageInfo, KnownCodePage)
{
	CPINFOEXW info{};
	ASSERT_TRUE(::GetCPInfoExW(932, 0, &info));
	EXPECT_EQ(932u, info.CodePage);
	EXPECT_EQ(2u, info.MaxCharSize);
	EXPECT_THAT(info.CodePageName, StrEq(L"932 (CP932)"));
}

TEST(Time, FileTimeToSystemTime)
{
	// 2000-01-01 00:00:00.123 UTC (土曜日)
	const std::uint64_t ticks = 125911584000000000ULL + 1230000ULL;
	const FILETIME ft{ static_cast<DWORD>(ticks & 0xFFFFFFFF), static_cast<DWORD>(ticks >> 32) };
	SYSTEMTIME st{};
	ASSERT_TRUE(::FileTimeToSystemTime(&ft, &st));
	EXPECT_EQ(2000, st.wYear);
	EXPECT_EQ(1, st.wMonth);
	EXPECT_EQ(1, st.wDay);
	EXPECT_EQ(6, st.wDayOfWeek);
	EXPECT_EQ(0, st.wHour);
	EXPECT_EQ(0, st.wMinute);
	EXPECT_EQ(0, st.wSecond);
	EXPECT_EQ(123, st.wMilliseconds);
}

TEST(Time, LeapDay)
{
	// 2024-02-29 12:34:56 UTC
	const std::uint64_t ticks = (1709210096ULL * 10000000ULL) + 116444736000000000ULL;
	const FILETIME ft{ static_cast<DWORD>(ticks & 0xFFFFFFFF), static_cast<DWORD>(ticks >> 32) };
	SYSTEMTIME st{};
	ASSERT_TRUE(::FileTimeToSystemTime(&ft, &st));
	EXPECT_EQ(2024, st.wYear);
	EXPECT_EQ(2, st.wMonth);
	EXPECT_EQ(29, st.wDay);
	EXPECT_EQ(4, st.wDayOfWeek);
	EXPECT_EQ(12, st.wHour);
	EXPECT_EQ(34, st.wMinute);
	EXPECT_EQ(56, st.wSecond);
}

TEST(String, CharPrevAndNextSkipSurrogatePairs)
{
	const wchar_t text[] = { L'a', static_cast<wchar_t>(0xD842), static_cast<wchar_t>(0xDFB7), L'b', L'\0' };
	EXPECT_EQ(&text[1], ::CharPrevW(text, &text[3]));
	EXPECT_EQ(&text[0], ::CharPrevW(text, &text[1]));
	EXPECT_EQ(&text[0], ::CharPrevW(text, &text[0]));
	EXPECT_EQ(&text[3], ::CharNextW(&text[1]));
	EXPECT_EQ(&text[4], ::CharNextW(&text[3]));
}

TEST(MessageBoxCompat, AnswersNegativelyWithoutGui)
{
	EXPECT_EQ(IDOK, ::MessageBoxW(nullptr, L"text", L"caption", MB_OK));
	EXPECT_EQ(IDNO, ::MessageBoxW(nullptr, L"text", L"caption", MB_YESNO | MB_ICONQUESTION));
	EXPECT_EQ(IDCANCEL, ::MessageBoxW(nullptr, L"text", L"caption", MB_YESNOCANCEL));
	EXPECT_EQ(IDCANCEL, ::MessageBoxW(nullptr, L"text", L"caption", MB_OKCANCEL));
}

TEST(LastError, IsThreadLocal)
{
	::SetLastError(123);
	std::thread([] {
		EXPECT_EQ(0u, ::GetLastError());
		::SetLastError(456);
	}).join();
	EXPECT_EQ(123u, ::GetLastError());
}

TEST(Gdi, TextExtentUsesEastAsianWidth)
{
	LOGFONTW lf{};
	lf.lfHeight = -16;
	const HDC hdc = ::CreateCompatibleDC(nullptr);
	const HFONT hFont = ::CreateFontIndirectW(&lf);
	ASSERT_NE(nullptr, hdc);
	ASSERT_NE(nullptr, hFont);
	const HGDIOBJ old = ::SelectObject(hdc, hFont);

	SIZE size{};
	ASSERT_TRUE(::GetTextExtentPoint32W(hdc, L"a", 1, &size));
	EXPECT_EQ(8, size.cx);
	EXPECT_EQ(16, size.cy);
	ASSERT_TRUE(::GetTextExtentPoint32W(hdc, L"あ", 1, &size));
	EXPECT_EQ(16, size.cx);
	ASSERT_TRUE(::GetTextExtentPoint32W(hdc, L"aあｱ", 3, &size));
	EXPECT_EQ(32, size.cx);

	LOGFONTW got{};
	EXPECT_EQ(static_cast<int>(sizeof(LOGFONTW)), ::GetObjectW(hFont, sizeof(LOGFONTW), &got));
	EXPECT_EQ(-16, got.lfHeight);

	::SelectObject(hdc, old);
	EXPECT_TRUE(::DeleteObject(hFont));
	EXPECT_TRUE(::DeleteDC(hdc));
	// 解放済みのハンドルは無効
	EXPECT_FALSE(::DeleteDC(hdc));
}
