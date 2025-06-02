#include <utility>
#include <vector>

extern char head = 0xfe;
extern char tail = 0xff;

enum Action : char
{
    ACTION_THROW = 0,
    ACTION_GRAB = 1,
    ACTION_PUSH = 2,
};

enum Type : char
{
    TYPE_RECYCLABLE = 0,
    TYPE_OTHER = 1,
    TYPE_HARMFUL = 2,
    TYPE_KITCHEN = 3,
};

struct SendDataBag
{
    Action action;
    float direction;
    Type type;
    float width;
    std::pair<float,float> start; 
    std::pair<float,float> end; 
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