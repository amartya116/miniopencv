// Tests for src/core/algos/medianblur.cpp
// Build and run:  build.bat test medianblur
#include "../src/core/image.hpp"
#include <algorithm>
#include <iostream>
#include <vector>
using namespace core;
using namespace std;

// The function under test lives in medianblur.cpp.
Image medianblur(Image& input, int windowsize);

// 1-channel images only for now.
void print_image(const Image& image, const char* title) {
    cout << title << ":\n";
    for (int row_index = 0; row_index < image.rows(); ++row_index) {
        for (int column_index = 0; column_index < image.columns(); ++column_index) {
            cout << "\t" << +image.row(row_index)[column_index];
        }
        cout << "\n";
    }
    cout << "\n";
}

// Reference median filter, written as plainly as possible:
// for each pixel, collect the window_size x window_size neighbours
// (replicate border = clamp the coordinates into the image), sort, take the middle one.
Image reference_median(const Image& input, int window_size) {
    int rows = input.rows();
    int columns = input.columns();
    int window_radius = window_size / 2;
    Image expected(rows, columns, 1, columns);
    for (int row_index = 0; row_index < rows; ++row_index) {
        for (int column_index = 0; column_index < columns; ++column_index) {
            vector<uint8_t> window_values;
            for (int row_offset = -window_radius; row_offset <= window_radius; ++row_offset) {
                for (int column_offset = -window_radius; column_offset <= window_radius; ++column_offset) {
                    int source_row_index = clamp(row_index + row_offset, 0, rows - 1);
                    int source_column_index = clamp(column_index + column_offset, 0, columns - 1);
                    window_values.push_back(input.row(source_row_index)[source_column_index]);
                }
            }
            sort(window_values.begin(), window_values.end());
            expected.row(row_index)[column_index] = window_values[window_values.size() / 2];
        }
    }
    return expected;
}

bool images_equal(const Image& first, const Image& second) {
    if (first.rows() != second.rows() || first.columns() != second.columns()) return false;
    for (int row_index = 0; row_index < first.rows(); ++row_index) {
        for (int column_index = 0; column_index < first.columns(); ++column_index) {
            if (first.row(row_index)[column_index] != second.row(row_index)[column_index]) return false;
        }
    }
    return true;
}

bool check_median(Image& input, int window_size, const char* test_name) {
    cout << "===== " << test_name << " (window " << window_size << "x" << window_size << ")\n";
    print_image(input, "input");
    Image expected = reference_median(input, window_size);
    Image output = medianblur(input, window_size);
    print_image(output, "your output");
    print_image(expected, "expected");
    bool passed = images_equal(output, expected);
    cout << (passed ? "PASS" : "FAIL") << "\n\n";
    return passed;
}

int main() {
    bool all_passed = true;

    // 1. salt noise: flat image of 50 with one bright 255 pixel.
    //    A 3x3 median sees eight 50s and one 255, so the 255 disappears: output is all 50.
    Image salt_image(5, 5, 1, 5);
    for (int row_index = 0; row_index < 5; ++row_index)
        for (int column_index = 0; column_index < 5; ++column_index)
            salt_image.row(row_index)[column_index] = 50;
    salt_image.row(2)[2] = 255;
    all_passed &= check_median(salt_image, 3, "salt noise");

    // 2. ramp: every pixel different (1, 2, 3, ... 25), so a wrong window or index shows up.
    Image ramp_image(5, 5, 1, 5);
    for (int row_index = 0; row_index < 5; ++row_index)
        for (int column_index = 0; column_index < 5; ++column_index)
            ramp_image.row(row_index)[column_index] = row_index * 5 + column_index + 1;
    all_passed &= check_median(ramp_image, 3, "ramp 1..25");

    cout << (all_passed ? "ALL MEDIAN TESTS PASSED" : "SOME MEDIAN TESTS FAILED") << "\n";
    return all_passed ? 0 : 1;
}
