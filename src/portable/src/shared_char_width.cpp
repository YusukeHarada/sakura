/*! @file
	@brief 非 Windows 環境向けの共有文字幅キャッシュ

	Windows 版はプロセス間の共有メモリ (DLLSHAREDATA) 上にキャッシュを置く。
	非 Windows 版はまだ共有メモリを移植していないため、プロセス内の領域を使う。
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#include "StdAfx.h"
#include "charset/charcode.h"

SCharWidthCache& GetSharedCharWidthCache()
{
	static SCharWidthCache cache{};
	return cache;
}
