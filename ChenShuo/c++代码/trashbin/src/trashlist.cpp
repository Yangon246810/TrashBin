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