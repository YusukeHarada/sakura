/*! @file
	@brief 非 Windows 環境向けの文字列リソース読み込み

	Windows 版は実行ファイルや言語 DLL に埋め込まれた STRINGTABLE から
	メッセージを読み込む (CSelectLang.cpp)。Windows 以外ではリソースの仕組みが
	ないため、ビルド時に .rc から生成した文字列表 (rc_string_table.py) を使う。

	ここでは CSelectLang.cpp のうち、文字列の読み込みに関わる部分だけを
	同じインターフェースで実装している。
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#include "StdAfx.h"
#include "CSelectLang.h"
#include "Funccode_define.h"
#include "sakura_platform/string_resource.h"

#include <algorithm>
#include <stdexcept>
#include <unordered_map>

namespace {

struct StringEntry {
	UINT id;
	const wchar_t* text;
};

//! 日本語 (sakura_core/sakura_rc.rc)
constexpr StringEntry STRINGS_JA[] = {
#include "strings_ja-JP.inc"
};

//! 英語 (sakura_lang/sakura_rc_en-US.rc)
constexpr StringEntry STRINGS_EN[] = {
#include "strings_en-US.inc"
};

using StringTable = std::unordered_map<UINT, std::wstring_view>;

template<size_t N>
StringTable MakeTable(const StringEntry (&entries)[N])
{
	StringTable table;
	table.reserve(N);
	for (const auto& e : entries) {
		table.emplace(e.id, e.text);
	}
	return table;
}

const StringTable& JapaneseTable()
{
	static const StringTable table = MakeTable(STRINGS_JA);
	return table;
}

const StringTable& EnglishTable()
{
	static const StringTable table = MakeTable(STRINGS_EN);
	return table;
}

//! 選択中の UI 言語 (既定は日本語)
sakura::platform::UiLanguage g_uiLanguage = sakura::platform::UiLanguage::Japanese;

std::wstring_view Lookup(const StringTable& table, UINT id)
{
	if (const auto it = table.find(id); it != table.end()) {
		return it->second;
	}
	throw std::out_of_range("string resource not found");
}

} // namespace

namespace sakura::platform {

void SetUiLanguage(UiLanguage language) noexcept
{
	g_uiLanguage = language;
}

UiLanguage GetUiLanguage() noexcept
{
	return g_uiLanguage;
}

} // namespace sakura::platform

namespace cxx {

/*!
	本体 (日本語) の文字列リソースを読み込む。

	@throws std::out_of_range 指定した ID の文字列がない
 */
std::wstring_view load_string(UINT id, [[maybe_unused]] const std::optional<HMODULE>& optModule)
{
	return Lookup(JapaneseTable(), id);
}

} // namespace cxx

CSelectLang::SSelLangInfo::~SSelLangInfo() noexcept = default;

/*!
	選択中の言語の文字列リソースを読み込む。

	@throws std::out_of_range 選択中の言語に指定した ID の文字列がない
 */
/* static */ std::wstring_view CSelectLang::LoadStringW(UINT id)
{
	switch (g_uiLanguage) {
	case sakura::platform::UiLanguage::English:
		return Lookup(EnglishTable(), id);
	case sakura::platform::UiLanguage::Japanese:
	default:
		return cxx::load_string(id);
	}
}

// 以下は CSelectLang.cpp と同じ実装

LPCWSTR CLoadString::LoadStringSt(UINT uid)
{
	++gm_LastUsedIndex;
	if (std::size(gm_Buffers) <= gm_LastUsedIndex) {
		gm_LastUsedIndex = 0;
	}
	auto& workString = gm_Buffers[gm_LastUsedIndex];
	workString.LoadStringW(uid);
	return workString.GetStringPtr();
}

LPCWSTR CLoadString::LoadStringW(UINT uid)
{
	m_Buffer.LoadStringW(uid);
	return m_Buffer.GetStringPtr();
}

size_t CLoadString::CLoadStrBuffer::LoadStringW(UINT uid)
{
	if (!m_String.empty()) {
		m_String.clear();
		m_ResString = L"";
	}

	try {
		m_ResString = CSelectLang::LoadStringW(uid);
	}
	catch (const std::out_of_range&) {
		try {
			m_ResString = cxx::load_string(uid);
		}
		catch (const std::out_of_range&) {
			m_ResString = L"";
		}
	}

	m_String = m_ResString;
	return m_String.length();
}
