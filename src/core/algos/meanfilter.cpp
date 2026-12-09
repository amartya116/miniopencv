#include <iostream>
#include <algorithm>
#include "image.hpp"
#include "storage.hpp"
#include "padding.hpp"
#include <vector>
#include <numeric>
using namespace core;
using namespace std;
Image meanfilter(Image &input,int windowsize){
    shared_ptr<storage> inputstoragedata=input.imagedata();
    uint8_t* inputdata=inputstoragedata->data();
    int padding=windowsize/2;
 
    int rows=input.rows();
    int columns=input.columns();
    int channels=input.channel();
    int strides=input.strides();
    int paddedrows=rows+2*padding;
    int paddedcolumns=columns+2*padding;
    Image paddedImage(paddedrows,paddedcolumns,channels,strides);
    Image outputImage(rows,columns,channels,strides);
    uint8_t* outputdata=outputImage.imagedata()->data();
    paddedImage=pad_replicate(input,padding);
    uint8_t* paddeddata=paddedImage.imagedata()->data();
    int sumR=0,sumB=0,sumG=0;
    for(int startrows=0;startrows<=paddedrows-windowsize;startrows++){
        for( int startcolumns=0;startcolumns<=paddedcolumns-windowsize;startcolumns++){
            sumR=0,sumB=0,sumG=0;
            for(int windowrowiterator=startrows;windowrowiterator<startrows+windowsize;windowrowiterator++){
                  for(int windowcolumniterator=startcolumns;windowcolumniterator<startcolumns+windowsize;windowcolumniterator++){
                        sumR+=paddeddata[(windowrowiterator*paddedcolumns+windowcolumniterator)*channels+0];
                        sumB+=paddeddata[(windowrowiterator*paddedcolumns+windowcolumniterator)*channels+2];
                        sumG+=paddeddata[(windowrowiterator*paddedcolumns+windowcolumniterator)*channels+1];
                    }
                    outputdata[(startrows*columns+startcolumns)*channels+0]=sumR/(windowsize*windowsize);
                    outputdata[(startrows*columns+startcolumns)*channels+1]=sumG/(windowsize*windowsize);
                    outputdata[(startrows*columns+startcolumns)*channels+2]=sumB/(windowsize*windowsize);
            }     
            }
        } 
     return outputImage;
} 