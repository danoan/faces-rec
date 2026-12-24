#coding:utf-8
#From the experiments folder: python3 -m eigenfaces

from eigenfaces import experiments

def run_pca_experiments():
	experiments.Experiment1().setup().run()
	experiments.Experiment2().setup().run()
	experiments.Experiment3().setup().run()


if __name__=='__main__':
	run_pca_experiments()

