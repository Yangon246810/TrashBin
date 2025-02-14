#include "src/continueLabel.hpp"

int main()
{
    std::string foldername, videoname;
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
        std::cin >> foldername;
        if (modeOfWork == 1)
        {
            std::cout << "please type videoname" << std::endl;
            std::cin >> videoname;
            label::ContinueLabel::continueLabelJson(foldername, videoname);
        }
        else
        {
            label::ContinueLabel::continueLabelJson(foldername);
        }
        break;
    }
    case 0:
    {
        std::cout << "please type videoname" << std::endl;
        std::cin >> videoname;
        std::cout << "please type foldername" << std::endl;
        std::cin >> foldername;
        std::cout << "please text the midFramenumber between two image" << std::endl;
        int midFramesNumber = 0;
        std::cin >> midFramesNumber;
        label::ContinueLabel::videoToFrames(foldername, videoname, midFramesNumber);
        break;
    }

    default:
        break;
    }

    return 0;
}