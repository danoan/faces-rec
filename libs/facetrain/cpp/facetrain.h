/*
C interface of the training library. It only takes pixels, so whoever calls it reads the images.
A process can only run one training at a time, because the random choices are shared.
*/
#ifndef FACETRAIN_H
#define FACETRAIN_H

#if defined(__GNUC__)
#define FT_API __attribute__((visibility("default")))
#else
#define FT_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*Groups of images*/
enum{ FT_TRAINING_FACES, FT_VALIDATION_FACES, FT_TRAINING_SCENES, FT_VALIDATION_SCENES, FT_GROUPS };

/*Why a training ended*/
enum{ FT_ERROR=-1, FT_REACHED, FT_MAX_STAGES, FT_NO_IMPROVEMENT, FT_NO_IMAGES, FT_CANCELLED };

/*See trainer/headers/trainingOptions.h*/
typedef struct{
	int window;				/*Side of the faces, in pixels*/
	int step;
	int smallest_feature;

	double false_positives;
	double detection;
	double stage_false_positives;
	double stage_detection;
	int stages;
	int stage_features;

	int faces;
	int validation_faces;
	int scenes;
	int validation_scenes;
	int first_scenes;

	int seed;
	int threads;
} ft_options;

typedef struct{
	int number;				/*From 0*/
	int features;
	int total_features;
	int images;
	double false_positives;	/*Of the cascade so far, on the validation images*/
	double detection;
} ft_stage;

/*All are called from the thread that called ft_train*/
typedef struct{
	void* user;				/*Given back in every call*/

	/*Writes width*height grey levels in pixels. Returns 0 if the image could not be read, and then the training ends with an error*/
	int (*load)(void* user, int group, int index, unsigned char* pixels, int width, int height);

	/*The others may be NULL. cancelled: 1 to stop the training, and keep the stages already done*/
	int (*cancelled)(void* user);
	void (*started)(void* user, int features);
	/*A feature was added. The rates are those of the stage alone*/
	void (*feature)(void* user, int stage, int features, double false_positives, double detection);
	/*cascade: the text of the cascade file up to this stage*/
	void (*stage)(void* user, const ft_stage* stage, const char* cascade);
	void (*searching)(void* user, int training, int have, int wanted);
	void (*message)(void* user, const char* text);
} ft_callbacks;

/*
sizes[group][2*i] and sizes[group][2*i+1] are the width and height of image i of the group, which has counts[group] images.
Returns why the training ended, or FT_ERROR, and then error has the reason.
*/
FT_API int ft_train(const ft_options* options, const int counts[FT_GROUPS], const int* const sizes[FT_GROUPS],
	const ft_callbacks* callbacks, char* error, int error_size);

#ifdef __cplusplus
}
#endif

#endif
