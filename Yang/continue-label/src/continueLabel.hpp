#ifndef CONTINUELABEL_HPP_
#define CONTINUELABEL_HPP_
#pragma once

#define cout(x) std::cout<<x<<std::endl;

#include "processImage.hpp"

#include "json.hpp"
#include <opencv2/opencv.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <deque>
#include <iostream>
#include <math.h>

namespace label
{
    class ContinueLabel
    {
    public:
        struct Block
        {
            cv::Rect2d boundingRect;
            cv::Point2d center;
            int number = -1;
            std::string type;
            int conditionIntex;

            friend void to_json(nlohmann::json &j, const Block &b)
            {
                std::vector<std::vector<double>> rect = {{b.boundingRect.x, b.boundingRect.y}, {b.boundingRect.x + b.boundingRect.width, b.boundingRect.y + b.boundingRect.height}};
                nlohmann::json n1 = "ReplaceTo{}";
                nlohmann::json n2 = "ReplaceTonull";
                j = nlohmann::json{
                    {"label", b.type},
                    {"points", rect},
                    {"shape_type", "rectangle"},
                    {"description", ""},
                    {"group_id", n2},
                    {"flags", n1},
                    {"mask", n2}};
            };
            friend void from_json(const nlohmann::json &j, Block &b)
            {
                std::vector<std::vector<double>> rect;
                j.at("points").get_to(rect);
                j.at("label").get_to(b.type);
                j.at("group_id").get_to(b.conditionIntex);
                b.boundingRect = cv::Rect2d(cv::Point2d(rect[0][0], rect[0][1]), cv::Point2d(rect[1][0], rect[1][1]));
                b.center = cv::Point2d(b.boundingRect.x + b.boundingRect.width / 2.0, b.boundingRect.y + b.boundingRect.height / 2.0);
            };
        };
        struct LabelImage
        {
            int number;
            int condition = 0; // 0:write 1 don't write;
            cv::Mat image;
            std::deque<Block> blockLists;
            int rows;
            int cols;

            friend void to_json(nlohmann::json &j, const LabelImage &l)
            {
                nlohmann::json n1 = "ReplaceTo{}";
                nlohmann::json n2 = "ReplaceTonull";
                j = nlohmann::json{
                    {"version", "5.5.0"},
                    {"flags", n1},
                    {"shapes", l.blockLists},
                    {"imagePath", std::to_string(l.number) + ".jpg"},
                    {"imageData", n2},
                    {"imageHeight", l.rows},
                    {"imageWidth", l.cols}};
            };
            friend void from_json(const nlohmann::json &j, LabelImage &l)
            {
                std::string image;
                j.at("shapes").get_to(l.blockLists);
                j.at("imageHeight").get_to(l.rows);
                j.at("imageWidth").get_to(l.cols);
                j.at("imagePath").get_to(image);
                image.erase(image.size() - 4, image.size());
                l.number = std::stoi(image);
            };
        };
        struct ParamaterLists
        {
            int maxDequeSize = 10;
            int maxFrameNumber = 100;
            int midFrameNumber = 0;
            bool isWritingImage = false;
            bool isManulCalibrateVelocity = false;
            friend void to_json(nlohmann::json &j, const ParamaterLists &p) 
            {
                j = nlohmann::json{
                    {"stableFrameNumber", p.maxDequeSize},
                    {"getVelovityFromFrameNumber", p.maxFrameNumber},
                    {"midFrameBetweenTwoImage", p.midFrameNumber},
                    {"isWritingImage", p.isWritingImage},
                    {"isManulCalibrateVelocity", p.isManulCalibrateVelocity}};
            };
            friend void from_json(const nlohmann::json &j, ParamaterLists &p) {
                j.at("stableFrameNumber").get_to(p.maxDequeSize);
                j.at("getVelovityFromFrameNumber").get_to(p.maxFrameNumber);
                j.at("midFrameBetweenTwoImage").get_to(p.midFrameNumber);
                j.at("isWritingImage").get_to(p.isWritingImage);
                j.at("isManulCalibrateVelocity").get_to(p.isManulCalibrateVelocity);
            };
        };
        static void continueLabelJson(const std::string &folderName, const std::string videoName, const ContinueLabel::ParamaterLists &paramater);
        static void continueLabelJson(const std::string &folderName, const ContinueLabel::ParamaterLists &paramater);

        static void videoToFrames(const std::string &folderName, const std::string videoName, const ContinueLabel::ParamaterLists &paramater);

        static bool readParamaterLists(ParamaterLists & p);
        static void writingParamaterLists(const ContinueLabel::ParamaterLists &paramater);

    private:
        static void movingRect(cv::Rect2d &rect, const cv::Point2d &velocity);
        static int checkLabelImageLegal(ContinueLabel::LabelImage &potentialLabelImage);

        static bool readLabelJson(LabelImage &l, const std::string &jsonName);
        static void writeLabelJson(const LabelImage &l, bool isWritingImage);

        static cv::Point2d velocityOFConveyor(cv::VideoCapture &inputVedio, const ContinueLabel::ParamaterLists &paramater);
        static cv::Point2d velocityOFConveyor(const ContinueLabel::ParamaterLists & paramater);
        

        static void showLabelImage(const LabelImage &l);

    };

}; // namespace label
#endif