#include "src/continueLabel.hpp"

int main()
{
    std::string foldername, videoname;
    char set = 'y';
    label::ContinueLabel::ParamaterLists p;
    int isSet = 0;
    std::cout << "please choose the mode: set 0; don't 1" << std::endl;
    std::cin >> isSet;
    if (!isSet)
    {
        std::cout << "请输入稳定帧数（在标定物块前物块稳定需要的帧数）" << std::endl;
        std::cin >> p.maxDequeSize;

        std::cout << "please text the midFramenumber between two image (type 0)" << std::endl;
        std::cin >> p.midFrameNumber;

        std::cout << "is vedio frame rate enough[y/n]" << std::endl;
        std::cin >> set;
        switch (set)
        {
        case 'y':
        {
            std::cout << "输入自动测定速度的运行总帧数" << std::endl;
            std::cin >> p.maxFrameNumber;
            p.isManulCalibrateVelocity = false;
        }
        case 'n':
        {
            p.isManulCalibrateVelocity = true;
        }
        }

        label::ContinueLabel::writingParamaterLists(p);
    }

    label::ContinueLabel::readParamaterLists(p);

    int mode = -1;
    std::cout << "please choose the mode: video to image type 0; continue label type 1" << std::endl;
    std::cin >> mode;

    switch (mode)
    {
    case 1:
    {
        int modeOfWork = 0;
        std::cout << "please type foldername" << std::endl;
        std::cin >> foldername;
        std::cout << "switch mode 1(have a moving video)/2(don't have)" << std::endl;
        std::cin >> modeOfWork;
        if (modeOfWork == 1)
        {
            std::cout << "please type videoname" << std::endl;
            std::cin >> videoname;
            label::ContinueLabel::continueLabelJson(foldername, videoname, p);
        }
        else
        {
            label::ContinueLabel::continueLabelJson(foldername, p);
        }
        break;
    }
    case 0:
    {
        std::cout << "please type videoname" << std::endl;
        std::cin >> videoname;
        std::cout << "please type foldername" << std::endl;
        std::cin >> foldername;

        label::ContinueLabel::videoToFrames(foldername, videoname, p);
        break;
    }

    default:
        break;
    }

    return 0;
}