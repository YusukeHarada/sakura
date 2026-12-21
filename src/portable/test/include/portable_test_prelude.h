/*! @file
	@brief 非 Windows 環境で tests1 のテストを流用するための前置きヘッダー

	Windows 版の StdAfx.h は DLLSHAREDATA.h 経由で多くのヘッダーを取り込んでおり、
	tests1 共通の pch.h (src/test/resources/pch.h) はそれを前提にしている。
	このヘッダーはコンパイラーオプション (-include) で全テストの先頭に強制的に取り込む。
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#pragma once

#include "StdAfx.h"
#include "charset/charset.h"
#include "basis/CEol.h"
