#include "serial.hpp"
#include <dirent.h> // 目录操作
#include <assert.h>

std::vector<std::string> Serial::autoSearch()
{
    std::vector<std::string> ret;
    DIR *dir = opendir("/dev/");
    if (!dir)
        SERIAL_ERROR("打开目录失败！");
    dirent *ent;
    while ((ent = readdir(dir)))
    {
        if (!strncmp(ent->d_name, "ttyUSB", 6))
        {
            ret.push_back("/dev/" + std::string(ent->d_name));
        }
        if (!strncmp(ent->d_name, "ttyACM", 6))
        {
            ret.push_back("/dev/" + std::string(ent->d_name));
        }
        if (!strncmp(ent->d_name, "ttyCH341USB", 11))
        {
            ret.push_back("/dev/" + std::string(ent->d_name));
        }
        if (!strncmp(ent->d_name, "ttyCH340USB", 11))
        {
            ret.push_back("/dev/" + std::string(ent->d_name));
        }
    }
    assert(!ret.empty() && "找不到串口！");
    return ret;
}