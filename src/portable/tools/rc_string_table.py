#!/usr/bin/env python3
# Copyright (C) 2026, Sakura Editor Organization
# SPDX-License-Identifier: Zlib
"""リソーススクリプト (.rc / .rc2) の STRINGTABLE を C++ の配列初期化子に変換する。

Windows 以外の環境ではリソース DLL を読み込めないため、
ビルド時に .rc から文字列を取り出して実行ファイルに埋め込む。

出力は `{ ID, L"文字列" },` の並びで、ID は sakura_rc.h と
Funccode_define.h のマクロ名のまま出力する (値の解決はコンパイラーに任せる)。

.rc2 ではアプリ名などをマクロ (#define) と条件 (#ifdef) で組み立てているので、
プリプロセッサー指令も文字列リテラルをワイド文字列に直して出力する。
ただし Windows 固有のマクロ _WIN64 は SAKURA_RC_64BIT (64bit 環境なら定義される) に読み替える。

usage: rc_string_table.py <output.inc> <input.rc> [<input.rc2> ...]
"""

import re
import sys

IDENT_RE = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
DIRECTIVE_RE = re.compile(r'^\s*#\s*(define|undef|if|ifdef|ifndef|elif|else|endif)\b(.*)$')

# ディレクティブ中の Windows 固有マクロの読み替え
MACRO_RENAMES = {
    '_WIN64': 'SAKURA_RC_64BIT',
}

# 出力しないマクロ (リソースエディタ用)
IGNORED_DEFINES = {
    'APSTUDIO_READONLY_SYMBOLS',
    'APSTUDIO_HIDDEN_SYMBOLS',
}


def read_rc(path):
    """.rc ファイルを読み込む。UTF-16 (BOM 付き/なし) と UTF-8 に対応する。"""
    raw = open(path, 'rb').read()
    if raw.startswith(b'\xff\xfe') or raw.startswith(b'\xfe\xff'):
        text = raw.decode('utf-16')
    elif len(raw) >= 2 and raw[1] == 0:
        text = raw.decode('utf-16-le')
    else:
        text = raw.decode('utf-8-sig')
    return text.replace('\r\n', '\n').replace('\r', '\n').split('\n')


def read_rc_string(text, pos):
    """text[pos] から始まる RC の文字列リテラルを読み、(C++ のワイド文字列リテラル, 次の位置) を返す。

    RC では二重引用符を "" と書くので \\" に置き換える。
    それ以外のエスケープ (\\n, \\t, \\\\ など) は C++ と同じなのでそのまま使う。
    """
    assert text[pos] == '"'
    i = pos + 1
    out = []
    while i < len(text):
        c = text[i]
        if c == '\\' and i + 1 < len(text):
            out.append(text[i:i + 2])
            i += 2
        elif c == '"':
            if i + 1 < len(text) and text[i + 1] == '"':
                out.append('\\"')
                i += 2
            else:
                return 'L"' + ''.join(out) + '"', i + 1
        else:
            out.append(c)
            i += 1
    raise ValueError(f'unterminated string: {text}')


def convert_tokens(text, stop_at_comment=True):
    """文字列リテラルと識別子の並びを C++ の式に変換する。

    @return (変換結果, 文字列リテラルか識別子を 1 つ以上含むか)
    """
    parts = []
    i = 0
    while i < len(text):
        c = text[i]
        if c.isspace():
            i += 1
        elif c == '"':
            lit, i = read_rc_string(text, i)
            parts.append(lit)
        elif text.startswith('//', i) and stop_at_comment:
            break
        else:
            m = IDENT_RE.match(text, i)
            if m:
                parts.append(MACRO_RENAMES.get(m.group(0), m.group(0)))
                i = m.end()
            else:
                # 演算子など (ディレクティブの条件式) はそのまま出力する
                parts.append(c)
                i += 1
    return ' '.join(parts), bool(parts)


def convert_directive(kind, rest, defined):
    """プリプロセッサー指令を変換する。出力しない場合は None を返す。

    @param defined 定義したマクロ名を追加する集合 (出力の最後で #undef するため)
    """
    rest = rest.strip()
    if kind == 'define':
        name = IDENT_RE.match(rest)
        if not name or name.group(0) in IGNORED_DEFINES:
            return None
        defined.add(name.group(0))
    body, _ = convert_tokens(rest)
    # 条件式の演算子 (||, &&, ( ) など) をトークン単位に分けたのを詰め直す
    body = body.replace('| |', '||').replace('& &', '&&')
    return f'#{kind} {body}'.rstrip()


def parse(lines, out, defined):
    state = None  # None / 'header' / 'body'
    pending_id = None
    for lineno, line in enumerate(lines, 1):
        s = line.strip()

        m = DIRECTIVE_RE.match(line)
        if m:
            directive = convert_directive(m.group(1), m.group(2), defined)
            if directive:
                out.append(directive)
            continue

        if state is None:
            if s == 'STRINGTABLE' or s.startswith('STRINGTABLE '):
                state = 'header'
            continue
        if state == 'header':
            if s in ('BEGIN', '{'):
                state = 'body'
            continue

        # STRINGTABLE の中
        if not s or s.startswith('//'):
            continue
        if s in ('END', '}'):
            if pending_id:
                raise ValueError(f'line {lineno}: string for {pending_id} is missing')
            state = None
            continue

        if pending_id:
            ident = pending_id
            value_text = s
            pending_id = None
        else:
            m = IDENT_RE.match(s)
            if not m:
                raise ValueError(f'line {lineno}: unexpected text: {s}')
            ident = m.group(0)
            value_text = s[m.end():].lstrip().lstrip(',')

        value, has_value = convert_tokens(value_text)
        if not has_value:
            # ID と文字列が別の行に書かれている
            pending_id = ident
            continue
        out.append(f'{{ {ident}, {value} }},')


def main(argv):
    if len(argv) < 3:
        print(__doc__, file=sys.stderr)
        return 2
    out = [
        '// このファイルは rc_string_table.py が自動生成する。編集しないこと。',
        '#if INTPTR_MAX == INT64_MAX',
        '#define SAKURA_RC_64BIT',
        '#endif',
    ]
    defined = set()
    for path in argv[2:]:
        out.append(f'// {path.replace(chr(92), "/").split("/")[-1]}')
        parse(read_rc(path), out, defined)
    # 他の .inc と同じ翻訳単位に取り込めるよう、定義したマクロを取り消す
    for name in sorted(defined) + ['SAKURA_RC_64BIT']:
        out.append(f'#undef {name}')
    with open(argv[1], 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
