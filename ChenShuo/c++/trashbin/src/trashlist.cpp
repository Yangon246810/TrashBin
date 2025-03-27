#include "trashbin.hpp"
#include <iomanip>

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
    cv::Mat mat(540, 1080, CV_8UC1, cv::Scalar(255));
    std::ostringstream title;
    title << std::setw(4) << std::left << "c"
          << std::setw(11) << std::left << "resultSize"
          << std::setw(11) << std::left << "validSize"
          << std::setw(4) << std::left << "idx"
          << std::setw(8) << std::left << "sendIdx"
          << std::setw(8) << std::left << "isVanish"
          << std::setw(8) << std::left << "isLost"
          << std::setw(8) << std::left << "lostNum"
          << std::setw(8) << std::left << "isUpdate"
          << std::setw(8) << std::left << "canSend"
          << std::setw(8) << std::left << "isSend"
          << std::setw(8) << std::left << "isFinish"
          << std::setw(8) << std::left << "sentFinish";
    cv::putText(mat, title.str(), cv::Point(20, 20), 2, 0.6, cv::Scalar(0, 0, 0));
    auto processing_trash = this->getTail();
    auto start_line = 40;
    while (processing_trash)
    {
        std::ostringstream show_text;
        show_text << std::setw(4) << std::left << processing_trash->c
                  << std::setw(11) << std::left << processing_trash->result.size()
                  << std::setw(11) << std::left << processing_trash->validResultSize
                  << std::setw(4) << std::left << processing_trash->idx
                  << std::setw(8) << std::left << processing_trash->sendIdx
                  << std::setw(8) << std::left << processing_trash->isVanish
                  << std::setw(8) << std::left << processing_trash->isLost
                  << std::setw(8) << std::left << processing_trash->lostNum
                  << std::setw(8) << std::left << processing_trash->isUpdate
                  << std::setw(8) << std::left << processing_trash->canSend
                  << std::setw(8) << std::left << processing_trash->isSend
                  << std::setw(8) << std::left << processing_trash->isFinish
                  << std::setw(8) << std::left << processing_trash->sentFinish;
        cv::putText(mat, show_text.str(), cv::Point(20, start_line), 2, 0.6, cv::Scalar(0, 0, 0));
        start_line += 25;
        processing_trash = processing_trash->lastTrash;
        if (start_line > 1080)
            break;
    }
    cv::imshow("trash_list", mat);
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

void TrashBin::TrashList::pop()
{
    assert(head->lastTrash == nullptr && "头节点有前节点");
    if (!head)
        return;
    Trash *temp_head = head;
    head = head->nextTrash;
    head->lastTrash = nullptr;
    temp_head->nextTrash = nullptr;
    delete temp_head;
}