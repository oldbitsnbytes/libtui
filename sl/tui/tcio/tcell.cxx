
#include <sl/tui/tcio/tcell.h>


namespace sl::tui
{



tcell::tcell(U32 Ch) : d(Ch){}

tcell::tcell(tcell* C): d(C->d){}

tcell::tcell(color::pair cc)
{
    set_colors(cc);
    d |= (ASCII | 0x20) & 0xFF;
}


///
/// @param fg forground color code.
/// @return ref to self.
tcell &tcell::set_fg(color::value fg) { d =( d & ~FGMask) | static_cast<U8>(fg) << FGShift; return *this; }

tcell &tcell::set_bg(color::value bg) { d = (d & ~BGMask) | static_cast<U8>(bg) << BGShift; return *this; }
[[maybe_unused]] tcell &tcell::set_attributes(U32 ch) { d = (d & ~AttrMask) | ch; return *this; }
//[[maybe_unused]] tcell &tcell::set_colors(color::pair &&Ch) { return set_fg(Ch.Bg).set_bg(Ch.Bg); }

[[maybe_unused]] tcell &tcell::set_colors(const color::pair &cp)
{
    d = (d & ~ColorsMask) | (static_cast<U8>(cp.Fg) << FGShift) |( static_cast<U8>(cp.Bg) << BGShift);
    return *this;
}

tcell &tcell::operator=(U32 ch) { d = ch; return *this; }
tcell &tcell::operator=(const U32* ch) { d = *ch; return *this; }


/*!
 * @note : Dans l'evaluation switch-case, si la branche default est executee, cela veut dire que les 'd' ont ete
 *          corrompues car Il ne faut pas qu'il y ait plus d'un bit d'attributs a 1 dans le champs de d UTF.
 * @return std::string.
 */
std::string tcell::utf_str() const
{
    if(d & UTFd)
    {
        switch(d & UTFd)
        {
        case Img:
            return  grapheme::db[glyph_index()];
        // case Accent:
        //     return  AccentFR::Data[AccentFRIndex()];
        case Frame:
            return border_glyphes_set()[box_index()];
        default: break;
            //throw //sys::exception() [//sys::fatal() << " Memory corruption error into tcell data!"];
        }
    }
    std::string s;
    s += ascii();
    return s;
}


/**
 *
 */
tcell& tcell::operator=(char Ch) {
    d = (d & ~CharMask)          // efface l'ancien caractère
         | (Ch & 0xFF)                // injecte le nouveau
         | ASCII;                     // force le flag ASCII
    return *this;
}


color::value tcell::foreground() const { return static_cast<color::value>((d & FGMask) >> FGShift); }
color::value tcell::background() const { return static_cast<color::value>((d & BGMask) >> BGShift); }
[[maybe_unused]] color::pair tcell::colors() const { return {foreground(),background()}; }

[[maybe_unused]] grapheme::value tcell::glyph_index() const
{
    if (!(d & Img))
        ;//throw sys::exception() [ sys::except() << Rem::CC::Rejected << "attempt to use this tcell tcell as a grapheme which is not!"];

    auto index = d & 0xff;
    if (index > grapheme::book)
        ;//throw sys::exception()[sys::except() <<  Rem::CC::oob << ':' << Ic];
    return  index;
}


// [[maybe_unused]] AccentFR::value tcell::AccentFRIndex() const
// {
//     auto AID = d & CharMask;
//     if (AID > AccentFR::Ucirc)
//         ;//throw sys::exception()[sys::fatal()  << Rem::CC::oob << ':' << AID];
//
//     return static_cast<AccentFR::value>(AID);
// }

// std::string tcell::AccentStr() const
// {
//     return AccentFR::Data[AccentFRIndex()];
// }


border_glyphes_set::index tcell::box_index() const
{
    if((d & 0xff) > 11)
        throw log::exception() [log::error << rem::Oob  << " invalid frame index: " << color::Red4];

    return static_cast<border_glyphes_set::index>(d & 0xFF);
}

int tcell::braille_index() const { return ascii(); }

char tcell::ascii() const { return static_cast<char>(d & 0xff); }

std::string tcell::braille_wchar() const { return std::format("\\u28{:02X}", d & 0xFF);  }

std::string tcell::render_glyph() const {
    glyph t = glyph::table[glyph_index()];
    //return std::format("{}", glyph::table[glyph_index()].value);
    std::string tagstr = t.value;
    //log::debug << rem::this_location() << " - "  << log::eol;
    //log::write << tagstr << log::eol;

    return tagstr;
}


std::string tcell::operator-() const
{
   sl::string str;
    str << colors();
    if(is_tag())
        str << utf_str(); // grapheme || accent || frame
    else
        str << ascii();

    return *str;
}


[[maybe_unused]] U16  tcell::Attributes() const
{ return (d & AttrMask) >> ATShift; }

tcell &tcell::operator<<(grapheme::value gl)
{ d = (d&ColorsMask) | Img | (gl&0xFF); return *this; }

//tcell &tcell::operator<<(AccentFR::value` ac)
//{ d = (d & ~(AttrMask|CharMask|Braille)) | (d & (Underline|Stroke|ColorsMask)) | Accent | ac; return *this; }

tcell& tcell::operator<<(border_glyphes_set::index fr)
{ d = (d & ~(UtfMask|CharMask|Braille))  | Frame | (d & ColorsMask) | (fr&0xFF); return *this; }

tcell& tcell::operator<<(color::pair cp)
{ d = (d & ~ColorsMask) | (static_cast<U8>(cp.Fg) << FGShift) | (static_cast<U8>(cp.Bg) << BGShift); return *this; }

bool tcell::is_tag() const { return d & Img; }
bool tcell::is_fr_ca() const { return d & Accent; }
bool tcell::is_braille() const { return d & Braille; }
bool tcell::is_box_char() const { return d & Frame; }
bool tcell::is_rgb() const { return d & TRGB; }
bool tcell::is_ascii() const { return d & ASCII; }
bool tcell::is_wchar() const { return d & UTFd; }
bool tcell::is_skip() const { return d & tcell::Skip; }


tcell& tcell::operator<<(char ch)
{ d = (d & ~(UtfMask|CharMask|Braille)) | ASCII | (ch & 0xff); return *this; }


[[maybe_unused]] std::string tcell::render_colors() const
{
    std::string str;
    str += color::ansi::pair({background(),foreground()});
    return str;
}

tcell::operator std::string() const
{
   sl::string str;

    if(d & UTFd)
    {
        switch(d & UTFd)
        {
        case Img:
            str << glyph_index();
            break;
        // case Accent:
        //     str << AccentFRIndex();
        //     break;
        case Frame:
            str << box_index();
            break;
        case Braille:
            str << braille_index();
        default:break;
            //throw rem::exception() [rem::fatal() << " Memory corruption into screen::tcell data!"];
        }
    }
    else
        str << ascii();
    return *str;
}

std::string tcell::operator*() const
{
    sl::string str;
    if(d & UTFd)
    {
        if (d & Img)
            str << render_glyph();
        // else if (d & Accent)
        //     str << AccentStr();
        else if (d & Frame)
            str << border_glyphes_set()[box_index()];
        else if (d & Braille)
            str << braille_wchar();
    }
    else
        str << ascii();
    return *str;
}


std::string tcell::details() const
{

   sl::string infos;
    infos << color::White << sl::string::Hex(d) << "{";
   sl::string utf_info{};
    if(d & UTFd)
    {
        switch(d & UTFd)
        {
        case Img:
            utf_info << "grapheme:" << glyph_index();
            break;
        // case Accent:
        //     utf_info << "accent (fr) index:" << AccentFRIndex();
        //     break;
        case Frame:
            utf_info << "frame char:" << box_index();
            break;
        case Braille:
            utf_info << "Braille Cell:" << braille_index();
        default:break;
            //throw rem::exception() [rem::fatal() << " Memory corruption into screen::tcell data!"];
        }
    }
    else
        utf_info << ascii();
    infos << "| " << colors().Name() << color::R;
    infos << " char:['" << colors() << *utf_info << color::R <<  "']";
    if(d & Underline) infos << "|Underline";
    if(d & Skip) infos << "|Skip";
    if(d & Braille) infos << "|Braille";
    infos << "}";
    return *infos;
}


} // namespace sl::tui
