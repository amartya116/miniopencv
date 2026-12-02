#include "image.hpp"
#pragma once
using namespace core;
Image pad_replicate(const Image& input, int padding) {
    int rows = input.rows();
    int columns = input.columns();
    int channels = input.channel(); 
    int padded_rows = rows + 2 * padding;
    int padded_columns = columns + 2 * padding;
    Image padded(padded_rows, padded_columns, channels, padded_columns);

    // address of pixel (row_index, column_index) in each image
    auto input_pixel = [&](int row_index, int column_index) {
        return input.row(row_index) + column_index * channels;
    };
    auto padded_pixel = [&](int row_index, int column_index) {
        return padded.row(row_index) + column_index * channels;
    };
    // copy all channels of one pixel
    auto copy_pixel = [&](uint8_t* destination, const uint8_t* source) {
        for (int channel_index = 0; channel_index < channels; ++channel_index) {
            destination[channel_index] = source[channel_index];
        }
    };

    // 1. centre: the original image
    for (int row_index = 0; row_index < rows; ++row_index) {
        for (int column_index = 0; column_index < columns; ++column_index) {
            copy_pixel(padded_pixel(row_index + padding, column_index + padding),
                       input_pixel(row_index, column_index));
        }
    }
    // 2. top and bottom strips: copies of the first and last row
    for (int column_index = 0; column_index < columns; ++column_index) {
        for (int pad_index = 0; pad_index < padding; ++pad_index) {
            copy_pixel(padded_pixel(pad_index, column_index + padding),
                       input_pixel(0, column_index));
            copy_pixel(padded_pixel(rows + padding + pad_index, column_index + padding),
                       input_pixel(rows - 1, column_index));
        }
    }
    // 3. left and right strips: copies of the first and last column
    for (int row_index = 0; row_index < rows; ++row_index) {
        for (int pad_index = 0; pad_index < padding; ++pad_index) {
            copy_pixel(padded_pixel(row_index + padding, pad_index),
                       input_pixel(row_index, 0));
            copy_pixel(padded_pixel(row_index + padding, columns + padding + pad_index),
                       input_pixel(row_index, columns - 1));
        }
    }
    // 4. corners: copies of the four corner pixels
    for (int pad_row_index = 0; pad_row_index < padding; ++pad_row_index) {
        for (int pad_column_index = 0; pad_column_index < padding; ++pad_column_index) {
            copy_pixel(padded_pixel(pad_row_index, pad_column_index),
                       input_pixel(0, 0));
            copy_pixel(padded_pixel(pad_row_index, columns + padding + pad_column_index),
                       input_pixel(0, columns - 1));
            copy_pixel(padded_pixel(rows + padding + pad_row_index, pad_column_index),
                       input_pixel(rows - 1, 0));
            copy_pixel(padded_pixel(rows + padding + pad_row_index, columns + padding + pad_column_index),
                       input_pixel(rows - 1, columns - 1));
        }
    }
    return padded;
}