/*! @file
	@brief 非 Windows 環境向けの GDI 代替実装 (文字幅計算用)

	サクラエディタは文字の半角/全角判定や描画幅の計算に GDI の
	GetTextExtentPoint32W を使っている。ここでは実フォントを使わず、
	Unicode の East Asian Width に基づいて「半角 = 1 単位、全角 = 2 単位」の
	幅を返す仮の実装を提供する。

	macOS 版の GUI を実装する段階で、CoreText による実測に置き換える。
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#include "sakura_platform/win32_compat.h"
#include "sakura_platform/text_width.h"

#include <cstdlib>
#include <cstring>
#include <mutex>
#include <unordered_set>

namespace {

enum class GdiKind { Font, Dc };

struct GdiObject {
	GdiKind kind;
	explicit GdiObject(GdiKind k) : kind(k) {}
	virtual ~GdiObject() = default;
};

struct FontObject final : GdiObject {
	LOGFONTW lf{};
	FontObject() : GdiObject(GdiKind::Font) {}
};

struct DcObject final : GdiObject {
	FontObject* font = nullptr;
	DcObject() : GdiObject(GdiKind::Dc) {}
};

// 生成したオブジェクトを記録し、不正なハンドルを判別できるようにする。
std::mutex g_mutex;
std::unordered_set<const GdiObject*> g_objects;

template<typename T>
T* Register(T* obj)
{
	std::scoped_lock lock(g_mutex);
	g_objects.insert(obj);
	return obj;
}

GdiObject* Lookup(const void* handle)
{
	std::scoped_lock lock(g_mutex);
	auto* obj = static_cast<const GdiObject*>(handle);
	return g_objects.contains(obj) ? const_cast<GdiObject*>(obj) : nullptr;
}

bool Unregister(const GdiObject* obj)
{
	std::scoped_lock lock(g_mutex);
	return g_objects.erase(obj) != 0;
}

// フォントが選択されていない DC で使う既定の文字の高さ (ピクセル)
constexpr LONG DEFAULT_FONT_HEIGHT = 16;

LONG FontHeight(const FontObject* font)
{
	if (!font || font->lf.lfHeight == 0) return DEFAULT_FONT_HEIGHT;
	return std::labs(font->lf.lfHeight);
}

} // namespace

HDC CreateCompatibleDC([[maybe_unused]] HDC hdc)
{
	return reinterpret_cast<HDC>(Register(new DcObject()));
}

BOOL DeleteDC(HDC hdc)
{
	auto* obj = Lookup(hdc);
	if (!obj || obj->kind != GdiKind::Dc) return FALSE;
	Unregister(obj);
	delete obj;
	return TRUE;
}

HFONT CreateFontIndirectW(const LOGFONTW* lf)
{
	if (!lf) return nullptr;
	auto* font = new FontObject();
	font->lf = *lf;
	return reinterpret_cast<HFONT>(Register(font));
}

BOOL DeleteObject(HGDIOBJ ho)
{
	auto* obj = Lookup(ho);
	if (!obj || obj->kind != GdiKind::Font) return FALSE;
	Unregister(obj);
	delete obj;
	return TRUE;
}

HGDIOBJ SelectObject(HDC hdc, HGDIOBJ h)
{
	auto* dc = Lookup(hdc);
	if (!dc || dc->kind != GdiKind::Dc) return nullptr;
	auto* obj = Lookup(h);
	if (h && (!obj || obj->kind != GdiKind::Font)) return nullptr;
	auto* d = static_cast<DcObject*>(dc);
	auto* old = d->font;
	d->font = static_cast<FontObject*>(obj);
	return old;
}

int GetObjectW(HANDLE h, int size, LPVOID obj)
{
	auto* o = Lookup(h);
	if (!o || o->kind != GdiKind::Font) return 0;
	if (!obj) return static_cast<int>(sizeof(LOGFONTW));
	if (size < static_cast<int>(sizeof(LOGFONTW))) return 0;
	std::memcpy(obj, &static_cast<FontObject*>(o)->lf, sizeof(LOGFONTW));
	return static_cast<int>(sizeof(LOGFONTW));
}

BOOL GetTextExtentPoint32W(HDC hdc, LPCWSTR str, int len, LPSIZE size)
{
	if (!size || (len > 0 && !str)) return FALSE;
	auto* dc = Lookup(hdc);
	if (!dc || dc->kind != GdiKind::Dc) return FALSE;

	const LONG height = FontHeight(static_cast<DcObject*>(dc)->font);
	const LONG halfWidth = (height + 1) / 2;

	LONG cells = 0;
	for (int i = 0; i < len; ++i) {
		char32_t cp = static_cast<char32_t>(str[i]);
		// UTF-16 のサロゲートペアは 1 文字として扱う
		if (0xD800 <= cp && cp <= 0xDBFF && i + 1 < len) {
			const char32_t lo = static_cast<char32_t>(str[i + 1]);
			if (0xDC00 <= lo && lo <= 0xDFFF) {
				cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
				++i;
			}
		}
		cells += sakura::platform::GetEastAsianCellWidth(cp);
	}
	size->cx = cells * halfWidth;
	size->cy = height;
	return TRUE;
}
