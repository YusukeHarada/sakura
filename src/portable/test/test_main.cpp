/*! @file
	@brief 非 Windows 環境向けテストのエントリポイント

	src/test/resources/code-main.cpp (Windows 版) と同じく、
	テスト実行時の UI 言語を日本語に固定してからテストを実行する。
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#include "StdAfx.h"
#include "charset/charcode.h"
#include "sakura_platform/string_resource.h"

#include <clocale>
#include <cstdio>
#include <gmock/gmock.h>

int main(int argc, char** argv)
{
	std::printf("Running main() from %s\n", __FILE__);
	testing::InitGoogleMock(&argc, argv);

	// ワイド文字とマルチバイト文字の変換 (printf の %s など) を UTF-8 で行う
	if (!std::setlocale(LC_CTYPE, "C.UTF-8") && !std::setlocale(LC_CTYPE, "en_US.UTF-8")) {
		std::setlocale(LC_CTYPE, "");
	}

	// テスト実行時の UI 言語は日本語に固定する
	sakura::platform::SetUiLanguage(sakura::platform::UiLanguage::Japanese);

	// 文字幅キャッシュを初期化する (Windows 版ではエディタ起動時に行われる)
	LOGFONT lf{};
	lf.lfHeight = -16;
	lf.lfPitchAndFamily = FIXED_PITCH;
	SelectCharWidthCache(CWM_FONT_EDIT, CWM_CACHE_LOCAL);
	InitCharWidthCache(lf);

	return RUN_ALL_TESTS();
}
