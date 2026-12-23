#include "../headers/image.h"

#include <algorithm>
#include <stdexcept>
#include <string>

static MagickWand* openImage(const char* filepath){
	MagickWand* wand = NewMagickWand();
	if(MagickReadImage(wand,filepath)==MagickFalse){
		DestroyMagickWand(wand);
		throw std::runtime_error(std::string("Image could not be read: ") + filepath);
	}
	return wand;
}

//Grey level from 0 to 255. Truncating instead of rounding loses one level on many pixels.
static ulong greyLevel(PixelWand* p){
	return (ulong) (PixelGetBlue(p)*255 + 0.5);
}

void getSize(const char* filepath,Point* size){
	MagickWand * image_wand;
	MagickBooleanType status;

	image_wand = openImage(filepath);

	size->y = MagickGetImageHeight(image_wand);
	size->x = MagickGetImageWidth(image_wand);

	DestroyMagickWand(image_wand);
}

void loadImage(ulong*** data, const char* filepath,Point* size){
	MagickWand * image_wand;
	PixelIterator* iterator;
	MagickBooleanType status;
	MagickPixelPacket pixel;
	PixelWand** pixels;

	long x,y;
	ulong line_sum;

	image_wand = openImage(filepath);

	iterator=NewPixelIterator(image_wand);

	size->y = MagickGetImageHeight(image_wand);
	size->x = MagickGetImageWidth(image_wand);

	// printf("MAGICK %lu %lu\n",size->y,size->x);

	if(data==NULL){
		DestroyPixelIterator(iterator);
		DestroyMagickWand(image_wand);
		return;
	}

	(*data) = (unsigned long**) malloc(sizeof(unsigned long*)*(size->y));


	for (y=0; y < size->y; ++y){		
	    pixels=PixelGetNextIteratorRow(iterator,&(size->x));
	    (*data)[y] = (unsigned long*) calloc(size->x,sizeof(unsigned long));

	    if ( (pixels == (PixelWand **) NULL) ) break;

	    line_sum=0;
	    for (x=0; x < (long) size->x; ++x){
	    	line_sum+= greyLevel(pixels[x]);

	    	if(y>0){
	    		(*data)[y][x] = (*data)[y-1][x] + line_sum;
	    	}else{
	    		(*data)[y][x] = line_sum;
	    	}
	
	    	// printf("%lu\n",(*data)[y][x]);
    	}	
    }
    DestroyPixelIterator(iterator);
    DestroyMagickWand(image_wand);	    
}

void loadAsOriginalImage(ulong*** data, const char* filepath,Point* size){
	MagickWand * image_wand;
	PixelIterator* iterator;
	MagickBooleanType status;
	MagickPixelPacket pixel;
	PixelWand** pixels;

	long x,y;

	image_wand = openImage(filepath);

	iterator=NewPixelIterator(image_wand);

	size->y = MagickGetImageHeight(image_wand);
	size->x = MagickGetImageWidth(image_wand);

	if(data==NULL){
		DestroyPixelIterator(iterator);
		DestroyMagickWand(image_wand);
		return;
	}

	(*data) = (unsigned long**) malloc(sizeof(unsigned long*)*(size->y));


	for (y=0; y < size->y; ++y){		
	    pixels=PixelGetNextIteratorRow(iterator,&(size->x));
	    (*data)[y] = (unsigned long*) calloc(size->x,sizeof(unsigned long));

	    if ( (pixels == (PixelWand **) NULL) ) break;

	    for (x=0; x < (long) size->x; ++x){
    		(*data)[y][x] = greyLevel(pixels[x]);
    		
    	}	
    }    

    DestroyPixelIterator(iterator);
    DestroyMagickWand(image_wand);	    
}

int getImageCrops(ulong**** data, const char* filepath, int* crop_start_index, int* total_read, int ncrops, int maxCrops, int crop_width, int crop_height, int shift_step, int random_hop, int(* checkData)(ulong**,Point,void*), void* vp){
	ulong** img_data;
	Point img_size;
	loadAsOriginalImage(&img_data,filepath,&img_size);	//Jah retorna com as somas do integral image		
	return getImageCrops(data,&img_data,&img_size,crop_start_index,total_read,ncrops,maxCrops,crop_width,crop_height,shift_step,random_hop,checkData,vp,1);
}

int getImageCrops(ulong**** data, ulong*** img_data, Point* img_size, const char* filepath, int* crop_start_index, int* total_read, int ncrops, int maxCrops, int crop_width, int crop_height, int shift_step, int random_hop, int(* checkData)(ulong**,Point,void*), void* vp){
	printf("IMG LOADED \n");
	loadAsOriginalImage(img_data,filepath,img_size);	//Jah retorna com as somas do integral image		
	return getImageCrops(data,img_data,img_size,crop_start_index,total_read,ncrops,maxCrops,crop_width,crop_height,shift_step,random_hop,checkData,vp,0);
}

int getImageCrops(ulong**** data, ulong*** img_data, Point* img_size, int* crop_start_index, int* total_read, int ncrops, int maxCrops, int crop_width, int crop_height, int shift_step, int random_hop, int(* checkData)(ulong**,Point,void*), void* vp, int freeImg){
	int x,y;

	int columns = (img_size->x - crop_width)/shift_step + 1;	//Horizontal positions of the crop

	(*data) = (ulong***) malloc(sizeof(*data)*ncrops);

	int t,h;
	for(t=0;t<ncrops;t++){
		(*data)[t] = (ulong**) malloc(sizeof(**data)*crop_height);		
		for(h=0;h<crop_height;h++){
			(*data)[t][h] = (ulong*) malloc(sizeof(***data)*crop_width);
		}
	}

	// int** boxes = (int**) malloc(sizeof(int*)*ncrops);
	// int k;
	// for(int k=0;k<ncrops;k++){
	// 	boxes[k] = (int*) malloc(sizeof(int)*4);
	// }

	int total_crops=0;
	int i = *crop_start_index;
	ulong line_sum;
	while(total_crops<ncrops && (*total_read)<maxCrops){
		Point loc;
		loc.x = (i%columns)*shift_step;
		loc.y = (i/columns)*shift_step;

		// boxes[total_crops][0] = loc.x;
		// boxes[total_crops][1] = loc.y;
		// boxes[total_crops][2] = loc.x + crop_width;
		// boxes[total_crops][3] = loc.y + crop_height;

		for(y=0;y<crop_height;y++){			
			line_sum=0;
			for(x=0;x<crop_width;x++){
				line_sum+=(*img_data)[loc.y+y][loc.x+x];

				if(y>0){
					(*data)[total_crops][y][x] = (*data)[total_crops][y-1][x] + line_sum;				
				}else{
					(*data)[total_crops][y][x] = line_sum;			
				}		
			}
		}

		Point crop_size;
		crop_size.x = crop_width;
		crop_size.y = crop_height;

		if(vp==NULL){
			total_crops+=1;
		}else{
			if(checkData((*data)[total_crops],crop_size,vp)==1){
				total_crops+=1;
			}
		}

		i=(i+random_hop)%maxCrops;
		(*total_read)+=1;
	}
	*crop_start_index = i;

	// drawRectangles( (Config::DATASET_PATH+"/sun/com_faces/1.pgm").c_str(),total_crops,boxes,"Green");

	for(t=total_crops;t<ncrops;t++){
		for(h=0;h<crop_height;h++){
			free((*data)[t][h]);
		}
		free((*data)[t]);
	}

	if(freeImg==1){
		freeImgData(*img_data,*img_size);
	}

	return total_crops;
}

void freeImgData(ulong** img_data,Point img_size){
	for(int i=0;i<img_size.y;i++){
		free(img_data[i]);
	}
	free(img_data);		
}

int countCrops(Point img_size, int crop_width, int crop_height, int shift_step){
	if(img_size.x<crop_width || img_size.y<crop_height) return 0;
	return ((img_size.x-crop_width)/shift_step+1) * ((img_size.y-crop_height)/shift_step+1);
}

void shrinkImage(ulong*** data, Point* size, double factor){
	if(factor<=1) return;

	Point small;
	small.x = (ulong) (size->x/factor);
	small.y = (ulong) (size->y/factor);

	ulong** out = (ulong**) malloc(sizeof(ulong*)*small.y);
	for(ulong y=0;y<small.y;y++){
		out[y] = (ulong*) malloc(sizeof(ulong)*small.x);
		ulong y0 = (ulong)(y*factor), y1 = std::min((ulong)((y+1)*factor),size->y);
		for(ulong x=0;x<small.x;x++){
			ulong x0 = (ulong)(x*factor), x1 = std::min((ulong)((x+1)*factor),size->x);
			ulong sum=0, n=(y1-y0)*(x1-x0);
			for(ulong i=y0;i<y1;i++) for(ulong j=x0;j<x1;j++) sum+=(*data)[i][j];
			out[y][x] = (sum + n/2)/n;
		}
	}

	freeImgData(*data,*size);
	*data = out;
	*size = small;
}

void drawRectangles(const char* filepath,int num_boxes,int** boxes, const char* color, int save, const char* save_path, bool display){
	MagickWand* image_wand;
	DrawingWand* d_wand;
	PixelWand* c_wand;

	MagickBooleanType status;
	MagickPixelPacket pixel;

	long x,y;
	ulong line_sum;

	// printf("%d\n",num_boxes);

	image_wand = openImage(filepath);
	d_wand = NewDrawingWand();
	c_wand = NewPixelWand();

	PixelSetColor(c_wand,color);
	DrawSetFillOpacity(d_wand,0.0);
	DrawSetStrokeColor(d_wand,c_wand);
	DrawSetStrokeWidth(d_wand,1);

	// printf("BEFORE DRAW\n");

	int i;
	for(i=0;i<num_boxes;i++){
		DrawRectangle(d_wand,boxes[i][0],boxes[i][1],boxes[i][2],boxes[i][3]);	
	}	

	MagickDrawImage(image_wand,d_wand);		

	if(save==1){
	    if(MagickWriteImage(image_wand,save_path)==MagickFalse) throw std::runtime_error(std::string("Image could not be written: ") + save_path);
	    printf("%s\n",save_path);
	}

	if(display) MagickDisplayImage(image_wand,"");
	DestroyDrawingWand(d_wand);
	DestroyPixelWand(c_wand);
	DestroyMagickWand(image_wand);	   
}

void drawRectangles(MagickWand* image_wand,int num_boxes,int** boxes, const char* color){
	drawRectangles(image_wand,num_boxes,boxes,color,0, "");
}

void drawRectangles(MagickWand* image_wand,int num_boxes,int** boxes, const char* color, int save, const char* save_path){
	DrawingWand* d_wand;
	PixelWand* c_wand;

	MagickPixelPacket pixel;

	long x,y;
	ulong line_sum;

	// printf("%d\n",num_boxes);
	d_wand = NewDrawingWand();
	c_wand = NewPixelWand();

	PixelSetColor(c_wand,color);
	DrawSetFillOpacity(d_wand,1.0);
	DrawSetFillColor(d_wand,c_wand);
	DrawSetStrokeColor(d_wand,c_wand);
	DrawSetStrokeWidth(d_wand,1);

	// printf("BEFORE DRAW\n");

	int i;
	for(i=0;i<num_boxes;i++){
		DrawRectangle(d_wand,boxes[i][0],boxes[i][1],boxes[i][2],boxes[i][3]);	
	}	

	if(save==1){
	    FILE* f;
	    f = fopen(save_path,"wb");
	    printf("%s\n",save_path);
		MagickWriteImageFile(image_wand,f);		
	}	
	
	MagickDrawImage(image_wand,d_wand);			
}