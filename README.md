faces-rec
=========

Face detection (Viola-Jones, in C++) and face recognition (eigenfaces, in Python 3).

Detection (src_c)
=================

Needs g++, make, pkg-config and ImageMagick 6 (on Ubuntu, `libmagickwand-dev`).

    cd src_c
    make -j8          # programs in build/bin
    make -j8 test     # tests, on drawn faces

Copy one of the files in `viola/config` and set `PROJECT_PATH` to this folder. The training images are read
from the folders it names: `faces` and `non_faces`, inside of a training and of a validation folder. The faces
must already have the size of the window (24x24 below); the non-faces are whole photos **without any face**.

    build/bin/trainer.out -c my.conf -a 24 -b 24 -s 2 -w 4 -h 4 -m 0.5 -t 0.995 -d 0.9 -f 1e-6 \
        -j 3000 -v 1000 -k 5000 -y 5000 -l 10000

The cascade is saved after each stage in `classifiers/states`. The rates that are printed are measured on
the validation images. To use a cascade (`-O` is relative to `classifiers`, `-Z` to `dataset`):

    build/bin/detector.out -O states/NAME -Z /raw_validacao_analise/seinfeld.pgm -M 40 -R
    build/bin/evaluate.out ../classifiers/states/NAME ../dataset/raw_validacao_analise/labels.txt

`-M` is the smallest face in pixels, `-R` saves the image with the faces in `analysis/detector_output`, `-V` opens
it in a window. `-?` lists every option.

The cascades that are in `classifiers` are from before the features were normalised. They cannot be loaded any
more and have to be trained again. The CUDA trainer (`trainer/source/*.cu`) still computes the old features and
is not built.

Recognition (src_python/pca)
============================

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


