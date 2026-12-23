#include "../headers/directory.h"

#include <algorithm>
#include <sys/stat.h>

bool isFile(std::string path){
    struct stat st;
    return stat(path.c_str(),&st)!=0 || !S_ISDIR(st.st_mode);
}

void makeParentDirs(std::string file_path){
    for(size_t i=file_path.find('/',1);i!=std::string::npos;i=file_path.find('/',i+1)){
        mkdir(file_path.substr(0,i).c_str(),0775);
    }
}

int getAllDirectories(std::string path, std::vector<std::string>& dirs){
    DIR* dir;
    struct dirent *ent;    

    if( (dir = opendir(path.c_str()) ) != NULL){        
        while( (ent=readdir(dir))!=NULL ){
            if( strcmp(ent->d_name,".")==0 || strcmp(ent->d_name,"..")==0 ) continue;


            if( !isFile(path + "/" + ent->d_name) ){
                dirs.push_back( (path + "/" + ent->d_name) );
            }

        }
        closedir(dir);
    }else{
        printf("Directory could not be opened: %s\n",path.c_str());
        return -1;
    }
    std::sort(dirs.begin(),dirs.end());     //readdir gives no particular order
    return 1;
}

int getFiles(std::string path, int n, std::vector<std::string>& files){
     DIR* dir;
    struct dirent *ent;    

    // printf("%s\n",path.c_str());
    if( (dir = opendir(path.c_str()) ) != NULL){        
        while( (ent=readdir(dir))!=NULL ){
            if( strcmp(ent->d_name,".")==0 || strcmp(ent->d_name,"..")==0 ) continue;

            if(n!=-1){
                // printf("BREAK! %d\n",files.size());
                if(n<=files.size()) break;
            }

            // printf("%s\n",(path + "/" + ent->d_name).c_str());
            if( isFile(path + "/" + ent->d_name) ){
                files.push_back( (path + "/" + ent->d_name) );
            }else{
                getFiles( (path + "/" + ent->d_name), n, files);
            }

        }
        closedir(dir);
    }else{
        printf("Directory could not be opened: %s\n",path.c_str());
        return -1;
    }
    return 1;
}

int getAllFiles(std::string path, std::vector<std::string>& files){
    int r = getFiles(path,-1,files);
    std::sort(files.begin(),files.end());
    return r;
}
