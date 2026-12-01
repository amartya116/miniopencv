#pragma once
#include <memory>
#include <cstdint>
#include "storage.hpp"

namespace core {
class Image {
public:
    Image(int rows, int columns, int channel, int strides, bool zeroinit = true)
        : _rows(rows), _columns(columns), _channel(channel), _strides(strides), _offset(0),
          _imagedata(std::make_shared<storage>(static_cast<size_t>(rows) * strides * channel, zeroinit)) {}

    Image crop(int row_start, int column_start, int height, int breadth) const {
        Image view = *this;   // copies the shared_ptr, not the pixels
        view._offset = _offset + (row_start * _strides + column_start) * _channel;
        view._rows = height;
        view._columns = breadth;
        return view;
    }
    int rows() const { return _rows; }
    int columns() const { return _columns; }
    int channel() const { return _channel; }
    int strides() const { return _strides; }

    uint8_t* row(int r) { return _imagedata->data() + _offset + (r * _strides) * _channel; }
    const uint8_t* row(int r) const { return _imagedata->data() + _offset + (r * _strides) * _channel; }

    // shared pixel buffer (shared between an image and its crops)
    const std::shared_ptr<storage>& imagedata() const { return _imagedata; }

private:
    int _rows;
    int _columns;
    int _channel;
    int _strides;    
    uint8_t* _pixels;// pixels in one full row of the original image
    size_t _offset;  // bytes from the start of the storage to this view's first pixel
    std::shared_ptr<storage> _imagedata;
};
}
