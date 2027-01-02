
#include <sl/tui/event.h>


namespace sl::tui {
event::event(input::keymap const& key)
{
    type = event::ev_kbhit;
    event_data = key;
}

event::event(input::mouse m)
{
    type = event::ev_mouse;
    event_data = m;
}

event::event(const command::value cmd)
{
    type = event::ev_command;
    event_data = command::commands[cmd];
}

event::event(resize rz)
{
    type = event::ev_resize;
    event_data = rz;
}

std::pair<rem::code, input::keymap> event::get_key_data()
{
    try
    {
        if(type == event::ev_kbhit) return std::make_pair(rem::Ready, std::any_cast<input::keymap>(event_data));
        return std::make_pair(rem::Rejected,input::keymap{});
    }
    catch(std::bad_any_cast& c)
    {
        log::error << "bad_any_cast: " << c.what() << log::eol;
        return std::make_pair(rem::Rejected,input::keymap{});
    }
}

std::pair<rem::code, input::mouse> event::get_mouse_data()
{
    try
    {
        if(type == event::ev_mouse) return std::make_pair(rem::Ready, std::any_cast<input::mouse>(event_data));
        return std::make_pair(rem::Rejected,input::mouse{});
    }
    catch(std::bad_any_cast& c)
    {
        log::error << "bad_any_cast: " << c.what() << log::eol;
        return std::make_pair(rem::Rejected,input::mouse{});
    }
}

std::pair<rem::code, command> event::get_command_data()
{
    try
    {
        if(type == event::ev_command) return std::make_pair(rem::Ready, std::any_cast<command>(event_data));
        return std::make_pair(rem::Rejected,command{});
    }
    catch(std::bad_any_cast& c)
    {
        log::error << "bad_any_cast: " << c.what() << log::eol;
        return std::make_pair(rem::Rejected,command{});
    }
}

std::pair<rem::code, event::message> event::get_message_data()
{
    try
    {
        if(type == event::ev_message) return std::make_pair(rem::Ready, std::any_cast<event::message>(event_data));
        return std::make_pair(rem::Rejected,event::message{});
    }
    catch(std::bad_any_cast& c)
    {
        log::error << "bad_any_cast: " << c.what() << log::eol;
        return std::make_pair(rem::Rejected,event::message{});
    }
}

std::pair<rem::code, event::resize> event::get_resize_data()
{
    try
    {
        if(type == event::ev_resize) return std::make_pair(rem::Ready, std::any_cast<event::resize>(event_data));
        return std::make_pair(rem::Rejected,event::resize{});
    }
    catch(std::bad_any_cast& c)
    {
        log::error << "bad_any_cast: " << c.what() << log::eol;
        return std::make_pair(rem::Rejected,event::resize{});
    }
}



void event::clear()
{
    event_data.reset();
    type = event::ev_none;
}


std::string event::type_name(const event::type_enum event_type)
{
    std::map<event::type_enum, std::string> _{
        {event::ev_command, "command"},
        {event::ev_resize, "resize"},
        {event::ev_mouse, "mouse"},
        {event::ev_kbhit, "kbhit"},
        {event::ev_message, "message"},
        {event::ev_none, "none"}
    };

    return _[event_type];
}

/**
 * Parses input from the given console input stream to generate a corresponding event.
 * This method processes keyboard input and, if necessary, falls back to parsing mouse input.
 *
 * @param cinput Reference to the console input stream from which the input is parsed.
 * @return A pair containing a rem::code and an event. The rem::code indicates the result of the parsing operation.
 *         If the code is not rem::Ready, an empty event is returned. Otherwise, the parsed event is returned.
 */
std::pair<rem::code, event> event::parse_input(tui::console::cin &cinput) {
    log::debug << rem::this_location() << log::eol;
    auto [code, key] = parse_key_input(cinput);
    if (!!code)
        return {code, key};

    // Un préfixe UTF-8 incomplet doit attendre la suite sans être confondu
    // avec une séquence souris (qui commence toujours par ESC).
    if (code != rem::code::Rejected
        || cinput.size <= 0
        || static_cast<u8>(cinput[0]) != 0x1b) {
        return {code, event{}};
    }

    return parse_mouse_input(cinput);
}

/**
 * Parses input from the given console input stream to generate a corresponding event.
 *
 * @param cinput Reference to the console input stream from which the input is parsed.
 * @return A pair containing a rem::code and an event. The rem::code indicates the result of the parsing operation.
 *         If the code is not rem::Ready, an empty event is returned. Otherwise, the parsed event is returned.
 */
std::pair<rem::code, event> event::parse_key_input(tui::console::cin &cinput) {
    log::debug << rem::this_location() << log::eol;
    auto [code, key] = input::keymap::parse(cinput);
    if (!code) {
        log::write << rem::Rejected << log::eol;
        return {code, event{}};
    }

    return {rem::Ready, event{key}};
}


/**
 * Parses mouse input from the specified console input stream to generate a corresponding event.
 *
 * @param cinput Reference to the console input stream from which the mouse input is parsed.
 * @return A pair containing a rem::code and an event. The rem::code indicates the result of the parsing operation.
 *         If the code is not rem::Ready, an empty event is returned. Otherwise, the parsed event is returned.
 */
std::pair<rem::code, event> event::parse_mouse_input(tui::console::cin &cinput) {
    log::debug << rem::this_location() << log::eol;
    auto [code, mouse] = input::mouse::parse(cinput);
    if (!code) {
        log::write << rem::Rejected << log::eol;
        return {code, event{}};
    }
    // Ne pas traiter le simple survol (mouvement sans bouton appuyé) :
    // en SSH un flux de motion continu noierait la boucle d'événements.
    // Le buffer est déjà consommé ; l'événement vide est ignoré par l'input_thread.
    if (mouse.Moved && !mouse.has_button()) {
        return {rem::Ready, event{}};
    }
    return {rem::Ready, event{mouse}};
}
} // namespace sl::tui
