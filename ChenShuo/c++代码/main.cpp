#include "trashbin.hpp"

int main(int argc,char ** argv){
    TrashBin mytrashbin("/home/shuo/Desktop/test/trash_classification/资料/垃圾分类.mp4","/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/ref/test.engine","/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/ref/labels.txt",B115200);
    mytrashbin.run();
}
