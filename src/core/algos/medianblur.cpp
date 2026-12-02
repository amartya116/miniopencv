#include <iostream>
#include <algorithm>
#include "image.hpp"
#include "storage.hpp"
#include "padding.hpp"
#include <vector>
using namespace core;
using namespace std;
Image medianblur(Image &input,int windowsize){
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
    paddedImage=pad_replicate(input,1);
    uint8_t* paddeddata=paddedImage.imagedata()->data();
    vector<uint8_t> medianblurdatatemp;
    for(int startrows=0;startrows<=paddedrows-windowsize;startrows++){
        for( int startcolumns=0;startcolumns<=paddedcolumns-windowsize;startcolumns++){
            for(int windowrowiterator=startrows;windowrowiterator<startrows+windowsize;windowrowiterator++){
                  for(int windowcolumniterator=startcolumns;windowcolumniterator<startcolumns+windowsize;windowcolumniterator++){
                    medianblurdatatemp.push_back(paddeddata[windowrowiterator*paddedcolumns+windowcolumniterator]);
            }
            }
            sort(medianblurdatatemp.begin(),medianblurdatatemp.end());
            outputdata[startrows*columns+startcolumns]=(medianblurdatatemp.size()%2==1)?medianblurdatatemp[(medianblurdatatemp.size()+1)/2]:((medianblurdatatemp[medianblurdatatemp.size()/2]+medianblurdatatemp[(medianblurdatatemp.size()/2)+1])/2);
            medianblurdatatemp.clear();
        } 
    }
    return outputImage;
} 