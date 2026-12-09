// Tests for src/core/algos/meanfilter.cpp
// Build and run:  build.bat test meanfilter
#include "../src/core/image.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
using namespace core;
using namespace std;

// The function under test lives in meanfilter.cpp.
Image meanfilter(Image& input, int windowsize);

// 3-channel images: each pixel printed as (red,green,blue).
void print_image(const Image& image, const char* title) {
    cout << title << ":\n";
    for (int row_index = 0; row_index < image.rows(); ++row_index) {
        for (int column_index = 0; column_index < image.columns(); ++column_index) {
            const uint8_t* pixel = image.row(row_index) + column_index * image.channel();
            cout << "\t(" << +pixel[0] << "," << +pixel[1] << "," << +pixel[2] << ")";
        }
        cout << "\n";
    }
    cout << "\n";
}

void set_pixel(Image& image, int row_index, int column_index, int red, int green, int blue) {
    uint8_t* pixel = image.row(row_index) + column_index * image.channel();
    pixel[0] = red;
    pixel[1] = green;
    pixel[2] = blue;
}

// Reference mean filter, written as plainly as possible:
// for each pixel and channel, add up the window_size x window_size neighbours
// (replicate border = clamp the coordinates into the image), divide by the number of neighbours,
// round to the nearest integer.
Image reference_mean(const Image& input, int window_size) {
    int rows = input.rows();
    int columns = input.columns();
    int channels = input.channel();
    int window_radius = window_size / 2;
    Image expected(rows, columns, channels, columns);
    for (int row_index = 0; row_index < rows; ++row_index) {
        for (int column_index = 0; column_index < columns; ++column_index) {
            for (int channel_index = 0; channel_index < channels; ++channel_index) {
                double value_sum = 0.0;
                for (int row_offset = -window_radius; row_offset <= window_radius; ++row_offset) {
                    for (int column_offset = -window_radius; column_offset <= window_radius; ++column_offset) {
                        int source_row_index = clamp(row_index + row_offset, 0, rows - 1);
                        int source_column_index = clamp(column_index + column_offset, 0, columns - 1);
                        value_sum += input.row(source_row_index)[source_column_index * channels + channel_index];
                    }
                }
                expected.row(row_index)[column_index * channels + channel_index] =
                    (uint8_t)lround(value_sum / (window_size * window_size));
            }
        }
    }
    return expected;
}

// Allows a difference of 1 per channel, so rounding vs truncating does not count as a failure.
bool images_close(const Image& first, const Image& second) {
    if (first.rows() != second.rows() || first.columns() != second.columns() ||
        first.channel() != second.channel()) return false;
    for (int row_index = 0; row_index < first.rows(); ++row_index) {
        for (int value_index = 0; value_index < first.columns() * first.channel(); ++value_index) {
            if (abs(int(first.row(row_index)[value_index]) - int(second.row(row_index)[value_index])) > 1) return false;
        }
    }
    return true;
}

bool check_mean(Image& input, int window_size, const char* test_name) {
    cout << "===== " << test_name << " (window " << window_size << "x" << window_size << ")\n";
    print_image(input, "input");
    Image expected = reference_mean(input, window_size);
    Image output = meanfilter(input, window_size);
    print_image(output, "your output");
    print_image(expected, "expected");
    bool passed = images_close(output, expected);
    cout << (passed ? "PASS" : "FAIL") << "\n\n";
    return passed;
}

int main() {
    cout << unitbuf;   // flush after every print, so output before a crash is not lost
    bool all_passed = true;

    // 1. flat colour (10,120,230): the mean of identical pixels is the same pixel,
    //    so output = input. Different values per channel catch mixed-up channels.
    Image flat_image(5, 5, 3, 5);
    for (int row_index = 0; row_index < 5; ++row_index)
        for (int column_index = 0; column_index < 5; ++column_index)
            set_pixel(flat_image, row_index, column_index, 10, 120, 230);
    all_passed &= check_mean(flat_image, 3, "flat colour");

    // 2. one bright pixel: flat (50,50,50) with a single (230,140,5) in the middle.
    //    A 3x3 mean spreads it over the 9 pixels around it: each gets 1/9 of the difference.
    Image spike_image(5, 5, 3, 5);
    for (int row_index = 0; row_index < 5; ++row_index)
        for (int column_index = 0; column_index < 5; ++column_index)
            set_pixel(spike_image, row_index, column_index, 50, 50, 50);
    set_pixel(spike_image, 2, 2, 230, 140, 5);
    all_passed &= check_mean(spike_image, 3, "single bright pixel");

    // 3. ramp on a non-square image (4 rows x 6 columns): every value different,
    //    so a mixed-up row/column index or a wrong border shows up.
    Image ramp_image(4, 6, 3, 6);
    for (int row_index = 0; row_index < 4; ++row_index)
        for (int column_index = 0; column_index < 6; ++column_index)
            set_pixel(ramp_image, row_index, column_index,
                      row_index * 40, column_index * 30, row_index * 10 + column_index * 5);
    all_passed &= check_mean(ramp_image, 3, "ramp 4x6");

    // 4. bigger window: the same ramp with a 5x5 window (reaches 2 pixels past each edge).
    all_passed &= check_mean(ramp_image, 5, "ramp 4x6, big window");

    cout << (all_passed ? "ALL MEAN TESTS PASSED" : "SOME MEAN TESTS FAILED") << "\n";
    return all_passed ? 0 : 1;
}
