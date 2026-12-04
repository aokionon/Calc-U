#pragma once
#include <cstdint>
#include <string>
#include <vector>

// ── Katakana typed on the Japanese PC-1500 (model PC-1500(JP)) ───────────
//
// With the kana option (CE-156 / CE-157) loaded and the カナ key on (KANA
// lit), the ROM turns a key into the kana that the option's table gives it.
// The kana beside each key on the Japanese faceplate, as the CE-156 types
// them (measured; SHIFT for the small kana, ヲ and the punctuation):
//
//   Q ﾇ  W ﾌ  E ｱ/ｧ  R ｳ/ｩ  T ｴ/ｪ  Y ｵ/ｫ  U ﾔ/ｬ  I ﾕ/ｭ  O ﾖ/ｮ  P ﾜ/ｦ
//   A ﾀ  S ﾃ  D ｲ/ｨ  F ｽ  G ｶ  H ﾝ  J ﾅ  K ﾆ  L ﾗ
//   Z ﾁ  X ﾄ  C ｼ  V ﾊ  B ｷ  N ｸ  M ﾏ  ( ﾉ  ) ﾘ
//   1 ﾚ  2 ｹ  3 ﾑ/｣  4 ｾ  5 ﾞ  6 ﾟ/｢  7 ﾎ  8 ﾍ  9 ｰ  0 ﾐ  . ﾓ  = ﾈ/､  + ﾙ/｡
//   RSV ﾂ/ｯ  RCL ｻ  ↓ ｿ  ↑ ﾋ  ENTER ｺ  ◄ ﾛ  ► ﾒ/･
//
// Half-width katakana are U+FF61-FF9F (JIS X 0201 A1H-DFH). The typed text
// may hold full-width katakana or hiragana too (an input method's commit):
// pc1500KanaOf() makes them half-width, a voiced kana two characters.

struct KanaKey {
    const char* key;   // the key ID
    bool shift;
};

/// The key of a half-width katakana, or nullptr for none.
inline const KanaKey* pc1500KanaKey(char32_t c) {
    static const KanaKey table[0x3F] = {
        /* FF61 ｡ */ {"+", true},  /* FF62 ｢ */ {"6", true},  /* FF63 ｣ */ {"3", true},
        /* FF64 ､ */ {"=", true},  /* FF65 ･ */ {"right", true},
        /* FF66 ｦ */ {"p", true},  /* FF67 ｧ */ {"e", true},  /* FF68 ｨ */ {"d", true},
        /* FF69 ｩ */ {"r", true},  /* FF6A ｪ */ {"t", true},  /* FF6B ｫ */ {"y", true},
        /* FF6C ｬ */ {"u", true},  /* FF6D ｭ */ {"i", true},  /* FF6E ｮ */ {"o", true},
        /* FF6F ｯ */ {"rsv", true},
        /* FF70 ｰ */ {"9", false},
        /* FF71 ｱ */ {"e", false}, /* ｲ */ {"d", false}, /* ｳ */ {"r", false}, /* ｴ */ {"t", false}, /* ｵ */ {"y", false},
        /* FF76 ｶ */ {"g", false}, /* ｷ */ {"b", false}, /* ｸ */ {"n", false}, /* ｹ */ {"2", false}, /* ｺ */ {"enter", false},
        /* FF7B ｻ */ {"rcl", false}, /* ｼ */ {"c", false}, /* ｽ */ {"f", false}, /* ｾ */ {"4", false}, /* ｿ */ {"down", false},
        /* FF80 ﾀ */ {"a", false}, /* ﾁ */ {"z", false}, /* ﾂ */ {"rsv", false}, /* ﾃ */ {"s", false}, /* ﾄ */ {"x", false},
        /* FF85 ﾅ */ {"j", false}, /* ﾆ */ {"k", false}, /* ﾇ */ {"q", false}, /* ﾈ */ {"=", false}, /* ﾉ */ {"(", false},
        /* FF8A ﾊ */ {"v", false}, /* ﾋ */ {"up", false}, /* ﾌ */ {"w", false}, /* ﾍ */ {"8", false}, /* ﾎ */ {"7", false},
        /* FF8F ﾏ */ {"m", false}, /* ﾐ */ {"0", false}, /* ﾑ */ {"3", false}, /* ﾒ */ {"right", false}, /* ﾓ */ {".", false},
        /* FF94 ﾔ */ {"u", false}, /* ﾕ */ {"i", false}, /* ﾖ */ {"o", false},
        /* FF97 ﾗ */ {"l", false}, /* ﾘ */ {")", false}, /* ﾙ */ {"+", false}, /* ﾚ */ {"1", false}, /* ﾛ */ {"left", false},
        /* FF9C ﾜ */ {"p", false}, /* FF9D ﾝ */ {"h", false},
        /* FF9E ﾞ */ {"5", false}, /* FF9F ﾟ */ {"6", false},
    };
    if (c < 0xFF61 || c > 0xFF9F) return nullptr;
    return &table[c - 0xFF61];
}

/// A katakana, hiragana, kana punctuation or long-vowel mark, full or half
/// width, as the half-width katakana that type it (ガ → ｶﾞ); empty for any
/// other character.
inline std::u32string pc1500KanaOf(char32_t c) {
    static const char32_t kFull[] = U"。「」、・ヲァィゥェォャュョッーアイウエオカキクケコサシスセソタチツテトナニヌネノハヒフヘホマミムメモヤユヨラリルレロワン゛゜";
    if (c >= 0xFF61 && c <= 0xFF9F) return std::u32string(1, c);
    if (c >= 0x3041 && c <= 0x3096) c += 0x60;   // hiragana → katakana
    if (c == 0x3099 || c == 0x309B) return U"ﾞ";
    if (c == 0x309A || c == 0x309C) return U"ﾟ";
    for (std::size_t i = 0; kFull[i]; ++i)
        if (kFull[i] == c) return std::u32string(1, static_cast<char32_t>(0xFF61 + i));
    // Voiced and semi-voiced: the plain kana and ﾞ or ﾟ.
    static const char32_t kVoiced[] = U"ガギグゲゴザジズゼゾダヂヅデドバビブベボ";
    static const char32_t kVoicedBase[] = U"カキクケコサシスセソタチツテトハヒフヘホ";
    static const char32_t kSemi[] = U"パピプペポ";
    static const char32_t kSemiBase[] = U"ハヒフヘホ";
    for (std::size_t i = 0; kVoiced[i]; ++i)
        if (kVoiced[i] == c) return pc1500KanaOf(kVoicedBase[i]) + U"ﾞ";
    for (std::size_t i = 0; kSemi[i]; ++i)
        if (kSemi[i] == c) return pc1500KanaOf(kSemiBase[i]) + U"ﾟ";
    if (c == U'ヴ') return U"ｳﾞ";
    static const char32_t kSmallOther[] = U"ヮヵヶ";   // no small form on the machine
    static const char32_t kSmallBase[] = U"ワカケ";
    for (std::size_t i = 0; kSmallOther[i]; ++i)
        if (kSmallOther[i] == c) return pc1500KanaOf(kSmallBase[i]);
    if (c == 0x30FB || c == 0xFF65) return U"･";
    return {};
}
