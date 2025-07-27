#include "classifier.hpp"

int main(int argc, char **argv)
{
    /* ----------------------测试模型转换---------------------- */
    // 等价于
    // /usr/src/tensorrt/bin/trtexec --onnx=classifier/test/test.onnx --saveEngine=classifier/test/test.engine
    Classifier::buildEngineFromOnnx("/home/nano/Desktop/trash-classification/ChenShuo/cpp_old/ref/model.onnx", 
    "/home/nano/Desktop/trash-classification/ChenShuo/cpp_old/ref/model.engine");

    /* ----------------------测试模型运行---------------------- */
    /*
    [TENSORRT]Input 0: images
    [TENSORRT]Output 0: output0
    */
    // //! 用绝对路径！！！
    // cv::Mat test_img = cv::imread("/home/shuo/Desktop/trashbin/trash_classification/temp/img.png");
    // Classifier myclassifier = Classifier("images","output0",test_img.cols,test_img.rows,"/home/shuo/Desktop/trashbin/trash_classification/temp/best.engine",
    // "/home/shuo/Desktop/trashbin/trash_classification/temp/labels.txt");su
    // std::vector< Classifier::Result> results =  myclassifier.getResult(test_img,0.5,0.1);
    // myclassifier.drawResults(results,test_img);
}