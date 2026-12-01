// Tests for src/core/algos/gaussianblur.cpp
// Build and run:  build.bat test
#include "../src/core/image.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>
using namespace core;
using namespace std;

// The functions under test live in gaussianblur.cpp.
// (Move these two lines into a gaussianblur.hpp once you make one.)
Image pad_replicate(const Image& input, int padding);
vector<float> make_gaussian_kernel(float sigma);

// ---------------- test for pad_replicate ----------------

// Gives every byte a unique value: (pixel number * 10) + channel_index,
// so a wrongly copied pixel or channel shows up immediately.
void fill_unique(Image& image) {
    for (int row_index = 0; row_index < image.rows(); ++row_index) {
        uint8_t* row_start = image.row(row_index);
        for (int column_index = 0; column_index < image.columns(); ++column_index) {
            for (int channel_index = 0; channel_index < image.channel(); ++channel_index) {
                int pixel_number = row_index * image.columns() + column_index;
                row_start[column_index * image.channel() + channel_index] = pixel_number * 10 + channel_index;
            }
        }
    }
}

// Checks every pixel of the padded image against the replicate rule:
// padded(row_index, column_index) == input(clamped row_index - padding, clamped column_index - padding)
bool check_pad_replicate(const Image& input, int padding, const char* test_name) {
    Image padded = pad_replicate(input, padding);
    int rows = input.rows();
    int columns = input.columns();
    int channels = input.channel();

    bool all_match = padded.rows() == rows + 2 * padding && padded.columns() == columns + 2 * padding;
    for (int padded_row_index = 0; padded_row_index < padded.rows(); ++padded_row_index) {
        int source_row_index = clamp(padded_row_index - padding, 0, rows - 1);
        for (int padded_column_index = 0; padded_column_index < padded.columns(); ++padded_column_index) {
            int source_column_index = clamp(padded_column_index - padding, 0, columns - 1);
            const uint8_t* padded_pixel = padded.row(padded_row_index) + padded_column_index * channels;
            const uint8_t* source_pixel = input.row(source_row_index) + source_column_index * channels;
            for (int channel_index = 0; channel_index < channels; ++channel_index) {
                if (padded_pixel[channel_index] != source_pixel[channel_index]) all_match = false;
            }
        }
    }

    // print channel 0 so you can see the padding
    cout << test_name << " (channel 0, padding " << padding << "):\n";
    for (int padded_row_index = 0; padded_row_index < padded.rows(); ++padded_row_index) {
        for (int padded_column_index = 0; padded_column_index < padded.columns(); ++padded_column_index) {
            cout << setw(5) << +padded.row(padded_row_index)[padded_column_index * channels];
        }
        cout << "\n";
    }
    cout << (all_match ? "PASS" : "FAIL") << "\n\n";
    return all_match;
}

bool test_pad_replicate() {
    bool all_passed = true;

    // 1. plain 2x3 RGB image
    Image small_image(2, 3, 3, 3);
    fill_unique(small_image);
    all_passed &= check_pad_replicate(small_image, 2, "plain 2x3 image");

    // 2. padding 0 must give back an identical copy
    all_passed &= check_pad_replicate(small_image, 0, "padding 0");

    // 3. cropped view: offset != 0 and strides (5) != columns (3)
    Image big_image(4, 5, 3, 5);
    fill_unique(big_image);
    Image cropped_image = big_image.crop(1, 1, 2, 3);
    all_passed &= check_pad_replicate(cropped_image, 2, "2x3 crop of a 4x5 image");

    cout << (all_passed ? "ALL PAD TESTS PASSED" : "SOME PAD TESTS FAILED") << "\n";
    return all_passed;
}

// ---------------- test for the gaussian kernel ----------------

// Builds a reference kernel straight from the formula and compares make_gaussian_kernel against it:
//   kernel_radius = ceil(3 * sigma),  kernel_size = 2 * kernel_radius + 1
//   row_offset    = kernel_row_index - kernel_radius   (same for columns)
//   weight        = exp(-(row_offset^2 + column_offset^2) / (2 * sigma^2)), then every weight divided by the sum
bool check_gaussian_kernel(float sigma) {
    int expected_radius = (int)ceil(3 * sigma);
    int expected_size = 2 * expected_radius + 1;
    vector<float> kernel = make_gaussian_kernel(sigma);

    cout << "sigma " << sigma << ": expected " << expected_size << "x" << expected_size
         << " = " << expected_size * expected_size << " weights, got " << kernel.size() << "\n";
    if ((int)kernel.size() != expected_size * expected_size) {
        cout << "  FAIL (wrong size, other checks skipped)\n\n";
        return false;
    }

    // reference kernel
    vector<double> reference(expected_size * expected_size);
    double reference_sum = 0;
    for (int kernel_row_index = 0; kernel_row_index < expected_size; ++kernel_row_index) {
        for (int kernel_column_index = 0; kernel_column_index < expected_size; ++kernel_column_index) {
            int row_offset = kernel_row_index - expected_radius;
            int column_offset = kernel_column_index - expected_radius;
            double weight = exp(-(row_offset * row_offset + column_offset * column_offset) / (2.0 * sigma * sigma));
            reference[kernel_row_index * expected_size + kernel_column_index] = weight;
            reference_sum += weight;
        }
    }
    for (double& weight : reference) weight /= reference_sum;

    // compare
    double kernel_sum = 0;
    double largest_difference = 0;
    bool symmetric = true;
    for (int kernel_row_index = 0; kernel_row_index < expected_size; ++kernel_row_index) {
        for (int kernel_column_index = 0; kernel_column_index < expected_size; ++kernel_column_index) {
            int position = kernel_row_index * expected_size + kernel_column_index;
            int transposed_position = kernel_column_index * expected_size + kernel_row_index;
            int mirrored_position = (expected_size - 1 - kernel_row_index) * expected_size + kernel_column_index;
            kernel_sum += kernel[position];
            largest_difference = max(largest_difference, fabs(kernel[position] - reference[position]));
            if (fabs(kernel[position] - kernel[transposed_position]) > 1e-7 ||
                fabs(kernel[position] - kernel[mirrored_position]) > 1e-7) symmetric = false;
        }
    }

    // print small kernels so you can see them
    if (expected_size <= 7) {
        cout << fixed << setprecision(5);
        for (int kernel_row_index = 0; kernel_row_index < expected_size; ++kernel_row_index) {
            cout << "  ";
            for (int kernel_column_index = 0; kernel_column_index < expected_size; ++kernel_column_index) {
                cout << setw(9) << kernel[kernel_row_index * expected_size + kernel_column_index];
            }
            cout << "\n";
        }
        cout << defaultfloat;
    }

    bool sum_ok = fabs(kernel_sum - 1.0) < 1e-4;
    bool values_ok = largest_difference < 1e-5;
    cout << "  sum = " << kernel_sum << (sum_ok ? "  ok" : "  WRONG (should be 1)") << "\n";
    cout << "  symmetric: " << (symmetric ? "yes  ok" : "NO  WRONG") << "\n";
    cout << "  largest difference from reference: " << largest_difference << (values_ok ? "  ok" : "  WRONG") << "\n";
    bool passed = sum_ok && symmetric && values_ok;
    cout << "  " << (passed ? "PASS" : "FAIL") << "\n\n";
    return passed;
}

bool test_gaussian_kernel() {
    bool all_passed = true;
    all_passed &= check_gaussian_kernel(1.0f);   // radius 3, 7x7
    all_passed &= check_gaussian_kernel(0.5f);   // radius ceil(1.5) = 2, 5x5
    all_passed &= check_gaussian_kernel(1.5f);   // radius ceil(4.5) = 5, 11x11
    cout << (all_passed ? "ALL KERNEL TESTS PASSED" : "SOME KERNEL TESTS FAILED") << "\n";
    return all_passed;
}

int main() {
    bool pad_passed = test_pad_replicate();
    cout << "\n";
    bool kernel_passed = test_gaussian_kernel();
    return (pad_passed && kernel_passed) ? 0 : 1;
}
