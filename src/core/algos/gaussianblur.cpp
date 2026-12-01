#include "../image.hpp"
#include <mkl.h>
#include <math.h>
#include <vector>
#include <iostream>
using namespace core;
using namespace std;
constexpr double SQRT_2PI = 2.50662827463100050242;
constexpr double INV_SQRT_2PI = 0.39894228040143267794;

// Returns a new image with `padding` extra pixels on every side.
// Each border pixel copies the nearest original pixel (replicate / clamp).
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

void gaussianblur(Image& input,float sigma,Image& output) {
    shared_ptr<storage> blurimagedata = input.imagedata();
    uint8_t* data=blurimagedata->data();
    int rows=input.rows();
    int columns=input.columns();
    int stride=input.strides();
    int channels=input.channel();
    int padding=ceil(3*sigma);   // same as kernel_radius: the kernel reaches this far past the edge
    int padded_rows = rows + 2 * padding;
    int padded_columns = columns + 2 * padding;
    Image gaussianblurimage(rows, columns, channels, stride);
    Image paddedimage(padded_rows, padded_columns, channels, stride);
    shared_ptr<storage> blurimagedatagaussian = gaussianblurimage.imagedata();
    uint8_t* gaussianblurdata=blurimagedatagaussian->data();
    uint8_t* outputdata=output.imagedata()->data();
    vector<float> guassian_kernel;
    int kernel_radius=ceil(3*sigma);
    int kernel_size=2*kernel_radius+1;
    float sum=0;
    guassian_kernel.resize(kernel_size*kernel_size);
    // create a kernel here
    for(int kernel_row_index=0;kernel_row_index<kernel_size;kernel_row_index++){
        for(int kernel_column_index=0;kernel_column_index<kernel_size;kernel_column_index++){
            guassian_kernel[kernel_row_index*kernel_size+kernel_column_index]=exp((-1*(pow(kernel_radius-kernel_row_index,2)+pow(kernel_radius-kernel_column_index,2)))/(2*(sigma*sigma)));
        }
    }
    for(int kernel_row_index=0;kernel_row_index<kernel_size;kernel_row_index++){
        for(int kernel_column_index=0;kernel_column_index<kernel_size;kernel_column_index++){
            sum+=guassian_kernel[kernel_row_index*kernel_size+kernel_column_index];
        }
    }
     for(int kernel_row_index=0;kernel_row_index<kernel_size;kernel_row_index++){
        for(int kernel_column_index=0;kernel_column_index<kernel_size;kernel_column_index++){
            guassian_kernel[kernel_row_index*kernel_size+kernel_column_index]=guassian_kernel[kernel_row_index*kernel_size+kernel_column_index]/sum;
        }
    }
    paddedimage=pad_replicate(input,padding);
    shared_ptr<storage> imagedatapadded = paddedimage.imagedata();
    uint8_t* paddedimagedata=imagedatapadded->data();
    for(int start_row=0;start_row+kernel_size<=padded_rows;start_row++){
        for(int start_column=0;start_column+kernel_size<=padded_columns;start_column++){
        float sumtemp=0;
        for(int kernel_itertor_row=start_row;kernel_itertor_row<start_row+kernel_size;kernel_itertor_row++){
                for(int kernel_itertor_column=start_column;kernel_itertor_column<start_column+kernel_size;kernel_itertor_column++){
                    sumtemp+=guassian_kernel[(kernel_itertor_row-start_row)*kernel_size+(kernel_itertor_column-start_column)]*paddedimagedata[kernel_itertor_row*padded_columns+kernel_itertor_column];
        }
        }
        outputdata[start_row*columns+start_column]=sumtemp;
}
    }
}

// ---------------- test: blur a single bright pixel ----------------
// 5x5 RGB image, all 0 except the centre pixel = 255.
// A correct blurt 255 into a small bell shape whose values add up to about 255.
