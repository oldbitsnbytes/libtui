////////////////////////////////////////////////////////////////////////////////////////////
//   Copyright (C) ...,2025,... by Serge Lussier
//   serge.lussier@oldbitsnbytes.club / lussier.serge@gmail.com
//   ----------------------------------------------------------------------------------
//   Unless otherwise specified, all Codes and files in this project is written
//   by the author and owned by the author (Serge Lussier), unless otherwise specified.
//   ----------------------------------------------------------------------------------
//   Copyrights from authors other than Serge Lussier also apply here.
//   Open source FREE licences also apply to the code from the author (Serge Lussier)
//   ----------------------------------------------------------------------------------
//   Usual GNU FREE GPL-1,2, MIT... or whatever -  apply to this project.
//   ----------------------------------------------------------------------------------
//   NOTE : All source code that I am the only author, I reserve for myself, the rights to
//   make it to restricted private license.
////////////////////////////////////////////////////////////////////////////////////////////
//------------------------------------------------------------------------------------------


#pragma once
#include <sl/log.h>
#include <sl/tui/rect.h>
#include <termios.h>
#include <functional>
#include <sys/poll.h>
#include <unistd.h>
#include <utility>
#include <sys/ioctl.h>
#include <atomic>

namespace sl::tui {
struct console {

    ::termios original_settings{};
    ::termios new_settings{};
    rect cwindow{};

    /*!
     * @note For future usage.
     */
    struct io {
        int fd_in{};
        int fd_out{};
        int fd_err{};
        int fd_pty_id{};
        //...
    };

    // 1002 = cell motion tracking (mouvement uniquement bouton appuyé),
    // 1006 = SGR extended coordinates. 1001 (highlight tracking) est exclu :
    // il fait envoyer le moindre survol et noie l'entrée (surtout en SSH).
    constexpr static auto MouseON       = "\x1B[?1002;1006h";
    constexpr static auto MouseOFF      = "\x1B[?1000;1001;1002;1003;1006l";
    constexpr static auto CaretON       = "\x1B[?25h";
    constexpr static auto CaretOFF      = "\x1B[?25l";
    constexpr static auto CursorXY      = "\x1b[{};{}H";
    constexpr static auto SetTitle      = "\x1b]0;{}\007";
    constexpr static auto SetCursorShape= "\x1b[{} q";
    constexpr static auto Cls           = "\033[2J\033[H";
    constexpr static auto SaveScreen    = "\x1b[0m\x1b[?1049h";
    constexpr static auto RestoreScreen = "\x1b[0m\x1b[?1049l";
public:

    enum caret_shapes: u8
    {
        def,
        bloc_blink,
        block_steady,
        under_blink,
        under_steady,
        vbar_blink,
        vbar_steady
    }cursor_shape{def};

    enum cursor_visibility: u8
    {
        visible,
        invisible
    }caret_visibility{visible};

    enum cursor_blinking: u8
    {
        blinking,
        steady
    }caret_blinking{blinking};

    point cursor{};
    rect viewport{};
    rect screen{};
    rem::code save_screen();
    rem::code restore_screen();
    console() = default;
    //terminal(int w, int h);
    ~console();
    rem::code begin();
    rem::code end();
    //void resize(int w, int h);
    void clear();
    void home();

    rem::code set_cursor(point _pt);
    rem::code set_cursor_shape(caret_shapes _shape);
    rem::code set_cursor_visibility(cursor_visibility _visibility);
    //rem::code set_cursor_blinking(cursor_blinking _blinking);
    //rem::code set_viewport(rect _rect);
    rem::code sync_geometry();
    rem::code set_title(std::string _title);
    void mouse(bool _enable = true);
    [[nodiscard]] int width() const { return cwindow.width; }
    [[nodiscard]] int height() const { return cwindow.height; }




    struct  cin {
        int capacity{1024};

        std::vector<u8> m_segment{}; ///< Sous-réserve
        u8* data{nullptr};
        int head{0};
        int tail{0};
        int size{0};
        int free{0};

        rem::code state{rem::NotReady};


        cin& operator >>(u8& _byte);
        cin& operator >>(u16& _word);
        cin& operator >>(u32& _dword);
        cin& operator >>(u64& _qword);
        cin& operator >>(char& ch);
        void clear();

    private:

        pollfd      m_events[2]{};
        i16         m_revents{0};
        int         m_wake_fd{-1};
        std::atomic<bool> m_stop_requested{false};

        int bytes_to_read{0};
        int to_read();

        rem::code read_bytes(int n);
        struct backdrop {
            int             size;
            int             head;
            int             tail;
            int             free;
        };
        backdrop m_backdrop{};
    public:
        class slot_base {
        public:
           virtual ~slot_base() = default;
           virtual rem::code operator()(cin&) const = 0;
           virtual rem::code emit(cin&)const = 0;
        };

        template<typename T> class slot : public slot_base {
            using functor = rem::code (T::*)(cin&);
            T*       m_obj_ptr{nullptr};
            functor  m_functor{nullptr};

        public:
            slot(T* _obj_ptr, functor _functor) : slot_base(), m_obj_ptr(_obj_ptr), m_functor(_functor) {}
            rem::code operator()(cin& _cin) const override { return (m_obj_ptr->*m_functor)(_cin); }
            rem::code emit(cin& _cin) const override { return (m_obj_ptr->*m_functor)(_cin); }

        };

        class signal {
            std::vector<std::unique_ptr<slot_base>> m_slots{};
        public:
            rem::code operator()(cin& _cin) const {
                for (auto& s : m_slots) {
                    if (auto R = s->operator()(_cin); !!R) { return R; }
                }
                return rem::Rejected;
            }
            rem::code emit(cin& _cin) const {
                for (auto& s : m_slots) {
                    if (auto R = s->emit(_cin); R==rem::Break) { return R; }
                }
                return rem::code::Accepted;
            }

            template<typename T> std::vector<std::unique_ptr<slot_base>>::iterator connect(T* obj_ptr, rem::code (T::*func)(cin&)) {
                m_slots.push_back(std::make_unique<slot<T>>(obj_ptr,func));
                return --m_slots.end();
            }
        };


        cin();
        ~cin();

        template<typename T> std::vector<std::unique_ptr<slot_base>>::iterator  connect(T* obj_ptr, rem::code (T::*func)(cin&)) {
            return m_signal.connect(obj_ptr,func);
        }

        /// Result of decoding one UTF-8 sequence from the buffered input.
        /// - `Ready`: a complete, valid scalar value was decoded (`length` bytes).
        /// - `NotReady`: the buffered bytes are a valid but incomplete prefix
        ///   (no byte is consumed).
        /// - `Rejected`: the bytes are not valid UTF-8; `codepoint` is U+FFFD
        ///   and `length` is the number of bytes to skip to make progress.
        /// - `Empty`: there is no buffered byte.
        struct utf8_result {
            rem::code status{rem::Empty};
            u32       codepoint{0};
            int       length{0};
        };

        /// Decodes the next UTF-8 scalar value without consuming bytes.
        [[nodiscard]] utf8_result peek_utf8() const noexcept;
        /// Decodes and consumes the next UTF-8 scalar value (invalid bytes are
        /// consumed as a U+FFFD replacement; incomplete prefixes are left in
        /// the buffer and reported as `NotReady`).
        utf8_result read_utf8() noexcept;

        rem::code poll();
        void request_stop();
        void reset_stop();
        [[nodiscard]] bool stop_requested() const noexcept { return m_stop_requested.load(std::memory_order_acquire); }
        u8 operator [](int i) const;
        void rollback();
        void drop();
        //void end_poll();

        rem::code operator()(cin& _cin) const { return m_signal(_cin); }
    private:
        i16 m_poll_bits{POLLERR|POLLHUP|POLLNVAL|POLLIN};
        int m_fd{STDIN_FILENO};
        console::cin::signal m_signal{};
    };
};
}// namespace sl::tui
