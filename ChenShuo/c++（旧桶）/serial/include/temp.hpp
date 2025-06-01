

#include <utility>
#include <vector>

enum Action : char
{
    ACTION_THROW = 0,
    ACTION_GRAB = 1,
    ACTION_PUSH = 2,
    ACTION_DISORAGNIZE = 3,
};

enum Type : char
{
    TYPE_NONE = 0,
    TYPE_RECYCLABLE = 1,
    TYPE_OTHER = 2,
    TYPE_HARMFUL = 3,
    TYPE_KITCHEN = 4,
};

struct SendDataBag
{
    char head;
    Action action;
    std::pair<float,float> direction;
    Type type;
    float width;
    std::vector<std::pair<float,float>> points;
} __attribute__((packed));

enum Feedback : char
{
    FEEDBACK_RUN = 0,
    FEEDBACK_FINISH = 1,
    FEEDBACK_FULLYLOADED = 2,
    FEEDBACK_UNLOADED = 3,
    FEEDBACK_STOP = 4,
};

struct ReceiveDataBag
{
    Feedback feedback;
} __attribute__((packed));