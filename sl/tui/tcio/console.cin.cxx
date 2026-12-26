


#include <sl/tui/tcio/console.h>
#include <sys/eventfd.h>
#include <cerrno>
#include <cstring>

namespace sl::tui {

console::cin::cin() {
    m_poll_bits = POLLIN|POLLERR|POLLHUP|POLLNVAL;
    m_fd = STDIN_FILENO;
    bytes_to_read = 0;
    m_events[0].fd = m_fd;
    m_events[0].events = m_poll_bits;
    m_wake_fd = ::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    m_events[1].fd = m_wake_fd;
    m_events[1].events = POLLIN;
    data = new u8[capacity];
    clear();
}

console::cin::~cin() {
    if (m_wake_fd >= 0) {
        ::close(m_wake_fd);
        m_wake_fd = -1;
    }
    delete[] data;
    //@todo cleanup m_signal.
}

void console::cin::request_stop() {
    m_stop_requested.store(true, std::memory_order_release);
    if (m_wake_fd >= 0) {
        const u64 one = 1;
        const auto ignored = ::write(m_wake_fd, &one, sizeof(one));
        (void)ignored;
    }
}

void console::cin::reset_stop() {
    m_stop_requested.store(false, std::memory_order_release);
    if (m_wake_fd >= 0) {
        u64 value{};
        while (::read(m_wake_fd, &value, sizeof(value)) > 0) {
            // drain the wake counter
        }
    }
}


int console::cin::to_read() {
    ::ioctl(m_fd, FIONREAD, &bytes_to_read);
    return bytes_to_read;
}

rem::code console::cin::read_bytes(int n) {
    log::debug << rem::this_location() << log::eol;
    log::write << " reading: " << color::LightCyan3 << n << color::R << " byte(s)" << log::eol;
    if (n > bytes_to_read) {
        state = rem::Rejected;
        return rem::code::Rejected;
    }

    int bytes_read = static_cast<int>(::read(m_fd, data + tail, n));
    if (bytes_read < 0) {
        state = rem::Rejected;
        return rem::code::Rejected;
    }
    tail += bytes_read;
    size += bytes_read;
    free -= bytes_read;
    bytes_to_read -= bytes_read;
    state = bytes_to_read <= 0 ? rem::Ready : rem::NotReady;
    //log::debug << rem::this_location() << log::eol;
    log::write << color::LightCyan3 << sl::string::bytes(data + head, tail-head) << color::R << log::eol;
    return state;
}

 console::cin& console::cin::operator>>(u8 &_byte) {
    if (!size) {
        state = rem::Empty;
        return *this;
    }
    --size;
    _byte = data[head++];
    //++free;// Correcte seulement si on implémente un buffer circulaire...
    state = size == 0 ? rem::Ready : rem::NotReady;
    return *this;
}

console::cin & console::cin::operator>>(u16 &_word) {
    if (!size || size < 2) {
        state = rem::Rejected;
        return *this;
    }
    size -= sizeof(u16);
    // // Little endian:
    // if constexpr( std::endian::native == std::endian::little)
    //     _word = data[head++] | (data[head++] << 8);
    // else
    //     _word = (data[head++] << 8) | data[head++];
    //
    _word = static_cast<u16>(data[head]);
    head += sizeof(u16);
    return *this;

}

console::cin & console::cin::operator>>(u32 &_dword) {
    if (!size || size < sizeof(u32)){
        state = rem::Rejected;
        return *this;
    }
    // // Little endian:
    // if constexpr( std::endian::native == std::endian::little)
    //     _word = data[head++] | (data[head++] << 8);
    // else
    //     _word = (data[head++] << 8) | data[head++];
    //
    _dword = static_cast<u32>(data[head]);
    size -= sizeof(u32);
    head += sizeof(u32);
    return *this;


}


console::cin & console::cin::operator>>(u64 &_qword) {
    if (!size || size < sizeof(u64)){
        state = rem::Rejected;
        return *this;
    }
    // // Little endian:
    // if constexpr( std::endian::native == std::endian::little)
    //     _word = data[head++] | (data[head++] << 8);
    // else
    //     _word = (data[head++] << 8) | data[head++];
    //
    _qword = static_cast<u64>(data[head]);
    size -= sizeof(u64);
    head += sizeof(u64);

    return *this;
}

console::cin & console::cin::operator>>(char &ch) {
    if (!size){
        state = rem::Empty;
        return *this;
    }
    --size;
    ch = static_cast<char>(data[head++]);
    return *this;
}

void console::cin::clear() {
    bytes_to_read = 0;
    std::memset(data, 0, capacity);
    head = tail = size = 0;
    free = capacity;
}

rem::code console::cin::poll() {
    while (true) {
        if (stop_requested()) {
            return rem::code::Terminate;
        }

        m_events[0].revents = 0;
        m_events[1].revents = 0;

        const int s = ::poll(m_events, 2, -1);
        if (s < 0) {
            if (errno == EINTR) {
                if (stop_requested()) {
                    return rem::code::Terminate;
                }
                continue;
            }
            log::error << rem::this_location() << " poll failed: " << std::strerror(errno) << log::eol;
            return rem::code::Dismissed;
        }
        if (s == 0) {
            log::info << rem::Loc << " Unattended " << " time out..." << log::eol;
            return rem::code::Timeout;
        }

        // Internal wake-up: either a stop request or a spurious wake.
        if ((m_events[1].revents & POLLIN) != 0) {
            if (m_wake_fd >= 0) {
                u64 value{};
                while (::read(m_wake_fd, &value, sizeof(value)) > 0) {
                    // drain
                }
            }
            if (stop_requested()) {
                return rem::code::Terminate;
            }
            continue;
        }

        if ((m_events[0].revents & POLLIN) != 0) {
            int n = to_read();
            const int room = capacity - size;
            if (n > room) {
                n = room;
            }
            if (n > 0) {
                read_bytes(n);
            }
            // Faire le tour des parsers et du générateur d'event.
            m_signal(*this);
            return state;
        }

        if ((m_events[0].revents & (POLLERR|POLLHUP|POLLNVAL)) != 0) {
            if ((m_events[0].revents & POLLNVAL) != 0) {
                return rem::code::Cancel;
            }
            return rem::code::Dismissed;
        }
    }
}


u8 console::cin::operator[](int i) const {
    if (i < 0) {
        if (size)
            return data[tail-std::abs(i+1)];
        else
            return 0;
    }
    return data[head+i];
}

void console::cin::rollback() {
    free = m_backdrop.free;
    head = m_backdrop.head;
    tail = m_backdrop.tail;
    size = m_backdrop.size;
}

void console::cin::drop() {
    m_backdrop.free = free;
    m_backdrop.head = head;
    m_backdrop.tail = tail;
    m_backdrop.size = size;
}



}