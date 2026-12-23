/*
C interface of the face detection library. It only takes pixels, so whoever calls it reads the images.

    char error[256];
    fd_detector* d = fd_load("cascade",error,sizeof(error));
    fd_box* boxes;
    int n = fd_detect(d,grey,width,height,40,&boxes,error,sizeof(error));
    ...
    fd_free_boxes(boxes);
    fd_free(d);

A detector can be used by several threads at the same time.
*/
#ifndef FACEDETECT_H
#define FACEDETECT_H

#if defined(__GNUC__)
#define FD_API __attribute__((visibility("default")))
#else
#define FD_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct fd_detector fd_detector;

typedef struct{
	int x,y,w,h;
	double score;	/*By how much the votes exceeded what was needed*/
	int windows;	/*How many windows around this one were also taken for a face*/
} fd_box;

/*Reads a cascade. NULL if it fails, and then error has the reason*/
FD_API fd_detector* fd_load(const char* cascade_path, char* error, int error_size);
FD_API void fd_free(fd_detector* detector);

/*Side in pixels of the smallest face it can find*/
FD_API int fd_smallest_face(const fd_detector* detector);

/*
Looks for faces of at least min_face pixels. grey: width*height pixels from 0 to 255, row by row.
Returns how many faces there are, or -1 if it fails. boxes: the faces, best score first. Free them with fd_free_boxes.
*/
FD_API int fd_detect(const fd_detector* detector, const unsigned char* grey, int width, int height, int min_face,
	fd_box** boxes, char* error, int error_size);
FD_API void fd_free_boxes(fd_box* boxes);

#ifdef __cplusplus
}
#endif

#endif
