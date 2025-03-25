#include "trashbin.hpp"

int main(int argc, char **argv)
{
    TrashBin mytrashbin = TrashBin("./src/param.yml");
    mytrashbin.run();
    return 0;
}