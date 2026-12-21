/*! @file
	@brief 非 Windows 環境向けの Win32 API 代替実装

	コードページ変換 (iconv)、時刻、エラーコード、文字列操作など、
	GUI を持たないコア部分が必要とする API だけを実装する。
*/
/*
	Copyright (C) 2026, Sakura Editor Organization
	SPDX-License-Identifier: Zlib
*/
#include "sakura_platform/win32_compat.h"

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <dlfcn.h>
#include <iconv.h>
#include <signal.h>

namespace {

// ---- エラーコード ----

thread_local DWORD t_lastError = 0;

// ---- コードページ ----

/*!
	Windows のコードページ番号を iconv のエンコーディング名に変換する。

	@retval nullptr 対応していないコードページ
 */
const char* CodePageToIconvName(UINT codePage) noexcept
{
	switch (codePage) {
	case CP_ACP:
	case CP_OEMCP:
	case CP_UTF8:  return "UTF-8";
	case CP_UTF7:  return "UTF-7";
	case 437:      return "CP437";
	case 850:      return "CP850";
	case 866:      return "CP866";
	case 874:      return "CP874";
	case 932:      return "CP932";
	case 936:      return "CP936";
	case 949:      return "CP949";
	case 950:      return "CP950";
	case 1200:     return "UTF-16LE";
	case 1201:     return "UTF-16BE";
	case 1250:     return "CP1250";
	case 1251:     return "CP1251";
	case 1252:     return "CP1252";
	case 1253:     return "CP1253";
	case 1254:     return "CP1254";
	case 1255:     return "CP1255";
	case 1256:     return "CP1256";
	case 1257:     return "CP1257";
	case 1258:     return "CP1258";
	case 10000:    return "MACINTOSH";
	case 12000:    return "UTF-32LE";
	case 12001:    return "UTF-32BE";
	case 20127:    return "ASCII";
	case 20866:    return "KOI8-R";
	case 20932:    return "EUC-JP";
	case 21866:    return "KOI8-U";
	case 28591:    return "ISO-8859-1";
	case 28592:    return "ISO-8859-2";
	case 28593:    return "ISO-8859-3";
	case 28594:    return "ISO-8859-4";
	case 28595:    return "ISO-8859-5";
	case 28596:    return "ISO-8859-6";
	case 28597:    return "ISO-8859-7";
	case 28598:    return "ISO-8859-8";
	case 28599:    return "ISO-8859-9";
	case 28605:    return "ISO-8859-15";
	case 50220:
	case 50221:
	case 50222:    return "ISO-2022-JP";
	case 51932:    return "EUC-JP";
	case 51936:    return "GB2312";
	case 51949:    return "EUC-KR";
	case 54936:    return "GB18030";
	default:       return nullptr;
	}
}

//! iconv の変換記述子を RAII で管理する
class IconvHandle {
public:
	IconvHandle(const char* to, const char* from) noexcept : m_cd(::iconv_open(to, from)) {}
	~IconvHandle() { if (IsValid()) ::iconv_close(m_cd); }
	IconvHandle(const IconvHandle&) = delete;
	IconvHandle& operator=(const IconvHandle&) = delete;

	[[nodiscard]] bool IsValid() const noexcept { return m_cd != reinterpret_cast<iconv_t>(-1); }
	[[nodiscard]] iconv_t Get() const noexcept { return m_cd; }

private:
	iconv_t m_cd;
};

/*!
	iconv で 1 回分の変換を行う。

	@param[in,out] in      入力の現在位置。変換した分だけ進む
	@param[in,out] inLeft  入力の残りバイト数
	@param[out]    out     変換結果を追加する
	@retval 0 成功 / 入力の終わりまで変換した
	@retval EILSEQ 変換できないバイト列・文字がある (in はその位置を指す)
	@retval EINVAL 入力の末尾が不完全なバイト列
 */
int IconvChunk(iconv_t cd, const char*& in, size_t& inLeft, std::string& out)
{
	char buffer[1024];
	while (inLeft > 0) {
		char* outPtr = buffer;
		size_t outLeft = sizeof(buffer);
		// iconv の第 2 引数は実装により const の有無が異なるので、両方に対応する。
		auto* inPtr = const_cast<char*>(in);
		const size_t ret = ::iconv(cd, &inPtr, &inLeft, &outPtr, &outLeft);
		in = inPtr;
		out.append(buffer, outPtr);
		if (ret == static_cast<size_t>(-1)) {
			if (errno == E2BIG) continue;
			return errno;
		}
	}
	// シフト状態を初期状態に戻すためのバイト列を出力する (ISO-2022-JP など)
	char* outPtr = buffer;
	size_t outLeft = sizeof(buffer);
	::iconv(cd, nullptr, nullptr, &outPtr, &outLeft);
	out.append(buffer, outPtr);
	return 0;
}

// UTF-16LE のバイト列 → wchar_t の配列 (1 要素に 1 コード単位)
std::vector<wchar_t> Utf16LeBytesToUnits(std::string_view bytes)
{
	std::vector<wchar_t> units;
	units.reserve(bytes.size() / 2);
	for (size_t i = 0; i + 1 < bytes.size(); i += 2) {
		const auto lo = static_cast<unsigned char>(bytes[i]);
		const auto hi = static_cast<unsigned char>(bytes[i + 1]);
		units.push_back(static_cast<wchar_t>(lo | (hi << 8)));
	}
	return units;
}

// wchar_t の配列 (1 要素に 1 コード単位) → UTF-16LE のバイト列
std::string UnitsToUtf16LeBytes(const wchar_t* src, size_t len)
{
	std::string bytes;
	bytes.reserve(len * 2);
	for (size_t i = 0; i < len; ++i) {
		const auto u = static_cast<std::uint32_t>(src[i]) & 0xFFFF;
		bytes.push_back(static_cast<char>(u & 0xFF));
		bytes.push_back(static_cast<char>(u >> 8));
	}
	return bytes;
}

std::string WideToUtf8(std::wstring_view str)
{
	std::string out;
	const int n = WideCharToMultiByte(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0, nullptr, nullptr);
	if (n <= 0) return out;
	out.resize(static_cast<size_t>(n));
	WideCharToMultiByte(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), out.data(), n, nullptr, nullptr);
	return out;
}

// ---- 時刻 ----

// 1601-01-01 から 1970-01-01 までの 100 ナノ秒単位の差
constexpr std::int64_t FILETIME_UNIX_EPOCH = 116444736000000000LL;
constexpr std::int64_t TICKS_PER_SECOND = 10000000LL;

std::int64_t FileTimeToTicks(const FILETIME& ft) noexcept
{
	return static_cast<std::int64_t>((static_cast<std::uint64_t>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime);
}

FILETIME TicksToFileTime(std::int64_t ticks) noexcept
{
	const auto u = static_cast<std::uint64_t>(ticks);
	return FILETIME{ static_cast<DWORD>(u & 0xFFFFFFFF), static_cast<DWORD>(u >> 32) };
}

/*!
	1970-01-01 からの日数を年月日に変換する (先発グレゴリオ暦)。
	Howard Hinnant の civil_from_days アルゴリズムによる。
 */
void CivilFromDays(std::int64_t z, int& y, unsigned& m, unsigned& d) noexcept
{
	z += 719468;
	const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
	const auto doe = static_cast<unsigned>(z - era * 146097);
	const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	const std::int64_t yy = static_cast<std::int64_t>(yoe) + era * 400;
	const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	const unsigned mp = (5 * doy + 2) / 153;
	d = doy - (153 * mp + 2) / 5 + 1;
	m = mp < 10 ? mp + 3 : mp - 9;
	y = static_cast<int>(yy + (m <= 2));
}

void TicksToSystemTime(std::int64_t ticks, SYSTEMTIME& st) noexcept
{
	const std::int64_t unixTicks = ticks - FILETIME_UNIX_EPOCH;
	std::int64_t secs = unixTicks / TICKS_PER_SECOND;
	std::int64_t rem = unixTicks % TICKS_PER_SECOND;
	if (rem < 0) { rem += TICKS_PER_SECOND; --secs; }
	std::int64_t days = secs / 86400;
	std::int64_t sod = secs % 86400;
	if (sod < 0) { sod += 86400; --days; }

	int y; unsigned m, d;
	CivilFromDays(days, y, m, d);
	st.wYear = static_cast<WORD>(y);
	st.wMonth = static_cast<WORD>(m);
	st.wDay = static_cast<WORD>(d);
	// 1970-01-01 は木曜日 (4)
	st.wDayOfWeek = static_cast<WORD>(((days % 7) + 7 + 4) % 7);
	st.wHour = static_cast<WORD>(sod / 3600);
	st.wMinute = static_cast<WORD>((sod / 60) % 60);
	st.wSecond = static_cast<WORD>(sod % 60);
	st.wMilliseconds = static_cast<WORD>(rem / 10000);
}

std::int64_t NowTicks() noexcept
{
	const auto now = std::chrono::system_clock::now().time_since_epoch();
	return FILETIME_UNIX_EPOCH + std::chrono::duration_cast<std::chrono::nanoseconds>(now).count() / 100;
}

//! 指定時刻 (UTC) における地方時との差を秒で返す
long LocalUtcOffsetSeconds(std::int64_t ticks) noexcept
{
	const auto t = static_cast<std::time_t>((ticks - FILETIME_UNIX_EPOCH) / TICKS_PER_SECOND);
	std::tm local{};
	if (!::localtime_r(&t, &local)) return 0;
	return local.tm_gmtoff;
}

} // namespace

// ==== エラー ====

DWORD GetLastError() { return t_lastError; }
void SetLastError(DWORD errorCode) { t_lastError = errorCode; }

// ==== コードページ変換 ====

UINT GetACP()
{
	// macOS / Linux の既定の文字コードは UTF-8 とみなす
	return CP_UTF8;
}

UINT GetOEMCP()
{
	return CP_UTF8;
}

BOOL IsValidCodePage(UINT codePage)
{
	if (codePage == CP_ACP || codePage == CP_OEMCP) return FALSE;
	const char* name = CodePageToIconvName(codePage);
	if (!name) return FALSE;
	IconvHandle cd("UTF-16LE", name);
	return cd.IsValid() ? TRUE : FALSE;
}

BOOL GetCPInfoExW(UINT codePage, [[maybe_unused]] DWORD flags, LPCPINFOEXW cpInfo)
{
	if (!cpInfo || !IsValidCodePage(codePage)) {
		SetLastError(ERROR_INVALID_PARAMETER);
		return FALSE;
	}
	*cpInfo = CPINFOEXW{};
	cpInfo->CodePage = codePage;
	cpInfo->DefaultChar[0] = '?';
	cpInfo->UnicodeDefaultChar = L'?';
	switch (codePage) {
	case 932: case 936: case 949: case 950: cpInfo->MaxCharSize = 2; break;
	case CP_UTF8: case 54936: cpInfo->MaxCharSize = 4; break;
	case CP_UTF7: cpInfo->MaxCharSize = 5; break;
	default: cpInfo->MaxCharSize = 1; break;
	}
	// 名前は Windows と同様に「番号 (名前)」の形式にする
	const std::string name = std::to_string(codePage) + " (" + CodePageToIconvName(codePage) + ")";
	size_t i = 0;
	for (; i < name.size() && i + 1 < std::size(cpInfo->CodePageName); ++i) {
		cpInfo->CodePageName[i] = static_cast<WCHAR>(static_cast<unsigned char>(name[i]));
	}
	cpInfo->CodePageName[i] = L'\0';
	return TRUE;
}

int MultiByteToWideChar(UINT codePage, DWORD flags, LPCSTR src, int srcLen, LPWSTR dst, int dstLen)
{
	if (!src || srcLen == 0 || srcLen < -1 || dstLen < 0 || (dstLen > 0 && !dst)) {
		SetLastError(ERROR_INVALID_PARAMETER);
		return 0;
	}
	const char* name = CodePageToIconvName(codePage);
	IconvHandle cd("UTF-16LE", name ? name : "");
	if (!name || !cd.IsValid()) {
		SetLastError(ERROR_INVALID_PARAMETER);
		return 0;
	}

	const size_t len = (srcLen == -1) ? std::strlen(src) + 1 : static_cast<size_t>(srcLen);
	const char* in = src;
	size_t inLeft = len;
	std::string out;
	while (true) {
		const int err = IconvChunk(cd.Get(), in, inLeft, out);
		if (err == 0) break;
		if ((flags & MB_ERR_INVALID_CHARS) != 0) {
			SetLastError(ERROR_NO_UNICODE_TRANSLATION);
			return 0;
		}
		// 不正なバイトは U+FFFD に置き換えて 1 バイト進める
		out.push_back('\xFD');
		out.push_back('\xFF');
		++in;
		--inLeft;
		if (inLeft == 0) break;
	}

	const auto units = Utf16LeBytesToUnits(out);
	if (dstLen == 0) return static_cast<int>(units.size());
	if (units.size() > static_cast<size_t>(dstLen)) {
		SetLastError(ERROR_INSUFFICIENT_BUFFER);
		return 0;
	}
	std::copy(units.begin(), units.end(), dst);
	return static_cast<int>(units.size());
}

int WideCharToMultiByte(UINT codePage, [[maybe_unused]] DWORD flags, LPCWSTR src, int srcLen, LPSTR dst, int dstLen, LPCSTR defaultChar, LPBOOL usedDefaultChar)
{
	if (usedDefaultChar) *usedDefaultChar = FALSE;
	if (!src || srcLen == 0 || srcLen < -1 || dstLen < 0 || (dstLen > 0 && !dst)) {
		SetLastError(ERROR_INVALID_PARAMETER);
		return 0;
	}
	const char* name = CodePageToIconvName(codePage);
	IconvHandle cd(name ? name : "", "UTF-16LE");
	if (!name || !cd.IsValid()) {
		SetLastError(ERROR_INVALID_PARAMETER);
		return 0;
	}

	const size_t len = (srcLen == -1) ? std::wcslen(src) + 1 : static_cast<size_t>(srcLen);
	const std::string bytes = UnitsToUtf16LeBytes(src, len);
	const char* in = bytes.data();
	size_t inLeft = bytes.size();
	std::string out;
	const std::string_view fallback = defaultChar ? std::string_view(defaultChar) : std::string_view("?");
	while (true) {
		const int err = IconvChunk(cd.Get(), in, inLeft, out);
		if (err == 0) break;
		// 変換できない文字は既定文字に置き換え、1 文字 (サロゲートペアなら 2 単位) 進める
		out.append(fallback);
		if (usedDefaultChar) *usedDefaultChar = TRUE;
		size_t skip = 2;
		if (inLeft >= 4) {
			const auto u = static_cast<unsigned char>(in[0]) | (static_cast<unsigned char>(in[1]) << 8);
			const auto v = static_cast<unsigned char>(in[2]) | (static_cast<unsigned char>(in[3]) << 8);
			if (0xD800 <= u && u <= 0xDBFF && 0xDC00 <= v && v <= 0xDFFF) skip = 4;
		}
		skip = std::min(skip, inLeft);
		in += skip;
		inLeft -= skip;
		if (inLeft == 0) break;
	}

	if (dstLen == 0) return static_cast<int>(out.size());
	if (out.size() > static_cast<size_t>(dstLen)) {
		SetLastError(ERROR_INSUFFICIENT_BUFFER);
		return 0;
	}
	std::copy(out.begin(), out.end(), dst);
	return static_cast<int>(out.size());
}

// ==== 時刻 ====

BOOL FileTimeToSystemTime(const FILETIME* fileTime, LPSYSTEMTIME systemTime)
{
	if (!fileTime || !systemTime) return FALSE;
	const std::int64_t ticks = FileTimeToTicks(*fileTime);
	if (ticks < 0) return FALSE;
	TicksToSystemTime(ticks, *systemTime);
	return TRUE;
}

BOOL FileTimeToLocalFileTime(const FILETIME* fileTime, LPFILETIME localFileTime)
{
	if (!fileTime || !localFileTime) return FALSE;
	const std::int64_t ticks = FileTimeToTicks(*fileTime);
	*localFileTime = TicksToFileTime(ticks + LocalUtcOffsetSeconds(ticks) * TICKS_PER_SECOND);
	return TRUE;
}

void GetSystemTime(LPSYSTEMTIME systemTime)
{
	if (systemTime) TicksToSystemTime(NowTicks(), *systemTime);
}

void GetLocalTime(LPSYSTEMTIME systemTime)
{
	if (!systemTime) return;
	const std::int64_t ticks = NowTicks();
	TicksToSystemTime(ticks + LocalUtcOffsetSeconds(ticks) * TICKS_PER_SECOND, *systemTime);
}

ULONGLONG GetTickCount64()
{
	const auto now = std::chrono::steady_clock::now().time_since_epoch();
	return static_cast<ULONGLONG>(std::chrono::duration_cast<std::chrono::milliseconds>(now).count());
}

DWORD GetTickCount()
{
	return static_cast<DWORD>(GetTickCount64());
}

// ==== スレッド ====

void Sleep(DWORD milliseconds)
{
	std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

// ==== モジュール ====

BOOL FreeLibrary(HMODULE hModule)
{
	if (!hModule) return FALSE;
	return ::dlclose(reinterpret_cast<void*>(hModule)) == 0 ? TRUE : FALSE;
}

// ==== 文字列 ====

LPWSTR CharPrevW(LPCWSTR start, LPCWSTR current)
{
	if (!start || !current || current <= start) return const_cast<LPWSTR>(start);
	LPCWSTR p = current - 1;
	// サロゲートペアの後半なら前半まで戻る
	if (p > start && 0xDC00 <= (p[0] & 0xFFFF) && (p[0] & 0xFFFF) <= 0xDFFF
		&& 0xD800 <= (p[-1] & 0xFFFF) && (p[-1] & 0xFFFF) <= 0xDBFF) {
		--p;
	}
	return const_cast<LPWSTR>(p);
}

LPWSTR CharNextW(LPCWSTR current)
{
	if (!current || !*current) return const_cast<LPWSTR>(current);
	LPCWSTR p = current + 1;
	if (0xD800 <= (current[0] & 0xFFFF) && (current[0] & 0xFFFF) <= 0xDBFF
		&& 0xDC00 <= (p[0] & 0xFFFF) && (p[0] & 0xFFFF) <= 0xDFFF) {
		++p;
	}
	return const_cast<LPWSTR>(p);
}

// ==== デバッグ ====

void DebugBreak()
{
	::raise(SIGTRAP);
}

void OutputDebugStringW(LPCWSTR str)
{
	if (!str) return;
	const auto utf8 = WideToUtf8(str);
	std::fputs(utf8.c_str(), stderr);
}

// ==== UI ====

/*!
	メッセージボックスの代替。

	GUI が未移植のため、内容を標準エラー出力に書き出し、
	利用者が「否定」を選んだものとして結果を返す
	(確認なしに破壊的な処理が進むことを避けるため)。
 */
int MessageBoxW([[maybe_unused]] HWND hWnd, LPCWSTR text, LPCWSTR caption, UINT type)
{
	const auto utf8Caption = WideToUtf8(caption ? caption : L"");
	const auto utf8Text = WideToUtf8(text ? text : L"");
	std::fprintf(stderr, "[%s] %s\n", utf8Caption.c_str(), utf8Text.c_str());

	switch (type & 0x0F) {
	case MB_OKCANCEL:         return IDCANCEL;
	case MB_ABORTRETRYIGNORE: return IDABORT;
	case MB_YESNOCANCEL:      return IDCANCEL;
	case MB_YESNO:            return IDNO;
	case MB_RETRYCANCEL:      return IDCANCEL;
	default:                  return IDOK;
	}
}
