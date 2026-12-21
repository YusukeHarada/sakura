/*! @file
	@brief 非 Windows 環境向け文字列リソースのテスト
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#include "StdAfx.h"
#include "CSelectLang.h"
#include "config/app_constants.h"
#include "Funccode_define.h"
#include "sakura_platform/string_resource.h"

#include <gmock/gmock.h>

using ::testing::StartsWith;
using ::testing::StrEq;
using sakura::platform::SetUiLanguage;
using sakura::platform::UiLanguage;

namespace {

//! テスト後に UI 言語を日本語に戻す
class StringResourceTest : public ::testing::Test {
protected:
	void TearDown() override { SetUiLanguage(UiLanguage::Japanese); }
};

} // namespace

TEST_F(StringResourceTest, JapaneseIsDefault)
{
	// アプリ名は .rc2 でマクロを使って組み立てている (ビット数・デバッグ版の表記が付く)
	EXPECT_THAT(LS(STR_GSTR_APPNAME), StartsWith(L"サクラエディタ"));
	EXPECT_THAT(LS(F_FILENEW), StrEq(L"新規作成"));
	EXPECT_THAT(GetAppName(), StartsWith(L"サクラエディタ"));
}

TEST_F(StringResourceTest, English)
{
	SetUiLanguage(UiLanguage::English);
	EXPECT_THAT(LS(STR_GSTR_APPNAME), StartsWith(L"SAKURA Editor"));
	EXPECT_THAT(LS(STR_SELLANG_NAME), StrEq(L"English (United States)"));
	EXPECT_THAT(LS(F_FILENEW), StrEq(L"New"));
}

TEST_F(StringResourceTest, EscapedQuotes)
{
	// RC の "" は " になる
	EXPECT_THAT(LS(STR_CMDLINE_PARSECMD1), ::testing::HasSubstr(L"\\ / : * ? \" < > |"));
}

TEST_F(StringResourceTest, MissingIdReturnsEmptyString)
{
	EXPECT_THAT(LS(65535), StrEq(L""));
}

TEST_F(StringResourceTest, LoadStringKeepsBuffer)
{
	CLoadString str;
	EXPECT_THAT(str.LoadString(STR_BREGONIG_LOAD), StartsWith(L"bregonig.dll のロードに失敗しました。"));
}
