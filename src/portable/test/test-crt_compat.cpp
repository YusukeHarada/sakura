/*! @file
	@brief MSVC CRT 互換関数のテスト
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#include "StdAfx.h"
#include "sakura_platform/crt_compat.h"

#include <gmock/gmock.h>

using ::testing::StrEq;
using sakura::platform::ConvertNarrowFormatToPosix;
using sakura::platform::ConvertWideFormatToPosix;

TEST(ConvertWideFormatToPosix, StringAndCharDefaultToWide)
{
	EXPECT_THAT(ConvertWideFormatToPosix(L"%s:%c"), StrEq(L"%ls:%lc"));
}

TEST(ConvertWideFormatToPosix, ExplicitSizePrefixes)
{
	EXPECT_THAT(ConvertWideFormatToPosix(L"%hs %ls %hc %lc %ws"), StrEq(L"%s %ls %c %lc %ls"));
}

TEST(ConvertWideFormatToPosix, OppositeCaseMeansNarrow)
{
	EXPECT_THAT(ConvertWideFormatToPosix(L"%S %C"), StrEq(L"%s %c"));
}

TEST(ConvertWideFormatToPosix, FlagsWidthPrecisionAreKept)
{
	EXPECT_THAT(ConvertWideFormatToPosix(L"[%-10.3s][%08.2f][%*d][%%s]"), StrEq(L"[%-10.3ls][%08.2f][%*d][%%s]"));
}

TEST(ConvertWideFormatToPosix, MsvcIntegerSizes)
{
	EXPECT_THAT(ConvertWideFormatToPosix(L"%I64d %I64u %I32d %Iu %lld %zu"), StrEq(L"%lld %llu %d %zu %lld %zu"));
}

TEST(ConvertNarrowFormatToPosix, Basic)
{
	EXPECT_THAT(ConvertNarrowFormatToPosix("%s %S %C %ls %I64x"), StrEq("%s %ls %lc %ls %llx"));
}

TEST(SnwprintfS, FormatsWideStringWithPercentS)
{
	wchar_t buf[64];
	const int n = _snwprintf_s(buf, std::size(buf), _TRUNCATE, L"%s=%d (%c)", L"値", 42, L'あ');
	EXPECT_EQ(8, n);
	EXPECT_THAT(buf, StrEq(L"値=42 (あ)"));
}

TEST(SnwprintfS, TruncatesAndTerminates)
{
	wchar_t buf[5];
	const int n = _snwprintf_s(buf, std::size(buf), _TRUNCATE, L"%s", L"abcdefgh");
	EXPECT_EQ(-1, n);
	EXPECT_THAT(buf, StrEq(L"abcd"));
}

TEST(SnprintfS, NarrowWithWideArgument)
{
	char buf[32];
	const int n = _snprintf_s(buf, std::size(buf), _TRUNCATE, "%s/%S", "abc", L"xyz");
	EXPECT_EQ(7, n);
	EXPECT_THAT(buf, StrEq("abc/xyz"));
}

TEST(WcsncpyS, CopiesWhenFits)
{
	wchar_t buf[8];
	EXPECT_EQ(0, wcsncpy_s(buf, L"abc", _TRUNCATE));
	EXPECT_THAT(buf, StrEq(L"abc"));
}

TEST(WcsncpyS, TruncateReturnsStruncate)
{
	wchar_t buf[4];
	EXPECT_EQ(STRUNCATE, wcsncpy_s(buf, L"abcdef", _TRUNCATE));
	EXPECT_THAT(buf, StrEq(L"abc"));
}

TEST(WcsncpyS, OverflowWithoutTruncateClearsDestination)
{
	wchar_t buf[4] = L"xyz";
	EXPECT_EQ(ERANGE, wcsncpy_s(buf, std::size(buf), L"abcdef", 6));
	EXPECT_THAT(buf, StrEq(L""));
}

TEST(WcscatS, AppendsAndDetectsOverflow)
{
	wchar_t buf[6] = L"ab";
	EXPECT_EQ(0, wcscat_s(buf, L"cd"));
	EXPECT_THAT(buf, StrEq(L"abcd"));
	EXPECT_EQ(ERANGE, wcscat_s(buf, L"efg"));
	EXPECT_THAT(buf, StrEq(L""));
}

TEST(CaseInsensitiveCompare, AsciiOnly)
{
	EXPECT_EQ(0, _wcsicmp(L"Sakura", L"sAKURA"));
	EXPECT_LT(_wcsicmp(L"abc", L"ABD"), 0);
	EXPECT_EQ(0, _wcsnicmp(L"EditorX", L"editorY", 6));
	EXPECT_EQ(0, _stricmp("Sakura", "SAKURA"));
	EXPECT_EQ(0, _memicmp("AbC", "aBc", 3));
	// ASCII 以外は畳み込まない (全角 Ａ と ａ は別の文字)
	EXPECT_NE(0, _wcsicmp(L"Ａ", L"ａ"));
}

TEST(Byteswap, Ushort)
{
	EXPECT_EQ(0x3412, _byteswap_ushort(0x1234));
}

/*!
	Shift_JIS ⇔ JIS の変換が MSVC の _mbcjmstojis / _mbcjistojms と一致すること
 */
TEST(MbcJmsToJis, KnownValues)
{
	EXPECT_EQ(0x2121u, _mbcjmstojis_l(0x8140, nullptr));	// 全角スペース
	EXPECT_EQ(0x3021u, _mbcjmstojis_l(0x889F, nullptr));	// 亜
	EXPECT_EQ(0x2422u, _mbcjmstojis_l(0x82A0, nullptr));	// あ
	EXPECT_EQ(0x7426u, _mbcjmstojis_l(0xEAA4, nullptr));	// 熙 (JIS 第2水準の末尾)
	EXPECT_EQ(0u, _mbcjmstojis_l(0x41, nullptr));			// 1 バイト文字
	EXPECT_EQ(0u, _mbcjmstojis_l(0x817F, nullptr));		// 第 2 バイトが 0x7F
	EXPECT_EQ(0u, _mbcjmstojis_l(0xFA40, nullptr));		// IBM 拡張文字は JIS の範囲外
}

TEST(MbcJisToJms, KnownValues)
{
	EXPECT_EQ(0x8140u, _mbcjistojms_l(0x2121, nullptr));
	EXPECT_EQ(0x889Fu, _mbcjistojms_l(0x3021, nullptr));
	EXPECT_EQ(0x82A0u, _mbcjistojms_l(0x2422, nullptr));
	EXPECT_EQ(0x8180u, _mbcjistojms_l(0x2160, nullptr));	// 第 2 バイトは 0x7F を飛ばす
	EXPECT_EQ(0u, _mbcjistojms_l(0x2020, nullptr));
	EXPECT_EQ(0u, _mbcjistojms_l(0x7F21, nullptr));
}

TEST(MbcJisToJms, RoundTripAllJisX0208Codes)
{
	for (unsigned hi = 0x21; hi <= 0x7E; ++hi) {
		for (unsigned lo = 0x21; lo <= 0x7E; ++lo) {
			const unsigned jis = (hi << 8) | lo;
			const unsigned sjis = _mbcjistojms_l(jis, nullptr);
			ASSERT_NE(0u, sjis) << std::hex << jis;
			ASSERT_EQ(jis, _mbcjmstojis_l(sjis, nullptr)) << std::hex << jis;
		}
	}
}
