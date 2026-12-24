/*
What the pages of the lesson ask the C++ code. It does no mathematics of its own: it calls facedetect and facetrain, so
that the student sees what the real programs do. Compiled to WebAssembly for the page, and to a normal program for the
tests.

Functions that answer with more than one number leave them in lesson_out(), and return how many there are. A feature is
always given by its type (0: two blocks side by side, 1: one over the other, 2: three side by side, 3: three one over the
other, 4: four, crossed), and by its place and size in a window of 24x24 pixels.
*/
#ifndef LESSON_H
#define LESSON_H

/*Also keeps the function in the WebAssembly file, where it would seem that nobody calls it*/
#define LESSON_API __attribute__((used,visibility("default")))

#ifdef __cplusplus
extern "C" {
#endif

LESSON_API const double* lesson_out(void);

/*Drawings. They return width*height pixels, valid until the next drawing*/
LESSON_API const unsigned char* lesson_draw_face(int seed, int side);
LESSON_API const unsigned char* lesson_draw_other(int seed, int side);
LESSON_API const unsigned char* lesson_draw_picture(int seed, int width, int height, int faces);

/*The image that the functions below look at. Write the pixels in lesson_pixels, and then call lesson_use*/
LESSON_API unsigned char* lesson_pixels(int width, int height);
LESSON_API void lesson_use(void);

/*The table of the sums: each number is the sum of all the pixels above and to the left, itself included*/
LESSON_API int lesson_table(void);
LESSON_API double lesson_sum(int x, int y, int w, int h);          /*With the table*/
LESSON_API double lesson_slow_sum(int x, int y, int w, int h);     /*Pixel by pixel*/
LESSON_API double lesson_repeat(int slow, int x, int y, int w, int h, int times);     /*To measure the time. Returns the total*/

/*black: 1 or 0, x, y, w and h of each block of a feature*/
LESSON_API int lesson_blocks(int type, int w, int h);

/*mean of the black blocks, mean of the white ones, contrast (standard deviation) of the window, value of the feature.
The window is the square of the image that starts in wx,wy. Nothing if the feature does not fit*/
LESSON_API int lesson_feature(int type, int x, int y, int w, int h, int wx, int wy, int side);

/*Makes images to learn from, the faces first. All start with the same weight. Returns how many there are*/
LESSON_API int lesson_training(int faces, int others, int seed);
LESSON_API const unsigned char* lesson_training_image(int i);      /*24x24*/

/*The value of a feature in each image*/
LESSON_API int lesson_values(int type, int x, int y, int w, int h);

/*What a rule says of each image (1: face), being that value below (direction 1) or above (-1) the threshold*/
LESSON_API int lesson_rule(int type, int x, int y, int w, int h, double threshold, int direction);

/*threshold, direction, and the share of the images that it gets wrong: the best that can be done with that feature*/
LESSON_API int lesson_best_cut(int type, int x, int y, int w, int h);

/*type, x, y, w, h of the feature with the best cut of all, and how many were tried. It does not change the learning below*/
LESSON_API int lesson_best_feature(void);

/*type, x, y, w, h of every feature that lesson_train_cascade can choose, in the order it tries them. The ones above are only the
two simplest types of them, and large*/
LESSON_API int lesson_list(void);

/*Learning. lesson_rounds starts again, and returns how many features can be chosen*/
LESSON_API int lesson_rounds(void);
/*Adds the best rule of all: type, x, y, w, h, threshold, direction, votes that it has, error. Nothing when no rule helps*/
LESSON_API int lesson_round(void);
LESSON_API int lesson_weights(void);       /*Of each image. The sum is 1*/
LESSON_API int lesson_votes(void);         /*Share of the votes that say face, for each image*/

/*
Trains a small cascade with drawings, as the trainer program does.
For each stage: number of features, share of the votes that it asks for, false positives and detection up to it.
*/
LESSON_API int lesson_train_cascade(int seed);

/*There are two cascades. lesson_train_cascade makes the 0. The page keeps the one of the facedetect library in the 1*/
LESSON_API int lesson_load(int cascade, const char* path);         /*Returns the number of stages, or -1*/
LESSON_API int lesson_save(int cascade, const char* path);         /*0, or -1 if it fails*/
LESSON_API int lesson_stage(int cascade, int stage);               /*type, x, y, w, h, votes of each feature*/

/*Share of the votes and share that is needed, for each stage that looks at the window. The last one is the one that refuses it, if any does*/
LESSON_API int lesson_window(int cascade, int x, int y, int side);

/*Every window that is looked at: x, y, side, stages that it passes*/
LESSON_API int lesson_scan(int cascade, int min_face);

/*Like facedetect: x, y, side, windows around it, of each face. all: every window that passes, instead of one for each face*/
LESSON_API int lesson_find(int cascade, int min_face, int all);

/*How the windows that pass are joined: x, y, side, group of each one, the best score first. So, the first of a group is the one that
stays. The groups are numbered from 0. lesson_find also leaves out the groups that are inside of another*/
LESSON_API int lesson_groups(int cascade, int min_face);

#ifdef __cplusplus
}
#endif

#endif
