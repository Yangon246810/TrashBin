#include "trashbin.hpp"

TrashBin::FrameList::FrameList() : head(nullptr), tail(nullptr) {
                                   };

TrashBin::FrameList::~FrameList()
{
    Frame *processed_frame = head;
    Frame *next_processed_frame;
    while (!processed_frame)
    {
        next_processed_frame = processed_frame->nextFrame;
        delete processed_frame;
        processed_frame = next_processed_frame;
    }
    head = nullptr;
    tail = nullptr;
}

void TrashBin::FrameList::append(Frame *NewFrame)
{
    assert(NewFrame->lastFrame == nullptr && "前节点不为空");
    assert(NewFrame->nextFrame == nullptr && "后节点不为空");
    if (!head && !tail)
    {
        head = NewFrame;
        tail = NewFrame;
    }
    else
    {
        tail->nextFrame = NewFrame;
        NewFrame->lastFrame = tail;
        tail = NewFrame;
    }
}

TrashBin::Frame * TrashBin::FrameList::pop()
{
    assert(head->lastFrame == nullptr && "头节点有前节点");
    if (!head)
        return nullptr;
    Frame *temp_head = head;
    head = head->nextFrame;
    head->lastFrame = nullptr;
    temp_head->nextFrame = nullptr;
    return temp_head;
}