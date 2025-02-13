#include "trashbin.hpp"

TrashBin::TrashList::TrashList() : head(nullptr), tail(nullptr) {
                                   };

TrashBin::TrashList::~TrashList()
{
    Trash *processed_trash = head;
    while (processed_trash)
    {
        Trash *next_processed_trash = processed_trash->nextTrash;
        delete processed_trash;
        processed_trash = next_processed_trash;
    }
    head = nullptr;
    tail = nullptr;
}

void TrashBin::TrashList::show()
{
    cv::Mat mat(1080, 1080, CV_8UC1, cv::Scalar(255));
    cv::putText(mat, "c\tidx\tsendIdx\tvanishNum\tisVanish\tisUpdate\tcanSend\tisSend\tisFinish\t", cv::Point(20, 20), 1, 1, cv::Scalar(255, 255, 255));
    auto processing_trash = this->getHead();
    while (processing_trash)
    {
        std::ostringstream show_text;
        show_text << processing_trash->c << '\t' << processing_trash->sendIdx << '\t' << processing_trash->vanishNum << '\t' << processing_trash->isVanish << '\t' << processing_trash->isUpdate << '\t' << processing_trash->canSend << '\t' << processing_trash->isSend << '\t' << processing_trash->isFinish;
        cv::putText(mat, show_text.str(), cv::Point(20, 20), 1, 1, cv::Scalar(255, 255, 255));
        processing_trash = processing_trash->nextTrash;
    }
    cv::imshow("trash_list", mat);
    while (!cv::waitKey('q'))
        ;
}

void TrashBin::TrashList::append(Trash *NewTrash)
{
    assert(NewTrash->lastTrash == nullptr && "前节点不为空");
    assert(NewTrash->nextTrash == nullptr && "后节点不为空");
    if (!head && !tail)
    {
        head = NewTrash;
        tail = NewTrash;
    }
    else
    {
        tail->nextTrash = NewTrash;
        NewTrash->lastTrash = tail;
        tail = NewTrash;
    }
}

TrashBin::Trash *TrashBin::TrashList::pop()
{
    assert(head->lastTrash == nullptr && "头节点有前节点");
    if (!head)
        return nullptr;
    Trash *temp_head = head;
    head = head->nextTrash;
    head->lastTrash = nullptr;
    temp_head->nextTrash = nullptr;
    return temp_head;
}