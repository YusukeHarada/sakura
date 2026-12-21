/*! @file
	@brief 文字の表示幅 (セル数) の判定

	Unicode 15.1 の EastAsianWidth.txt から W/F の範囲を抜き出した表を使う。
	近接する範囲はまとめているため、未割り当て符号位置の一部も全角に含まれる。
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#include "sakura_platform/text_width.h"

#include <algorithm>
#include <array>
#include <iterator>

namespace {

struct Range {
	char32_t first;
	char32_t last;
};

// East Asian Width = W (Wide) / F (Fullwidth) の範囲 (昇順)
constexpr std::array<Range, 47> WIDE_RANGES{{
	{ 0x1100, 0x115F },   // ハングル字母 (初声)
	{ 0x231A, 0x231B },   // 腕時計・砂時計
	{ 0x2329, 0x232A },   // 山括弧
	{ 0x23E9, 0x23EC },
	{ 0x23F0, 0x23F0 },
	{ 0x23F3, 0x23F3 },
	{ 0x25FD, 0x25FE },
	{ 0x2614, 0x2615 },
	{ 0x2648, 0x2653 },
	{ 0x267F, 0x267F },
	{ 0x2693, 0x2693 },
	{ 0x26A1, 0x26A1 },
	{ 0x26AA, 0x26AB },
	{ 0x26BD, 0x26BE },
	{ 0x26C4, 0x26C5 },
	{ 0x26CE, 0x26CE },
	{ 0x26D4, 0x26D4 },
	{ 0x26EA, 0x26EA },
	{ 0x26F2, 0x26F3 },
	{ 0x26F5, 0x26F5 },
	{ 0x26FA, 0x26FA },
	{ 0x26FD, 0x26FD },
	{ 0x2705, 0x2705 },
	{ 0x270A, 0x270B },
	{ 0x2728, 0x2728 },
	{ 0x274C, 0x274C },
	{ 0x274E, 0x274E },
	{ 0x2753, 0x2755 },
	{ 0x2757, 0x2757 },
	{ 0x2795, 0x2797 },
	{ 0x27B0, 0x27B0 },
	{ 0x27BF, 0x27BF },
	{ 0x2B1B, 0x2B1C },
	{ 0x2B50, 0x2B50 },
	{ 0x2B55, 0x2B55 },
	{ 0x2E80, 0x303E },   // CJK 部首・記号と句読点
	{ 0x3041, 0x33FF },   // ひらがな・カタカナ・CJK 互換など
	{ 0x3400, 0x4DBF },   // CJK 統合漢字拡張 A
	{ 0x4E00, 0xA4CF },   // CJK 統合漢字・イ文字
	{ 0xA960, 0xA97F },   // ハングル字母拡張 A
	{ 0xAC00, 0xD7A3 },   // ハングル音節
	{ 0xF900, 0xFAFF },   // CJK 互換漢字
	{ 0xFE10, 0xFE19 },   // 縦書き形
	{ 0xFE30, 0xFE6F },   // CJK 互換形・小字形
	{ 0xFF00, 0xFF60 },   // 全角英数・記号
	{ 0xFFE0, 0xFFE6 },   // 全角記号
	{ 0x1F300, 0x3FFFD }, // 絵文字・CJK 統合漢字拡張 B 以降 (補助面)
}};

} // namespace

namespace sakura::platform {

int GetEastAsianCellWidth(char32_t cp) noexcept
{
	const auto it = std::upper_bound(std::begin(WIDE_RANGES), std::end(WIDE_RANGES), cp,
		[](char32_t value, const Range& r) { return value < r.first; });
	if (it == std::begin(WIDE_RANGES)) return 1;
	const auto& r = *std::prev(it);
	return (r.first <= cp && cp <= r.last) ? 2 : 1;
}

} // namespace sakura::platform
