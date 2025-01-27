#include "classifier.hpp"

int main(int argc, char **argv)
{
    /* ----------------------测试模型转换---------------------- */
    // 等价于
    // /usr/src/tensorrt/bin/trtexec --onnx=/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/classifier/test/test.onnx --saveEngine=/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/classifier/test/test.engine
    //! 不知道抽什么风，只能用绝对路径
    // Classifier::buildEngineFromOnnx("/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/classifier/test/test.onnx", "/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/classifier/test/test.engine");

    /* ----------------------测试模型运行---------------------- */
    /*
    [TENSORRT]Input 0: images
    [TENSORRT]Output 0: output0
    */

    cv::Mat test_img = cv::imread("/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/classifier/test/test.png");
    Classifier myclassifier = Classifier(test_img.cols,test_img.rows,"/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/classifier/test/test.engine",
    "/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/classifier/test/labels.txt");
    myclassifier.init("images","output0");
    std::vector< Classifier::Result>  results =  myclassifier.getResult(test_img,0.3,0.7);
    myclassifier.drawResults(results,test_img);
}