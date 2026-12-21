/*! @file
	@brief 非 Windows 環境向けのアプリケーション共通定義

	sakura_core/_main/global.cpp はプロセス・ウィンドウのクラスに依存するため、
	コア部分が必要とする関数だけをここで定義する。
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#include "StdAfx.h"
#include "config/app_constants.h"
#include "CSelectLang.h"

/*!
	アプリ名を取得する (global.cpp と同じ実装)
 */
LPCWSTR GetAppName( void )
{
	return LS(STR_GSTR_APPNAME);
}
