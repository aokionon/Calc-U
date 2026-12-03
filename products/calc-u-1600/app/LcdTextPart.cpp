#include "app/LcdTextPart.hpp"

#include <variant>

#include "Display/DisplayOutputText.hpp"
#include "app/SharpDisplayLines.hpp"

namespace cu1600 {

void LcdTextPart::machineChanged(calcu::sessions::SessionContext& c) {
    if (calcu::machine::Machine* m = c.machine()) {
        font_ = sharpLcdFont(*m);
        fontKey_ = sharpLcdFontKey(*m);
        glyphs_ = glyphFontOf(font_);
        cursor_ = lcdCursorOf(*m);
    } else {
        font_ = LcdFont{};
        fontKey_ = 0;
        glyphs_ = calcu::harness::GlyphFont{};
        cursor_.reset();
    }
}

void LcdTextPart::beforeFlush(calcu::sessions::SessionContext& c) {
    calcu::machine::Machine* m = c.machine();
    // The PC-1500's second character set lives in RAM: a font loaded,
    // switched on or off since, builds the font again.
    if (m) {
        const std::uint64_t key = sharpLcdFontKey(*m);
        if (key != fontKey_) {
            font_ = sharpLcdFont(*m);
            fontKey_ = key;
            glyphs_ = glyphFontOf(font_);
        }
    }
    cursor_ = m ? lcdCursorOf(*m) : std::nullopt;
}

calcu::harness::DisplayText LcdTextPart::read(const calcu::machine::DisplayOutput& o,
                                              const calcu::machine::MachineDescriptor& d) const {
    const auto* f = std::get_if<calcu::machine::DotMatrixFrame>(&o.frame);
    if (!f || !cursor_ || !o.on) return displayLines(o, d, glyphs_);
    calcu::machine::DisplayOutput uncovered = o;
    uncovered.frame = uncoverCursor(*f, font_, *cursor_);
    return displayLines(uncovered, d, glyphs_);
}

} // namespace cu1600
