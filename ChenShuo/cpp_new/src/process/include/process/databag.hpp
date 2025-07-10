#include <utility>
#include <vector>

#define HEAD 0xfe
#define TAIL 0xff

enum Action : char
{
    ACTION_THROW = 0,
    ACTION_GRAB = 1,
    ACTION_PUSH = 2,
    ACTION_ROTATE = 3,
};

enum Type : char
{
    TYPE_RECYCLABLE = 0,
    TYPE_OTHER = 1,
    TYPE_HARMFUL = 2,
    TYPE_KITCHEN = 3,
    TYPE_UNKNOWN = 4,
};

struct SendDataBag
{
    Action action;
    float depth;
    float direction;
    Type type;
    float width;
    float start[2];
    float end[2];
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