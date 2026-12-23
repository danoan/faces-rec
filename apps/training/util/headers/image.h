#ifndef __C_IMAGE__
#define __C_IMAGE__

#include <stdio.h>
#include <stdlib.h>
#include <wand/MagickWand.h>
#include "basic.h"

typedef unsigned long ulong;

#define A1 0
#define A2 1
#define B1 2
#define B2 3
#define C1 4
#define C2 5
#define D1 6
#define D2 7
#define W 8
#define H 9

#define HEIGHT 0
#define WIDTH 1

void loadImage(ulong*** data,const char* filepath,Point* size);
void loadAsOriginalImage(ulong*** data, const char* filepath,Point* size);

void freeImgData(ulong** img_data,Point img_size);

/*Shrinks the pixels in place by averaging boxes of about factor x factor pixels*/
void shrinkImage(ulong*** data, Point* size, double factor);

/*How many different crops an image has*/
int countCrops(Point img_size, int crop_width, int crop_height, int shift_step);

void getSize(const char* filepath,Point* size);
void drawRectangles(const char* filepath,int num_boxes,int** boxes, const char* color, int save, const char* save_path, bool display=false);

void drawRectangles(MagickWand* image_wand,int num_boxes,int** boxes, const char* color);
void drawRectangles(MagickWand* image_wand,int num_boxes,int** boxes, const char* color, int save, const char* save_path);

#endif