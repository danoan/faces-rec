faces-rec
=========

Face detection (Viola-Jones, in C++) and face recognition (eigenfaces, in Python 3).

    pip install .         # needs g++

    faces detect photo.jpg --draw marked.png
    faces enroll people/ --model my.npz
    faces identify photo.jpg --model my.npz

`people/` has one folder for each person, named after them, with photos where they are the only main face. `enroll` lists the
photos that it could not use, and says how well it expects to work with the others. Read that line, because it depends
on the photos. Measured with `apps/faces/evaluate.py`, with 5 photos of each person:

- AT&T (30 people, posed photos): 63% of the known faces named right, 4% wrong, the others "unknown". 90% of the strangers refused.
- LFW (20 people, press photos of any day): 11% named right, 5% wrong, the others "unknown". 92% of the strangers refused.

`detect` and `identify` print JSON with `--json`. `faces COMMAND --help` lists the options.

    libs/facedetect     finds faces. C++, with a C interface (cpp/facedetect.h) and a Python package
    libs/facerec        tells whose face it is. Python
    apps/faces          the program above, which only uses the two libraries
    apps/training       the programs that train and measure the detector

In Python:

    import facedetect, facerec
    boxes = facedetect.Detector().detect(grey, min_face=40)         # grey: 2-D numpy array of uint8
    match = facerec.FaceRecognizer.load("my.npz").identify(facerec.prepare_face(grey, boxes[0]))
    print(match.name, match.distance)                               # the name is None for a stranger

To run the tests without installing (they need `numpy` and `pillow`):

    make -C libs/facedetect
    export PYTHONPATH=libs/facedetect:libs/facerec:apps/faces
    for d in libs/facedetect libs/facerec apps/faces; do python3 -m unittest discover -s $d/tests; done

Training the detector (apps/training)
=====================================

The detector itself is the library in `libs/facedetect`. The programs that train and measure it also need make,
pkg-config and ImageMagick 6 (on Ubuntu, `libmagickwand-dev`).

    cd apps/training
    make -j8          # programs in build/bin
    make -j8 test     # tests, on drawn faces

To train it you need photos of faces and photos **without any face**. From LFW (`lfw.tgz`, unpacked in `dataset/lfw`)
and SUN2012 (`SUN2012pascalformat.tar.gz`, kept in `dataset/downloads`), `prepare_dataset.py` builds the training,
validation and test folders, with no person or photo in more than one of them (it needs `pillow`):

    python3 apps/training/prepare_dataset.py faces  dataset/lfw dataset/24x24/lfw_sun
    python3 apps/training/prepare_dataset.py scenes dataset/downloads/SUN2012pascalformat.tar.gz dataset/24x24/lfw_sun

`config/24x24/lfw_sun.conf` reads those folders. The other files in `config` have the folders of other
computers: change their `PROJECT_PATH`, or delete that line to use this folder.

    cd apps/training
    build/bin/trainer.out -c config/24x24/lfw_sun.conf -a 24 -b 24 -s 2 -w 4 -h 4 -m 0.5 -t 0.995 -d 0.9 -f 1e-6 \
        -n 25 -x 200 -j 5000 -v 1300 -l 5000 -k 5000 -y 5000 -z 1 -F 6

The cascade is saved after each stage in `classifiers/states`. The rates that are printed are measured on
the validation images. To use a cascade (`-O` is relative to `classifiers`, `-Z` to `dataset`):

    build/bin/detector.out -O states/NAME -Z /raw_validacao_analise/seinfeld.pgm -M 40 -R
    build/bin/evaluate.out ../../classifiers/states/NAME ../../dataset/raw_validacao_analise/labels.txt

`-M` is the smallest face in pixels, `-R` saves the image with the faces in `analysis/detector_output`, `-V` opens
it in a window. `-?` lists every option.

The cascade that the library uses is `libs/facedetect/facedetect/data/cascade_lfw_sun_24x24`.

The cascades that are in `classifiers` are from before the features were normalised. They cannot be loaded any
more and have to be trained again. `src_c` only has what is not built any
more, like the CUDA trainer (`trainer/source/*.cu`), which still computes the old features.

Recognition experiments (src_python/pca)
========================================

    pip install -r src_python/pca/requirements.txt
    cd src_python
    python3 -m unittest pca.test.test_pca
    python3 main.py       # the experiments; 2 and 3 need the AT&T faces in dataset/att_faces

datasetJobs.py
=============
    Seleção de scripts para automação de tarefas comuns na criação de conjuntos de dados
    para testes e treinamento.

    -crop [folder_scenes] [n]
        Corta n subjanelas (sem repetí-las) utilizando como base todas as imagens presentes em 
        folder_scenes
    
        folder_scenes: Caminho que contém as imagens a serem recortadas
        n: Número de recortes a ser feito

    -select [d] [n]
        Seleciona uma amostra aleatoria de arquivos um diretorio
    
        d: Diretório
        n: Número de imagens a selecionar

    -match [normal] [match]
        Retorna True se as imagens casam (no contexto dessa função, isso implica as imagens
        são semelhantes ou iguais)

        normal: Caminho da imagem que se quer encontrar um match
        match: Caminho da imagem candidata a matching

    -createTestSet [scene_source] [face_source] [face_train_number] [scene_train_number] [face_valid_number] 
                   [scene_valid_number] [crop_train_number] [crop_valid_number] [max_stages] [salvar_em] {face_test} {scene_test}

        Cria um conjunto de dados para teste e validação usando uma mesma fonte de dados. A estrutura resultante
        possui a seguinte estrutura. Caso a base de cenários seja a da SUN, como pré-processamento são retiradas
        todas as imagens que contém faces, baseando-se no algoritmo de match e usando as imagens identificadas 
        anteriormente em uma outra situação e que estão localizadas em: dataset/sun/com_faces
        
            Instancia/

                training_images/
                    faces/
                        {images}
                    non_faces/
                        group_0/
                            crop/
                                [random_number]/
                                    {cropped_images}
                            {full_images}
                        .
                        .
                        .
                        group_37

                validation_images/
                    faces/
                        {images}
                    non_faces/
                        group_0/
                            crop/
                                [random_number]/
                                    {cropped_images}
                            {full_images}

        scene_source: Caminho da fonte de dados de cenários (SUN DATABASE)
        face_source: Caminho da fonte de dados de faces (Labeled Faces in the Wild LFW)
        face_train_number: Número de elementos do conjunto de treino para faces
        scene_train_number: Número de elementos do conjunto de treino para cenários
        face_valid_number: Número de elementos do conjunto de validação para faces
        scene_valid_number: Número de elementos do conjunto de validação para cenários
        crop_train_number: Número de recortes utilizando as imagens de treinamento de cenários
        crop_valid_number: Número de recortes utilizando as imagens de validação de cenários
        salvar_em: Local em que o conjunto de dados gerado será salvo


