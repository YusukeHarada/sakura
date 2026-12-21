/*! @file
	@brief 文字の表示幅 (セル数) の判定
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#ifndef SAKURA_PLATFORM_TEXT_WIDTH_H_
#define SAKURA_PLATFORM_TEXT_WIDTH_H_
#pragma once

namespace sakura::platform {

/*!
	Unicode の East Asian Width に基づき、文字の表示幅をセル数で返す。

	@retval 2 全角 (East Asian Width が W または F)
	@retval 1 それ以外 (曖昧幅 A は半角として扱う)
 */
int GetEastAsianCellWidth(char32_t cp) noexcept;

} // namespace sakura::platform

#endif /* SAKURA_PLATFORM_TEXT_WIDTH_H_ */
