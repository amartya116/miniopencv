#pragma once
#include <cstdint>
#include <cstdlib>
#include <new>

namespace core {
class storage {
public:
    storage(size_t n, bool zeroinit) : _bytes(n) {
        _data = zeroinit ? static_cast<uint8_t*>(std::calloc(1, _bytes))
                         : static_cast<uint8_t*>(std::malloc(_bytes));
        if (!_data) throw std::bad_alloc(); 
    }
    ~storage() { std::free(_data); }

    storage(const storage&) = delete;
    storage& operator=(const storage&) = delete;

    uint8_t* data() { return _data; }
    const uint8_t* data() const { return _data; }
    size_t bytes() const { return _bytes; }

private:
    uint8_t* _data = nullptr;
    size_t _bytes;
};
}
