# 非 Windows 環境 (macOS / Linux) 向けのビルド定義
#
# サクラエディタのうち OS に依存しないコア部分 (文字コード変換・メモリ管理・
# 文字列変換など) を静的ライブラリ sakura_portable_core としてビルドし、
# GoogleTest によるテスト tests_portable を作成する。
#
# GUI はまだ移植していないため、エディタ本体の実行ファイルは作成しない。
# 移植方針は docs/macos-port.md を参照。

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SAKURA_CORE_DIR "${CMAKE_SOURCE_DIR}/sakura_core")
set(SAKURA_PORTABLE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(SAKURA_PORTABLE_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")

find_package(Python3 REQUIRED COMPONENTS Interpreter)

# 機能コード定義ヘッダーを生成する (Windows ビルドと同じスクリプトを使う)
foreach(mode define enum)
  set(out "${SAKURA_PORTABLE_GEN_DIR}/Funccode_${mode}.h")
  set(extra "")
  if(mode STREQUAL "enum")
    set(extra "-enum=EFunctionCode")
  endif()
  add_custom_command(
    OUTPUT "${out}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${SAKURA_PORTABLE_GEN_DIR}"
    COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_SOURCE_DIR}/src/main/py/header_make.py"
      -in=${SAKURA_CORE_DIR}/Funccode_x.hsrc
      -out=${out}
      -mode=${mode}
      ${extra}
    DEPENDS
      "${CMAKE_SOURCE_DIR}/src/main/py/header_make.py"
      "${SAKURA_CORE_DIR}/Funccode_x.hsrc"
    COMMENT "Generating Funccode_${mode}.h"
    VERBATIM
  )
  list(APPEND SAKURA_PORTABLE_GENERATED_HEADERS "${out}")
endforeach()

# 大文字小文字を区別するファイルシステム (Linux) 向けに
# <windows.h> を <Windows.h> と同じ内容で用意する。
file(MAKE_DIRECTORY "${SAKURA_PORTABLE_GEN_DIR}")
file(WRITE "${SAKURA_PORTABLE_GEN_DIR}/windows.h"
  "#pragma once\n#include \"sakura_platform/win32_compat.h\"\n")

# 文字列リソースを .rc から取り出す (Windows 版の STRINGTABLE と同じ内容になる)
foreach(lang_rc
    "ja-JP|${SAKURA_CORE_DIR}/sakura_rc"
    "en-US|${CMAKE_SOURCE_DIR}/sakura_lang/sakura_rc_en-US")
  string(REPLACE "|" ";" lang_rc "${lang_rc}")
  list(GET lang_rc 0 lang)
  list(GET lang_rc 1 rc)
  set(out "${SAKURA_PORTABLE_GEN_DIR}/strings_${lang}.inc")
  add_custom_command(
    OUTPUT "${out}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${SAKURA_PORTABLE_GEN_DIR}"
    COMMAND ${Python3_EXECUTABLE} "${SAKURA_PORTABLE_DIR}/tools/rc_string_table.py" "${out}" "${rc}.rc" "${rc}.rc2"
    DEPENDS "${SAKURA_PORTABLE_DIR}/tools/rc_string_table.py" "${rc}.rc" "${rc}.rc2"
    COMMENT "Generating strings_${lang}.inc"
    VERBATIM
  )
  list(APPEND SAKURA_PORTABLE_GENERATED_HEADERS "${out}")
endforeach()

add_custom_target(sakura_portable_generate DEPENDS ${SAKURA_PORTABLE_GENERATED_HEADERS})

# 移植レイヤー (Win32 API・MSVC CRT の代替実装)
set(SAKURA_PORTABLE_PLATFORM_SOURCES
  ${SAKURA_PORTABLE_DIR}/src/app_globals.cpp
  ${SAKURA_PORTABLE_DIR}/src/crt_compat.cpp
  ${SAKURA_PORTABLE_DIR}/src/gdi_fallback.cpp
  ${SAKURA_PORTABLE_DIR}/src/load_string.cpp
  ${SAKURA_PORTABLE_DIR}/src/message_box.cpp
  ${SAKURA_PORTABLE_DIR}/src/shared_char_width.cpp
  ${SAKURA_PORTABLE_DIR}/src/text_width.cpp
  ${SAKURA_PORTABLE_DIR}/src/win32_compat.cpp
)

# sakura_core のうち、移植レイヤーの上でビルドできるソース
set(SAKURA_PORTABLE_CORE_SOURCES
  ${SAKURA_CORE_DIR}/basis/CEol.cpp
  ${SAKURA_CORE_DIR}/basis/CFileExt.cpp
  ${SAKURA_CORE_DIR}/basis/CLaxInteger.cpp
  ${SAKURA_CORE_DIR}/basis/CMyPoint.cpp
  ${SAKURA_CORE_DIR}/basis/CMyRect.cpp
  ${SAKURA_CORE_DIR}/basis/CMySize.cpp
  ${SAKURA_CORE_DIR}/basis/CMyString.cpp
  ${SAKURA_CORE_DIR}/basis/CStrictPoint.cpp
  ${SAKURA_CORE_DIR}/basis/CStrictRange.cpp
  ${SAKURA_CORE_DIR}/basis/CStrictRect.cpp
  ${SAKURA_CORE_DIR}/basis/GrepInfo.cpp
  ${SAKURA_CORE_DIR}/basis/SakuraBasis.cpp
  ${SAKURA_CORE_DIR}/charset/CCesu8.cpp
  ${SAKURA_CORE_DIR}/charset/CCodeBase.cpp
  ${SAKURA_CORE_DIR}/charset/CCodeFactory.cpp
  ${SAKURA_CORE_DIR}/charset/CCodeMediator.cpp
  ${SAKURA_CORE_DIR}/charset/CCodePage.cpp
  ${SAKURA_CORE_DIR}/charset/CEuc.cpp
  ${SAKURA_CORE_DIR}/charset/CJis.cpp
  ${SAKURA_CORE_DIR}/charset/CLatin1.cpp
  ${SAKURA_CORE_DIR}/charset/CShiftJis.cpp
  ${SAKURA_CORE_DIR}/charset/CUnicode.cpp
  ${SAKURA_CORE_DIR}/charset/CUnicodeBe.cpp
  ${SAKURA_CORE_DIR}/charset/CUtf7.cpp
  ${SAKURA_CORE_DIR}/charset/CUtf8.cpp
  ${SAKURA_CORE_DIR}/charset/CharsetDetector.cpp
  ${SAKURA_CORE_DIR}/charset/charcode.cpp
  ${SAKURA_CORE_DIR}/charset/charset.cpp
  ${SAKURA_CORE_DIR}/charset/codechecker.cpp
  ${SAKURA_CORE_DIR}/charset/codeutil.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_CodeAutoToSjis.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_CodeFromSjis.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_CodeToSjis.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_HaneisuToZeneisu.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_HankataToZenhira.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_HankataToZenkata.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_SpaceToTab.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_TabToSpace.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_ToHankaku.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_ToLower.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_ToUpper.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_ToZenhira.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_ToZenkata.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_Trim.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_ZeneisuToHaneisu.cpp
  ${SAKURA_CORE_DIR}/convert/CConvert_ZenkataToHankata.cpp
  ${SAKURA_CORE_DIR}/convert/CDecode_Base64Decode.cpp
  ${SAKURA_CORE_DIR}/convert/CDecode_UuDecode.cpp
  ${SAKURA_CORE_DIR}/convert/convert_util.cpp
  ${SAKURA_CORE_DIR}/convert/convert_util2.cpp
  ${SAKURA_CORE_DIR}/debug/CRunningTimer.cpp
  ${SAKURA_CORE_DIR}/debug/Debug1.cpp
  ${SAKURA_CORE_DIR}/debug/Debug2.cpp
  ${SAKURA_CORE_DIR}/doc/logic/CDocLine.cpp
  ${SAKURA_CORE_DIR}/io/CBinaryStream.cpp
  ${SAKURA_CORE_DIR}/io/CIoBridge.cpp
  ${SAKURA_CORE_DIR}/io/CTextStream.cpp
  ${SAKURA_CORE_DIR}/mem/CMemory.cpp
  ${SAKURA_CORE_DIR}/mem/CNative.cpp
  ${SAKURA_CORE_DIR}/mem/CNativeA.cpp
  ${SAKURA_CORE_DIR}/mem/CNativeW.cpp
  ${SAKURA_CORE_DIR}/mem/CRecycledBuffer.cpp
  ${SAKURA_CORE_DIR}/outline/CFuncInfo.cpp
  ${SAKURA_CORE_DIR}/outline/CFuncInfoArr.cpp
  ${SAKURA_CORE_DIR}/parse/CWordParse.cpp
  ${SAKURA_CORE_DIR}/parse/DetectIndentationStyle.cpp
  ${SAKURA_CORE_DIR}/util/relation_tool.cpp
  ${SAKURA_CORE_DIR}/util/string_ex.cpp
  ${SAKURA_CORE_DIR}/util/string_ex2.cpp
  ${SAKURA_CORE_DIR}/util/tchar_template.cpp
  ${SAKURA_CORE_DIR}/util/zoom.cpp
)

add_library(sakura_portable_core STATIC
  ${SAKURA_PORTABLE_PLATFORM_SOURCES}
  ${SAKURA_PORTABLE_CORE_SOURCES}
)
add_dependencies(sakura_portable_core sakura_portable_generate)

# インクルード順序が重要:
# sakura_core/StdAfx.h や <Windows.h> より先に src/portable/include の代替ヘッダーを見つけさせる。
target_include_directories(sakura_portable_core
  PUBLIC
    "${SAKURA_PORTABLE_DIR}/include"
    "${SAKURA_PORTABLE_GEN_DIR}"
    "${SAKURA_CORE_DIR}"
    "${CMAKE_SOURCE_DIR}/src/main/cpp"
    "${CMAKE_SOURCE_DIR}/src/main/resources"
)

target_compile_definitions(sakura_portable_core
  PUBLIC
    SAKURA_PORTABLE=1
    UNICODE
    _UNICODE
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG>
)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  # 既存コードは MSVC 向けに書かれており大量の警告が出るため、移植レイヤー以外は抑制する。
  set_source_files_properties(${SAKURA_PORTABLE_CORE_SOURCES}
    PROPERTIES COMPILE_OPTIONS "-w"
  )
  set_source_files_properties(${SAKURA_PORTABLE_PLATFORM_SOURCES}
    PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra"
  )
endif()

# コードページ変換に iconv を使う (macOS では libiconv、Linux では glibc 内蔵)
find_package(Iconv REQUIRED)
target_link_libraries(sakura_portable_core PUBLIC Iconv::Iconv)

# テスト
option(SAKURA_PORTABLE_BUILD_TESTS "Build tests for the portable core" ON)
if(SAKURA_PORTABLE_BUILD_TESTS)
  add_subdirectory(test)
endif()
