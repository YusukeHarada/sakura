# macOS 移植の設計と進め方

この文書は、Windows 専用に作られているサクラエディタを macOS にネイティブ移植するための
設計方針、現時点での到達点、今後の作業手順をまとめたものです。

コードベース全体の構造は [`ARCHITECTURE.md`](../ARCHITECTURE.md) を先に読んでください。

---

## 1. 現状

### この段階でできること

- macOS (および Linux) で、エディタのうち OS に依存しないコア部分を静的ライブラリ
  `sakura_portable_core` としてビルドできる。
- 既存の Windows 版ユニットテスト (tests1) のうち 14 ファイル分と、移植レイヤー自体のテストを
  `tests_portable` として実行できる。GitHub Actions の `macOS Build and Test` で毎回確認する。

### まだできないこと

- エディタ本体 (ウィンドウ、メニュー、描画、ダイアログ) は動かない。GUI は未移植。
- ファイルの読み書き、設定ファイル (ini) の読み書き、検索 (正規表現)、Grep、マクロ、プラグインは未移植。

### 移植済みの範囲

`sakura_core` の 374 個の .cpp のうち、72 個が非 Windows 環境でビルドできる状態です。

| ディレクトリ | 内容 | ファイル数 |
|---|---|---|
| `charset/` | 文字コードの判定と変換 (SJIS, JIS, EUC, UTF-7/8/16/32, Latin1, コードページ) | 18 |
| `convert/` | 全角・半角変換、タブ・空白変換、Base64・uudecode など | 21 |
| `basis/` | 座標・矩形・文字列などの基本型、改行コード | 12 |
| `mem/` | `CMemory`, `CNativeW` などのバッファ | 5 |
| `util/` | 文字列ユーティリティ、ズーム計算など | 5 |
| `debug/`, `io/`, `outline/`, `parse/`, `doc/logic/` | デバッグ出力、テキストストリーム、アウトライン情報、単語解析、行データ | 11 |

正確な一覧は [`src/portable/CMakeLists.txt`](../src/portable/CMakeLists.txt) の
`SAKURA_PORTABLE_CORE_SOURCES` です。

---

## 2. 全体方針

### 段階的に移植する

ソースは約 20 万行あり、234 ファイルが Win32 API (`HWND`, `HDC`, `SendMessage` など) を直接使っています。
一度に書き直すと、移植が終わるまで何も動かず、Windows 版の開発とも衝突します。

そこで次の順に進めます。

1. **移植レイヤーの上でコア部分をビルドする** (この段階)
   Win32 API と MSVC 固有の C ランタイム関数のうち、コア部分が必要とするものだけを
   POSIX の上に実装し、`sakura_core` のコードをほぼそのまま非 Windows 環境でビルドする。
2. **コア部分を広げる**
   ドキュメントモデル、レイアウト、ファイル入出力、設定、検索を順に移植レイヤーに載せる。
3. **OS 依存部分をインターフェースで切り離す**
   描画、文字幅計算、クリップボード、ファイルダイアログなどを抽象インターフェースにし、
   Windows 版は既存コードを、macOS 版は AppKit / CoreText の実装を使う。
4. **macOS の GUI を作る**
   ウィンドウ、メニュー、入力 (日本語入力を含む)、ダイアログを AppKit で実装する。

Windows 版の動作は、どの段階でも変えません。`sakura_core` への変更は、
「Windows でも同じ意味になる書き方への置き換え」か「依存関係の切り離し」に限ります。

### レイヤー構造

```mermaid
graph TB
    subgraph "sakura_core (共通)"
        Core[文字コード・変換・バッファ・行データ<br/>charset / convert / mem / basis ...]
    end

    subgraph "Windows"
        Win32[Windows SDK / MSVC CRT]
    end

    subgraph "macOS / Linux"
        Compat[移植レイヤー src/portable<br/>win32_compat.h / crt_compat.h]
        POSIX[POSIX / iconv / libc++]
        Compat --> POSIX
    end

    Core --> Win32
    Core --> Compat
```

非 Windows 環境では、`src/portable/include` を `sakura_core` より先にインクルードパスに置きます。
これにより `sakura_core` のソースが `#include "StdAfx.h"` や `#include <Windows.h>` と書いていても、
移植レイヤーの代替ヘッダーが読み込まれます。

---

## 3. 移植レイヤー (`src/portable`)

```
src/portable/
├── CMakeLists.txt           ビルド定義 (コアのソース一覧もここ)
├── include/
│   ├── StdAfx.h             プリコンパイル済みヘッダーの代替 (標準ライブラリ + 移植レイヤー)
│   ├── Windows.h など        Windows SDK ヘッダーの代替 (中身は win32_compat.h を読むだけ)
│   └── sakura_platform/
│       ├── win32_compat.h   Win32 の型・定数・API 宣言
│       ├── crt_compat.h     MSVC CRT 関数 (wcscpy_s, _wcsicmp, _snwprintf_s など)
│       ├── text_width.h     文字の表示幅 (East Asian Width)
│       └── string_resource.h  UI 言語の切り替え
├── src/                     上記の実装
├── tools/rc_string_table.py .rc の STRINGTABLE を C++ の配列に変換する
└── test/                    テスト
```

### 実装している API

| 分類 | 実装 | 備考 |
|---|---|---|
| 基本型 | `DWORD`, `LONG`, `HWND`, `POINT`, `RECT`, `LOGFONT` など | Windows のデータモデル (LLP64) に合わせ、`LONG`/`DWORD` は 32bit |
| CRT | `*_s` 系、`_wcsicmp` 系、`_snwprintf_s` 系、`_mbcjmstojis` など | printf 系は書式を変換して実行する (後述) |
| コードページ | `MultiByteToWideChar`, `WideCharToMultiByte`, `IsValidCodePage`, `GetCPInfoEx` | iconv で実装 |
| 時刻 | `FileTimeToSystemTime`, `GetLocalTime`, `GetTickCount` など | |
| GDI | `CreateCompatibleDC`, `CreateFontIndirect`, `GetTextExtentPoint32` など | 実フォントを使わない仮実装 (後述) |
| 文字列リソース | `LS()`, `CLoadString` | .rc からビルド時に生成した表を使う (後述) |
| UI | `MessageBox` | 標準エラーに出力し「否定」の回答を返す (後述) |

宣言だけあって実装のない API を呼ぶと、リンクエラーになります。
未移植の部分にどの API が足りないかは、リンカーのエラーで分かります。

---

## 4. 主な設計判断

### 4.1 wchar_t の大きさ

**Windows の `wchar_t` は 16bit、macOS と Linux は 32bit です。** 移植で最も影響が大きい違いです。

サクラエディタは `wchar_t` の配列に UTF-16 のコード単位を入れてテキストを扱っています
(`wchar_t` 1,419 箇所、`WCHAR` 1,832 箇所、`L"..."` 5,871 箇所)。

検討した方法は次の 3 つです。

| 方法 | 長所 | 短所 |
|---|---|---|
| A. `char16_t` に置き換える | 型として正しい。どの OS でも同じ | 9,000 箇所以上の変更。Windows API との受け渡しに毎回キャストが必要 |
| B. `-fshort-wchar` で 16bit にする | ソース変更が最小 | libc の `wcslen` などが 32bit 前提のまま動き、壊れる。`std::wstring` も同様 |
| C. 32bit の `wchar_t` に UTF-16 のコード単位を入れる | ソース変更が少ない。libc の関数もそのまま使える | `sizeof(wchar_t) == 2` を前提にした箇所の修正が必要。メモリ使用量が 2 倍 |

**C を採用しました。** UTF-16 のコード単位 (0x0000～0xFFFF) は 32bit の `wchar_t` にそのまま入るので、
サロゲートペアの処理を含め、ほとんどのコードは変更なしで同じ結果になります。
コア部分の 72 ファイルを移植した時点で、必要だった修正は下記の 1 種類だけでした。

C を採用したことで、次の点に注意が必要です。

- **`sizeof(wchar_t)` で型を判定しない。** `convert_util2.h` には `sizeof(CHAR_TYPE) == 2` で
  ワイド文字かどうかを判定する箇所が 13 あり、macOS ではワイド文字が `char` 側の処理に入っていました。
  `std::is_same_v<CHAR_TYPE, wchar_t>` に置き換えています。
- **バイト列との変換では 1 文字 2 バイトとして読み書きする。** UTF-16 のファイルの読み書き、
  クリップボード、共有メモリなどで `wchar_t` の配列をそのまま `memcpy` している箇所は、
  移植時に 2 バイトずつ変換する必要があります (`sizeof(wchar_t)` を含む式は 89 箇所、27 ファイル)。
- **BMP 外の文字を `L"..."` に直接書かない。** `L"\U0001F6B9"` は Windows では 2 要素
  (サロゲートペア)、macOS では 1 要素になります。`sakura_core` にはこのようなリテラルはありませんが、
  テストには 5 箇所あり、`tests_portable` ではそのテストを除外しています (6 章)。

将来 A (`char16_t`) に移行する場合も、C の段階で `sizeof(wchar_t)` 依存を取り除いておけば作業量が減ります。

### 4.2 printf の書式

MSVC のワイド文字版 printf (`swprintf` など) では `%s` が `wchar_t*` を意味しますが、
POSIX では `char*` を意味します。サクラエディタのメッセージやコードは MSVC の解釈で書かれています。

`crt_compat.cpp` の `_snwprintf_s` などは、書式文字列を MSVC の解釈から POSIX の解釈に変換してから
実行します (`%s` → `%ls`、`%hs` → `%s`、`%I64d` → `%lld` など)。

### 4.3 `std::filesystem::path` の文字列型

Windows では `path::c_str()` が `wchar_t*` を返しますが、macOS では `char*` を返します。
`path` をワイド文字列として扱う箇所は `path::wstring()` を使うように変えています。

### 4.4 文字コード変換と CP_ACP

`MultiByteToWideChar` などは iconv で実装しています。Windows のコードページ番号は iconv の名前に
対応付けます (932 → `CP932`、51932 → `EUC-JP` など)。

macOS には「ANSI コードページ」の概念がなく、既定の文字コードは UTF-8 なので、
`CP_ACP` と `CP_OEMCP` は UTF-8 として扱います。Shift_JIS 固有の処理は、既存コードが
`CP_SJIS` (932) を明示しているので影響しません。

### 4.5 文字幅の計算

サクラエディタは文字の半角・全角の判定や表示幅の計算に、GDI の `GetTextExtentPoint32` で
実際のフォントの幅を測っています。

現段階では実フォントを使わず、Unicode の East Asian Width に従って
「半角 = フォントの高さの半分、全角 = フォントの高さ」の幅を返す仮実装 (`gdi_fallback.cpp`) にしています。
GUI を移植する段階で CoreText による実測に置き換えます。

### 4.6 共有メモリから文字幅キャッシュを切り離す

Windows 版は全プロセスで共有するメモリ (`DLLSHAREDATA`) に文字幅のキャッシュを置いています。
`DLLSHAREDATA` はエディタのほぼすべての設定を含む巨大な構造体で、これに依存すると
文字コード処理を移植するだけでも全体が必要になります。

`charcode.cpp` からの参照を `GetSharedCharWidthCache()` という関数経由に変え、
Windows 版の実体は `DLLSHAREDATA.cpp` に、非 Windows 版はプロセス内の領域に置いています。
今後も「コア部分 → `DLLSHAREDATA`」の依存は、同じように関数で切り離していきます。

### 4.7 文字列リソース

Windows 版はメッセージを .rc の STRINGTABLE からリソースとして読み込みます。
非 Windows 版では、ビルド時に `rc_string_table.py` で .rc / .rc2 から文字列を取り出し、
C++ の配列として埋め込みます。日本語 (本体) と英語 (en-US) に対応し、
`sakura::platform::SetUiLanguage()` で切り替えます。

.rc を唯一の原本とすることで、Windows 版と同じ翻訳をそのまま使えます。

### 4.8 メッセージボックス

GUI がない段階では、`MessageBox` は内容を標準エラーに出力し、
「いいえ」「キャンセル」のような否定側の回答を返します。確認なしで破壊的な処理
(上書き保存など) が進むことを避けるためです。

### 4.9 Windows 専用の UI コードの扱い

コア部分のファイルに UI のコードが混ざっている場合 (例: `CCodePage.cpp` のコンボボックス設定)、
その部分を `#ifdef _WIN32` で囲み、「UI 層へ移す」旨のコメントを付けています。
`#ifdef` は増やしすぎると読みにくくなるので、GUI を移植する段階で UI 層のファイルへ移動します。

---

## 5. GUI の移植方針 (今後)

GUI は **AppKit (Cocoa) と CoreText を Objective-C++ から使って実装する**ことを推奨します。

- **日本語入力**: テキストエディタとして最も重要です。AppKit の `NSTextInputClient` を
  実装すれば、変換中の文字の表示や候補ウィンドウの位置合わせを OS の標準どおりに扱えます。
- **描画**: `CEditView` の描画は GDI の呼び出しに強く依存しています。描画処理を
  「テキストの描画」「矩形の塗りつぶし」などの小さなインターフェースにまとめ、
  Windows は GDI、macOS は CoreText / CoreGraphics で実装します。
- **Qt などのクロスプラットフォーム GUI** も候補ですが、日本語入力の細かな挙動、
  macOS らしい操作感、配布サイズの面で、エディタ本体には AppKit が適すると考えます。

### 2 プロセスモデル

Windows 版は「コントロールプロセス + 編集ウィンドウごとのプロセス」の構成で、
共有メモリで状態を共有しています。macOS では 1 つのアプリが複数のウィンドウを持つのが標準なので、
**1 プロセス・複数ウィンドウ**にすることを推奨します。`DLLSHAREDATA` は共有メモリではなく、
プロセス内のオブジェクトとして持てば済みます。

---

## 6. ビルドとテスト

### 必要なもの

- macOS 14 以降、Xcode 15 以降 (C++20 の `<format>` と `std::pmr` を使うため)
- CMake 3.16 以降、Python 3
- GoogleTest (`brew install googletest`)

Linux (GCC 13 / Clang 18 で確認) でも同じ手順でビルドできます。
GoogleTest は `apt install libgtest-dev libgmock-dev` で導入します。

### 手順

```bash
cmake -S . -B build/portable -DCMAKE_BUILD_TYPE=Debug
cmake --build build/portable --parallel
ctest --test-dir build/portable --output-on-failure
```

Windows 以外で CMake を実行すると、ルートの `CMakeLists.txt` は `src/portable` だけをビルドします。
Windows でのビルド手順は変わりません。

### テストの状況

`tests_portable` は 290 件のテストを実行し、すべて成功します。内訳は次のとおりです。

- 移植レイヤーのテスト: CRT 互換関数、コードページ変換、時刻、GDI 代替、文字列リソースなど
- tests1 から流用したテスト: `CEol`, `CMemory`, `CNativeW`, `codechecker`, `CDecode`, `CWordParse` など 14 ファイル

tests1 のテストのうち次の 5 件は、4.1 節で述べた BMP 外の文字リテラルが原因で
非 Windows 環境では失敗するため、`ctest` では除外しています。エディタ本体の不具合ではありません。

- `CNativeW.GetSizeOfChar_SurrogatePair`
- `CNativeW.GetSizeOfChar_IVS`
- `CNativeW.GetCharPrev_Bugs_Preview`
- `ConvertToUtf32.SurrogatePair`
- `IsVariationSelector.VariationSelectorCheck`

テストコードのリテラルを `{ 0xD83D, 0xDEB9 }` のようなコード単位の配列に書き換えれば、
両方の環境で通るようになります。

---

## 7. sakura_core に加えた変更

いずれも Windows 版の動作は変わりません。

| ファイル | 変更内容 | 理由 |
|---|---|---|
| `basis/CMyString.h` | `GetDirPath()` で `path::wstring()` を使う | 4.3 節 |
| `CSelectLang.h`, `prop/CPropComWin.cpp` | `GetDllName()` が `std::wstring` を返すようにする | 4.3 節 |
| `charset/charcode.h`, `charcode.cpp`, `env/DLLSHAREDATA.cpp` | 文字幅キャッシュを `GetSharedCharWidthCache()` 経由で参照する | 4.6 節 |
| `charset/CCodePage.cpp` | コンボボックス関連を `#ifdef _WIN32` で囲む | 4.9 節 |
| `convert/convert_util2.h` | `sizeof(CHAR_TYPE) == 2` を `std::is_same_v<CHAR_TYPE, wchar_t>` にする | 4.1 節 |
| `convert/CDecode_UuDecode.h` | 必要なヘッダー (`basis/CMyString.h`) をインクルードする | プリコンパイル済みヘッダー頼みだった |
| `src/test/cpp/tests1/test-statictype.cpp` | `path` を `wstring()` で比較する | 4.3 節 |

---

## 8. 今後の作業

優先度の高い順に並べています。各段階で `SAKURA_PORTABLE_CORE_SOURCES` にファイルを追加し、
対応する tests1 のテストを `tests_portable` に加えていきます。

1. **行データとレイアウト** (`doc/logic/CDocLineMgr`, `doc/layout/`)
   `CDocLineMgr.cpp` は `util/window.h` などの UI ヘッダーに依存しているので、依存を切り離す。
2. **ファイル入出力** (`io/CFile`, `io/CFileLoad`, `util/file.cpp`)
   Win32 のファイル API を POSIX で実装し、UTF-16 の読み書きを 2 バイト単位にする (4.1 節)。
3. **設定ファイル** (`env/CProfile`, `env/CShareData_IO`)
   ini 形式の読み書き。保存先は `~/Library/Application Support/sakura/` とする。
4. **検索** (`extmodule/CBregexp`)
   Windows 版は bregonig.dll を動的に読み込んでいる。macOS では Onigmo を直接リンクする。
5. **描画と文字幅のインターフェース化** (5 章)
   `gdi_fallback.cpp` を CoreText による実装に置き換える。
6. **GUI** (5 章)
   最初の目標は「ファイルを開いて表示・編集・保存できる 1 ウィンドウ」とする。

### 未移植の主な機能

マクロ (WSH, PPA は Windows 専用で、移植対象外の可能性が高い)、DLL プラグイン、
印刷、タグジャンプ (ctags)、比較 (diff)、Migemo、Grep、タスクトレイ。
