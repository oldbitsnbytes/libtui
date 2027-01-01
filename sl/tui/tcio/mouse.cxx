
#include <sl/tui/tcio/mouse.h>
#include <sl/glyphs.h>

namespace sl::input {

namespace {
grapheme::value direction_arrows[3][3]={
    {grapheme::arrow_up_left,   grapheme::arrow_up,   grapheme::arrow_up_right},
    {grapheme::arrow_left,      grapheme::stop,       grapheme::arrow_right},
    {grapheme::arrow_down_left, grapheme::arrow_down, grapheme::arrow_down_right}
};
}

// mouse::mouse(const mouse& aMouse)
// {
//     Button  = aMouse.Button;
//     State   = aMouse.State;
//     Pos     = aMouse.Pos;
//     DXY     = aMouse.DXY;
//     Pressed = aMouse.Pressed;
//
// }
//
// mouse::mouse(mouse&& aMouse) noexcept
// {
//     Button = aMouse.Button;
//     State = aMouse.State;
//     Pos = aMouse.Pos;
//     DXY = aMouse.DXY;
//     Pressed = aMouse.Pressed;
//
// }
//
// mouse& mouse::operator=(const mouse& aMouse)
// {
//     if (this != &aMouse)
//     {
//         Button = aMouse.Button;
//         State = aMouse.State;
//         Pos = aMouse.Pos;
//         DXY = aMouse.DXY;
//         Pressed = aMouse.Pressed;
//     }
//     return *this;
// }
//
// mouse& mouse::operator=(mouse&& aMouse) noexcept
// {
//     Button = aMouse.Button;
//     State = aMouse.State;
//     Pos = aMouse.Pos;
//     DXY = aMouse.DXY;
//     Pressed = aMouse.Pressed;
//
//     return *this;
// }

mouse& mouse::operator&(const mouse& mev)
{
    return *this;
}

std::pair<rem::code, mouse> mouse::parse(tui::console::cin& _bytes)
{
    char C;
    _bytes >> C;

    int Arg{0};
    std::vector<int> Args{};

    if(C != 27){
        log::error <<  rem::code::Expected << color::R << " CSI Start Sequence - got '" << color::HotPink4 << static_cast<int>(C) << color::R << " instead." << log::eol;
        return {rem::code::Rejected,mouse()};
    }
    _bytes >> C;

    if(C != '['){
        auto l = log::error << rem::code::Expected << color::R << " csi sequence - got '" << color::HotPink4 << static_cast<int>(C) << color::R << " instead." << log::eol;
        return {rem::code::Rejected,{}};
    }

    do{
        _bytes >> C;
        //l << "next:['" << color::yellow << (int)b << color::z << "']" << l;
        if(C == '<'){
            //l << "altered [ ignored as of now ]" << l;
            //...
            continue;
        }

        if(std::isdigit(C)){
            Arg *=10; // shift 10'th slide
            Arg += C - '0';
            continue;
        }

        if(C ==';'){
            Args.push_back(Arg);
            Arg = 0;
            continue;
        }

        // csi is terminated by a character in the range 0x40–0x7e
        // (ascii @a–z[\]^_`a–z{|}~),
        // note: i don't remember why we exclude '<'
        // to handle f1-f4, we exclude '['.
        if ((C >= '@') && (C <= '~') && (C != '<') && (C != '[')){
            Args.push_back(Arg);
            //sys::status() << "end csi sequence on '" << color::yellow << (int)b << color::z << "' :\n";
            switch(C){
                case 'M' :
                {
                    //auto l = sys::debug(); l << "end of sequence :'" << color::yellow << (char)b << color::r << "' args = [" << color::hotpink4 << sl::string::_bytes(args) << color::r << "]" << l;
                    if (auto [R,mev] = mouse::parse(true,Args); R == rem::code::Ready)
                    {
                        return {rem::code::Ready, mev};
                    }
                    return {rem::code::Rejected,{}};
                }
                case 'm':
                {
                    //auto l = sys::debug(); l << "end of sequence :'" << color::yellow << (char)b << color::r << "' args = [" << color::hotpink4 << sl::string::_bytes(args) << color::r << "]" << l;
                    if (auto [r,mev] = parse(false,Args); r == rem::code::Ready)
                    {
                        return {rem::code::Ready, mev};
                    }
                    return {rem::code::Rejected,{}};
                }
                case 'r':
                    log::warning <<" r :caret reports are unhandled from here - ignored" << log::eol;
                    break;
                default:
                    log::error << " unhandled csi sequence. " << log::eol;
                    break;
            }
            return {rem::code::Rejected,{}};
        }

    }while( _bytes.size );
    return {rem::code::Rejected,{}};
}

mouse::operator bool()
{
    return true;
}

std::string mouse::operator()() const
{
    sl::string text{};
    sl::string dir{};
    text << "["
         << color::OrangeRed1 << std::format("{:>3d}", Pos.x)
         << color::R << ','
         << color::OrangeRed1 << std::format("{:<3d}", Pos.y)
         << color::R << "]";
    if(Button.Left)
        text << color::AquaMarine3 << (Pressed ? 'L' : 'l') << color::R;
    else
        text << "l";
    text << '|';
    if(Button.Mid)
        text << color::Yellow << (Pressed ? 'M' : 'm') << color::R;
    else
        text << "m";
    text << '|';
    if(Button.Right)
        text << color::HotPink4 << (Pressed ? 'R' : 'r') << color::R;
    else
        text << "r";
    text << '|'
         << (DXY != point{0,0}          ? color::Yellow : color::R) << DirectionArrow(DXY)
         << color::Reset << "["
         << color::OrangeRed1 << std::format("{:>3d}",DXY.x)
         << color::Reset << ','
         << color::OrangeRed1 << std::format("{:<3d}",DXY.y) << color::R << "]";

    return *text;
}



/////////////////////////////////////////////////////////////////////
/// \brief mouse::get_direction_arrow
///    just for fun when "stringify" the mouse states in a string: obtain the arrow grapheme to illuxtrate the direction of the mouse move...lol
/// \param DXY
/// \return
///
std::string mouse::DirectionArrow(point DXY)
{
    sl::string arrow{};
    bool m[3][3]={
        {DXY.x < 0 && DXY.y < 0,  DXY.x == 0 && DXY.y < 0,  DXY.x > 0 && DXY.y < 0},
        {DXY.x < 0 && DXY.y == 0, DXY.x == 0 && DXY.y == 0, DXY.x > 0 && DXY.y == 0},
        {DXY.x < 0 && DXY.y > 0,  DXY.x == 0 && DXY.y > 0,  DXY.x > 0 && DXY.y > 0}
    };
    // there can be only one true value:
    for(int y = 0; y < 3; y++)
        for(int x=0; x < 3; x++)
            if(m[y][x]){
                arrow << direction_arrows[y][x];
                return *arrow;
            }
    return " ";
}

std::pair<rem::code, mouse> mouse::parse(bool bPressed, std::vector<int> Args)
{
        // pressed 'flag' ignored. relying on the xterm button and meta state byte which reports buttons on the lasts two bits:
    //auto l = log::debug();
    //l << "parsing sequence : " << color::LightSkyBlue4 << Args.size() << color::R << " arguments [" << color::Yellow << sl::string::_bytes(Args) << "]" << l;
    mouse mev{};
    static mouse prev_mev{};
    if (Args.size() != 3){
        //sys::error() << " missing or extra arguments : expected 3, got " << color::yellow << args_.size() << //sys::eol;
        return {rem::code::Rejected,{}};
    }

    //////////////////////////////////////////////////////////////////////
    /// assign the current buttons state, adjust the button event by the previous mouse data
    // SGR mouse reporting encodes the event in the first argument:
    ///  bits 0-1: button number (3 = no button)
    ///  bit  2: shift, bit 3: meta/alt, bit 4: control (stored in State.Win)
    ///  bit  5: motion
    ///  bit  6: wheel (low bits: 0=up, 1=down, 2=left, 3=right)
    const int code = Args[0];
    const int button = code & 3;
    const bool motion = (code & 32) != 0;
    const bool wheel_event = (code & 0xC0) == 0x40;

    mev.Moved = motion && !wheel_event;
    mev.Button = {0};
    if (wheel_event) {
        switch (button) {
            case 0: mev.Wheel = wheel::up;    break;
            case 1: mev.Wheel = wheel::down;  break;
            case 2: mev.Wheel = wheel::left;  break;
            case 3: mev.Wheel = wheel::right; break;
        }
    } else if (button != 3) {
        mev.Button.Left  = button == 0 ? 1 : 0;
        mev.Button.Mid   = button == 1 ? 1 : 0;
        mev.Button.Right = button == 2 ? 1 : 0;
    }
    ///@todo handle the other buttons...
    /// ...

    mev.State.Shift     = (code & 4   ) != 0;
    mev.State.Alt       = (code & 8   ) != 0;
    mev.State.Win       = (code & 0x10) != 0;
    mev.Pressed = bPressed && !wheel_event;
    // subtract 1 from the coords. because the terminal starts at 1,1 and our ui system starts 0,0
    mev.Pos.x = Args[1] - 1; //l << " x coord: " << color::yellow << mev.pos.x << color::r << "|" << args_[1] << l;
    mev.Pos.y = Args[2] - 1; //l << " y coord: " << color::yellow << mev.pos.y << color::r << "|" << args_[2] << l;
    // Le survol sans bouton est ignoré en aval : ne pas polluer DXY/prev.
    const bool hover = motion && !wheel_event && button == 3;
    if (!hover) {
        mev.DXY = mev.Pos - prev_mev.Pos;
        prev_mev.Pos = mev.Pos;
    }
    //mev = mev & prev_mev;

    return {rem::code::Ready,mev};
}
//if(dxy.x < 0) dir << grapheme::arrow_left;
// else if(dxy.x > 0) dir << grapheme::data[grapheme::arrowright];
// else if(dxy.y < 0) dir << grapheme::data[grapheme::arrow_up];
// else if(dxy.y > 0) dir << grapheme::data[grapheme::arrow_down];
// else
//     dir << grapheme::data[grapheme::big_dot];



} // namespace sl::input