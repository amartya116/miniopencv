#include "../image.hpp"
#include <mkl.h>
#include <math.h>
#include <vector>
#include <iostream>
#include "../padding.hpp"
using namespace core;
using namespace std;
constexpr double SQRT_2PI = 2.50662827463100050242;
constexpr double INV_SQRT_2PI = 0.39894228040143267794;

// Returns a new image with `padding` extra pixels on every side.
// Each border pixel copies the nearest original pixel (replicate / clamp).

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
