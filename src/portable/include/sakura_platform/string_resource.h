/*! @file
	@brief 非 Windows 環境向けの文字列リソースの言語切り替え
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#ifndef SAKURA_PLATFORM_STRING_RESOURCE_H_
#define SAKURA_PLATFORM_STRING_RESOURCE_H_
#pragma once

namespace sakura::platform {

//! UI の表示言語
enum class UiLanguage {
	Japanese,	//!< 日本語 (本体の既定)
	English,	//!< 英語 (en-US)
};

//! LS() などで読み込む文字列の言語を切り替える
void SetUiLanguage(UiLanguage language) noexcept;

//! 現在の UI 言語を返す
[[nodiscard]] UiLanguage GetUiLanguage() noexcept;

} // namespace sakura::platform

#endif /* SAKURA_PLATFORM_STRING_RESOURCE_H_ */
