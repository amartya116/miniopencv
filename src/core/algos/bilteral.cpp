#include <iostream>
#include <cmath>
#include "image.hpp"
#include "storage.hpp"
#include "padding.hpp"
using namespace std;
using namespace core;
Image bilateral(Image &input,double sigma=2.0){
    int rows=input.rows();
    int columns=input.columns();
    int channel=input.channel();
    Image bilteralImage(rows,columns,channel,input.strides());
    uint8_t* imgnew=bilteralImage.imagedata()->data();
    int padding=1;
    int windowsize=2*padding+1;
    Image paddedimg=pad_replicate(input,padding);
    int paddedcolumns=columns+2*padding;
    uint8_t* paddeddata=paddedimg.imagedata()->data();

    for(int start_rows=0;start_rows<rows;start_rows++){
        for(int start_column=0;start_column<columns;start_column++){
            // centre of this window, set once per window
            int medianrows=start_rows+padding;
            int mediancolumns=start_column+padding;
            double centerR=paddeddata[(medianrows*paddedcolumns+mediancolumns)*channel+0];
            double centerG=paddeddata[(medianrows*paddedcolumns+mediancolumns)*channel+1];
            double centerB=paddeddata[(medianrows*paddedcolumns+mediancolumns)*channel+2];

            // loop 1: total weight of this window
            double weight=0.0;
            for(int m=start_rows;m<start_rows+windowsize;m++){
                for(int n=start_column;n<start_column+windowsize;n++){
                    weight+=exp(-(pow(centerR-paddeddata[(m*paddedcolumns+n)*channel+0],2.0)+pow(centerG-paddeddata[(m*paddedcolumns+n)*channel+1],2.0)+pow(centerB-paddeddata[(m*paddedcolumns+n)*channel+2],2.0))/(2*sigma*sigma))*
                        exp(-(pow(medianrows-m,2.0)+pow(mediancolumns-n,2.0))/(2*sigma*sigma));
                }
            }

            // loop 2: ADD every neighbour's share (needs the finished weight)
            double share_sum[3]={0.0,0.0,0.0};
            for(int m=start_rows;m<start_rows+windowsize;m++){
                for(int n=start_column;n<start_column+windowsize;n++){
                    double neighbour_weight=exp(-(pow(centerR-paddeddata[(m*paddedcolumns+n)*channel+0],2.0)+pow(centerG-paddeddata[(m*paddedcolumns+n)*channel+1],2.0)+pow(centerB-paddeddata[(m*paddedcolumns+n)*channel+2],2.0))/(2*sigma*sigma))*
                        exp(-(pow(medianrows-m,2.0)+pow(mediancolumns-n,2.0))/(2*sigma*sigma));
                    for(int k=0;k<channel;k++){
                        share_sum[k]+=(paddeddata[(m*paddedcolumns+n)*channel+k]/weight)*neighbour_weight;
                    }
                }
            }

            // one output pixel per window
            for(int k=0;k<channel;k++){
                imgnew[(start_rows*columns+start_column)*channel+k]=lround(share_sum[k]);
            }
        }
    }
    return bilteralImage;
}
