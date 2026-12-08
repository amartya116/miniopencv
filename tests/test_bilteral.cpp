// Tests for src/core/algos/bilteral.cpp  (sliding-window version)
// Build and run:  build.bat test bilteral
//
// What is tested: every pixel is the centre of its own window.
//   window_radius = 1 (3x3 window, same as padding = 1 in bilteral.cpp)
//   border        = replicate (same as pad_replicate)
// For each output pixel p, each neighbour q in its window gets
//   weight = exp(-(row_offset^2 + column_offset^2)           / (2 sigma^2))   spatial
//          * exp(-(colour distance p <-> q, over R,G,B)^2     / (2 sigma^2))   range
// and output(p) = sum(weight * input(q)) / sum(weight), rounded to the nearest integer.
#include "../src/core/image.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
using namespace core;
using namespace std;

// The function under test lives in bilteral.cpp.
Image bilateral(Image& input, double sigma);

const int window_radius = 1;   // change this if you change padding in bilteral.cpp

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

// Reference sliding-window bilateral, written as plainly as possible.
// Replicate border = clamp the neighbour coordinates into the image.
Image reference_bilateral(const Image& input, double sigma) {
    int rows = input.rows();
    int columns = input.columns();
    int channels = input.channel();
    Image expected(rows, columns, channels, columns);
    for (int row_index = 0; row_index < rows; ++row_index) {
        for (int column_index = 0; column_index < columns; ++column_index) {
            const uint8_t* centre_pixel = input.row(row_index) + column_index * channels;
            double weight_sum = 0.0;
            double weighted_channel_sum[3] = {0.0, 0.0, 0.0};
            for (int row_offset = -window_radius; row_offset <= window_radius; ++row_offset) {
                for (int column_offset = -window_radius; column_offset <= window_radius; ++column_offset) {
                    int neighbour_row_index = clamp(row_index + row_offset, 0, rows - 1);
                    int neighbour_column_index = clamp(column_index + column_offset, 0, columns - 1);
                    const uint8_t* neighbour_pixel = input.row(neighbour_row_index) + neighbour_column_index * channels;
                    double spatial_distance_squared = double(row_offset * row_offset + column_offset * column_offset);
                    double colour_distance_squared = 0.0;
                    for (int channel_index = 0; channel_index < channels; ++channel_index) {
                        double channel_difference = double(centre_pixel[channel_index]) - neighbour_pixel[channel_index];
                        colour_distance_squared += channel_difference * channel_difference;
                    }
                    double weight = exp(-spatial_distance_squared / (2 * sigma * sigma)) *
                                    exp(-colour_distance_squared / (2 * sigma * sigma));
                    weight_sum += weight;
                    for (int channel_index = 0; channel_index < channels; ++channel_index)
                        weighted_channel_sum[channel_index] += weight * neighbour_pixel[channel_index];
                }
            }
            uint8_t* expected_pixel = expected.row(row_index) + column_index * channels;
            for (int channel_index = 0; channel_index < channels; ++channel_index)
                expected_pixel[channel_index] = (uint8_t)lround(weighted_channel_sum[channel_index] / weight_sum);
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

bool check_bilateral(Image& input, double sigma, const char* test_name) {
    cout << "===== " << test_name << " (sigma " << sigma << ", window "
         << 2 * window_radius + 1 << "x" << 2 * window_radius + 1 << ")\n";
    print_image(input, "input");
    Image expected = reference_bilateral(input, sigma);
    Image output = bilateral(input, sigma);
    print_image(output, "your output");
    print_image(expected, "expected");
    bool passed = images_close(output, expected);
    cout << (passed ? "PASS" : "FAIL") << "\n\n";
    return passed;
}

int main() {
    cout << unitbuf;   // flush after every print, so output before a crash is not lost
    bool all_passed = true;
    const double sigma = 2.0;

    // 1. flat colour (10,120,230): averaging identical pixels changes nothing,
    //    so the output must equal the input. Different values per channel catch mixed-up channels.
    Image flat_image(5, 5, 3, 5);
    for (int row_index = 0; row_index < 5; ++row_index)
        for (int column_index = 0; column_index < 5; ++column_index)
            set_pixel(flat_image, row_index, column_index, 10, 120, 230);
    all_passed &= check_bilateral(flat_image, sigma, "flat colour");

    // 2. sharp edge: left two columns black, right three columns (200,200,200).
    //    Colours across the edge are far apart, so they do not mix: output must equal input.
    Image edge_image(5, 5, 3, 5);
    for (int row_index = 0; row_index < 5; ++row_index)
        for (int column_index = 0; column_index < 5; ++column_index) {
            int value = column_index < 2 ? 0 : 200;
            set_pixel(edge_image, row_index, column_index, value, value, value);
        }
    all_passed &= check_bilateral(edge_image, sigma, "sharp edge");

    // 3. your prototype's 3x3 image: two reddish columns and one blue column.
    //    Reddish pixels smooth among themselves, blue among themselves, and the two never mix.
    Image prototype_image(3, 3, 3, 3);
    set_pixel(prototype_image, 0, 0, 200, 50, 50); set_pixel(prototype_image, 0, 1, 205, 55, 48); set_pixel(prototype_image, 0, 2, 40, 60, 210);
    set_pixel(prototype_image, 1, 0, 198, 48, 52); set_pixel(prototype_image, 1, 1, 202, 52, 50); set_pixel(prototype_image, 1, 2, 42, 58, 205);
    set_pixel(prototype_image, 2, 0, 204, 51, 49); set_pixel(prototype_image, 2, 1, 199, 49, 53); set_pixel(prototype_image, 2, 2, 38, 62, 215);
    all_passed &= check_bilateral(prototype_image, sigma, "prototype 3x3");

    // 4. small noise: flat (100,100,100) with one slightly brighter pixel (104,100,100) in the middle.
    //    The colours are close enough to mix, so the bright pixel is pulled down to about 102.
    //    A function that copies the input, or skips the averaging, fails here.
    Image noise_image(5, 5, 3, 5);
    for (int row_index = 0; row_index < 5; ++row_index)
        for (int column_index = 0; column_index < 5; ++column_index)
            set_pixel(noise_image, row_index, column_index, 100, 100, 100);
    set_pixel(noise_image, 2, 2, 104, 100, 100);
    all_passed &= check_bilateral(noise_image, sigma, "small noise");

    cout << (all_passed ? "ALL BILATERAL TESTS PASSED" : "SOME BILATERAL TESTS FAILED") << "\n";
    return all_passed ? 0 : 1;
}
