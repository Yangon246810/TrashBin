#include "classifier.hpp"

int main(int argc, char **argv)
{
    /* ----------------------测试模型转换---------------------- */
    // 等价于
    // /usr/src/tensorrt/bin/trtexec --onnx=classifier/test/test.onnx --saveEngine=classifier/test/test.engine
    //! 不知道抽什么风，只能用绝对路径
    Classifier::buildEngineFromOnnx("/home/jetson/Desktop/trash-classification/vision/trash-classification/ChenShuo/c++/ref/model.onnx", 
    "/home/jetson/Desktop/trash-classification/vision/trash-classification/ChenShuo/c++/ref/model.engine");

    /* ----------------------测试模型运行---------------------- */
    /*
    [TENSORRT]Input 0: images
    [TENSORRT]Output 0: output0
    */
    // //! 用绝对路径！！！
    // cv::Mat test_img = cv::imread("classifier/test/test.png");
    // Classifier myclassifier = Classifier("images","output0",test_img.cols,test_img.rows,"classifier/test/test.engine",
    // "classifier/test/labels.txt");
    // std::vector< Classifier::Result>  results =  myclassifier.getResult(test_img,0.3,0.7);
    // myclassifier.drawResults(results,test_img);
}