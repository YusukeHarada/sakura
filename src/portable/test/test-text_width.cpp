/*! @file
	@brief 文字の表示幅判定のテスト
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#include "sakura_platform/text_width.h"

#include <gtest/gtest.h>

using sakura::platform::GetEastAsianCellWidth;

TEST(EastAsianCellWidth, Narrow)
{
	EXPECT_EQ(1, GetEastAsianCellWidth(U'a'));
	EXPECT_EQ(1, GetEastAsianCellWidth(U'é'));
	EXPECT_EQ(1, GetEastAsianCellWidth(U'ｱ'));	// 半角カタカナ
	EXPECT_EQ(1, GetEastAsianCellWidth(U'α'));	// 曖昧幅は半角扱い
	EXPECT_EQ(1, GetEastAsianCellWidth(U'\u303F'));
}

TEST(EastAsianCellWidth, Wide)
{
	EXPECT_EQ(2, GetEastAsianCellWidth(U'あ'));
	EXPECT_EQ(2, GetEastAsianCellWidth(U'ア'));
	EXPECT_EQ(2, GetEastAsianCellWidth(U'漢'));
	EXPECT_EQ(2, GetEastAsianCellWidth(U'한'));
	EXPECT_EQ(2, GetEastAsianCellWidth(U'Ａ'));	// 全角英字
	EXPECT_EQ(2, GetEastAsianCellWidth(U'\u3000'));	// 全角スペース
	EXPECT_EQ(2, GetEastAsianCellWidth(U'\U00020BB7'));	// 𠮷
	EXPECT_EQ(2, GetEastAsianCellWidth(U'\U0001F600'));	// 絵文字
}
