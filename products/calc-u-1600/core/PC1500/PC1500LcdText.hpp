#pragma once
#include <cstdint>
#include <optional>
#include <utility>

#include "../Display/LcdCharsets.hpp"
#include "../Utf8.hpp"
#include "../Display/LcdText.hpp"
#include "PC1500Machine.hpp"
#include "PC1500Screenshot.hpp"

// The PC-1500/1500A screen as text -- see core/Display/LcdText.hpp.
//
// Font: CHARSET at FCA0H, 5 bytes per character for 20H-7FH, column-wise
// (PC-1500_ROM-A0x.lh5801.asm; CHAR_2_ADDR, EE48H, computes FC00H + 5 x
// code). CHAR_OUT_2 (ED5BH) writes the 5 columns plus a blank one, and
// CHAR_OUT advances the column by 6. Codes 80H and up come from the
// second character set at (KATACHAR), which lives outside the ROM, so they
// are read from there when the second set is on (below).
//
// Plain text: ASCII, except where CHARSET draws another sign -- 27H a
// bracket box, 5BH a root, 5CH a yen sign, 5DH a pi, 7FH a full block.
//
// Cursor: WAIT_4_KB (E315H) blinks the cursor cell between glyph 7FH and
// the character saved in BLNKD_CHAR_CODE (787DH); CURSOR_BLNK (787CH) bit 0
// = blinking enabled, bit 7 = 7FH shown now.

// Second character set (the Japanese kana option: the CE-156 tape or the
// CE-157 module). CHAR_2_ADDR_4 (EE5AH) draws a code 80H-FFH from
// (KATACHAR, 785EH) x 100H + 5 x (code - 80H) when (KATAFLAGS, 785DH)
// shifted left is zero, i.e. bits 0-6 clear; bit 7 sets PV for the read.
// The cold start sets KATAFLAGS to FFH (E06EH): no second set. CE-156 puts
// its font at RAM start + 200H and sets KATACHAR to its page. The codes,
// from the Japanese manual's character code table: 80H-A0H 33 kanji,
// A1H-DFH JIS X 0201 katakana, E0H-E5H six more kanji.
inline constexpr char32_t kPc1500Kanji80[] = {
    U'上', U'下', U'左', U'右', U'入', U'出', U'大', U'小', U'中', U'百', U'千', U'万', U'品', U'時', U'分', U'秒',
    U'日', U'月', U'火', U'水', U'木', U'金', U'土', U'生', U'年', U'台', U'人', U'名', U'本', U'点', U'円', U'氏',
    U'印'};
inline constexpr char32_t kPc1500KanjiE0[] = {U'明', U'治', U'正', U'昭', U'和', U'才'};

/// The second set's Unicode character for a code, 0 when it has none.
inline constexpr char32_t pc1500SecondSetChar(uint8_t code) {
    if (code >= 0x80 && code <= 0xA0) return kPc1500Kanji80[code - 0x80];
    if (code >= 0xE0 && code <= 0xE5) return kPc1500KanjiE0[code - 0xE0];
    return jisX0201Kana(code);
}

/// Where the ROM reads the second set now, or nothing while it is off.
inline std::optional<uint16_t> pc1500SecondSetBase(const PC1500Machine& machine) {
    if ((machine.debugPeek(0x785D) & 0x7F) != 0) return std::nullopt;
    return uint16_t(machine.debugPeek(0x785E) << 8);
}

/// The cell the ROM draws for a code, from the font; nothing for a code
/// the font does not hold.
inline std::optional<LcdCell> pc1500GlyphCell(const LcdFont& font, uint8_t code) {
    for (const LcdGlyph& g : font.glyphs)
        if (g.code == code) return g.cell;
    return std::nullopt;
}

inline LcdFont pc1500LcdFont(const PC1500Machine& machine) {
    LcdFont font;
    font.cellHeight = 7;
    const PC1500Memory& mem = machine.memory(); // ROM: never written
    for (int code = 0x20; code < 0x80; ++code) {
        LcdCell cell{};
        for (int i = 0; i < 5; ++i) cell[i] = mem.peek(uint16_t(0xFCA0 + (code - 0x20) * 5 + i));
        font.glyphs.push_back({uint8_t(code), cell, std::string(1, char(code))});
    }
    const std::pair<uint8_t, char32_t> drawn[] = {
        {0x27, U'\u25A1'}, {0x5B, U'\u221A'}, {0x5C, U'\u00A5'}, {0x5D, U'\u03C0'}, {0x7F, U'\u2588'}};
    for (const auto& [code, ch] : drawn) font.glyphs[code - 0x20].text = encodeUtf8(ch);
    font.cursorShapes = {font.glyphs.back().cell}; // 7FH
    // The second set after the first, so a shape both sets draw reads as
    // the first set's character. A blank cell (no font loaded there) is no
    // glyph.
    if (const auto base = pc1500SecondSetBase(machine)) {
        for (int code = 0x80; code <= 0xFF; ++code) {
            const char32_t ch = pc1500SecondSetChar(uint8_t(code));
            if (ch == 0) continue;
            LcdCell cell{};
            bool blank = true;
            for (int i = 0; i < 5; ++i) {
                cell[i] = machine.debugPeek(uint16_t(*base + (code - 0x80) * 5 + i));
                if (cell[i] & 0x7F) blank = false;
            }
            if (!blank) font.glyphs.push_back({uint8_t(code), cell, encodeUtf8(ch)});
        }
    }
    return font;
}

/// RAM through debugPeek() (no side effects), the screen through the
/// display() snapshot.
inline LcdText pc1500LcdText(const PC1500Machine& machine) {
    const LcdFont font = pc1500LcdFont(machine);
    // The cell's position is only kept as a display-RAM address
    // (CURS_POS_NBUF, 787EH); glyph 7FH is no other character's shape, so
    // the first block cell is taken.
    std::optional<LcdCursor> cursor;
    if ((machine.debugPeek(0x787C) & 0x81) == 0x81) {
        const uint8_t code = machine.debugPeek(0x787D);
        cursor = LcdCursor{};
        if (const auto cell = pc1500GlyphCell(font, code)) cursor->under = *cell;
    }
    const PC1500Display disp = machine.display();  // pixels and status from one moment
    LcdText text = parseLcdText(pc1500LcdBitmap(disp, machine.isDisplayOn()), font, cursor);
    text.status = statusWords(disp.statusLine());
    return text;
}
