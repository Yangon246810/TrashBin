import os
import json
import cv2
import random
import shutil
import time
from multiprocessing import Pool

# 最大标签数用于错误标签过滤，如果有20个，0-19，就填20
label_num = 19

def imager(input_file_path, output_files_path):
    if not os.path.exists(input_file_path):
        raise FileNotFoundError("输入文件夹不存在")
    if not os.path.isdir(input_file_path):
        raise NotADirectoryError("该输入路径不是文件夹")
    if not os.path.exists(output_files_path):
        os.makedirs(output_files_path)

    for input_path in os.listdir(input_file_path):
        try:
            video = cv2.VideoCapture(os.path.join(input_file_path, input_path))
        except:
            continue
        else:
            if video.isOpened():
                output_file_path = os.path.join(
                    output_files_path, input_path.split(".")[0]
                )
                if not os.path.exists(output_file_path):
                    os.makedirs(output_file_path)
                i = 0
                while True:
                    ret, img = video.read()
                    if ret == 0:
                        break
                    cv2.imwrite(os.path.join(output_file_path, str(i) + ".jpg"), img)
                    i += 1
            else:
                continue


def transformer(input_path, output_path):
    """
    @brief 将json文件转换成txt文件
    @param input_path: 输入的json文件
    @param output_path: 输出的txt文件
    """
    suffix = os.path.basename(input_path).split(".")[1]
    if suffix != "json":
        return
    with open(input_path, "r") as file:
        data = json.load(file)
    with open(output_path, "w") as file:
        try:
            first = True
            for shape in data["shapes"]:
                if not first:
                    file.write("\n")
                else:
                    first = False
                idx = shape["label"]
                if idx == "None":
                    continue
                corner_points = shape["points"]
                left_top = corner_points[0]
                right_bottom = corner_points[1]
                center_x = round((left_top[0] + right_bottom[0]) / 2.0, 6)
                center_y = round((left_top[1] + right_bottom[1]) / 2.0, 6)
                w = round(abs(left_top[0] - right_bottom[0]), 6)
                h = round(abs(left_top[1] - right_bottom[1]), 6)
                input_text = f"{idx} {center_x} {center_y} {w} {h}"
                file.write(input_text)
        except:
            print(
                "转换过程出错！大概率是数据格式不对——检查一下输入的是不是正确格式，只有多个矩形和对应多个标签！"
            )


def transformer_of_batch_processing(inputs_path, outputs_path):
    """
    @brief 将文件夹里的json文件批量转换成txt文件
    @param inputs_path: 输入的json文件文件夹
    @param outputs_path: 输出的txt文件夹
    """
    if not os.path.exists(inputs_path):
        raise FileNotFoundError("文件夹不存在")
    if not os.path.isdir(inputs_path):
        raise NotADirectoryError("该路径不是文件夹")
    if not os.path.exists(outputs_path):
        os.makedirs(outputs_path)
    for input_path in os.listdir(inputs_path):
        transformer(
            os.path.join(inputs_path, input_path),
            os.path.join(outputs_path, os.path.splitext(input_path)[0] + ".txt"),
        )


def deleter(img_path, label_path):
    """
    @brief 根据标签删掉没有目标的作废图片
    @param input_path: 输入的图片文件夹
    @param output_path: 输出的标签文件夹，可json可txt
    """
    if not os.path.exists(img_path):
        raise FileNotFoundError("图片文件夹不存在")
    if not os.path.exists(label_path):
        raise FileNotFoundError("标签文件夹不存在")
    if not os.path.isdir(img_path):
        raise NotADirectoryError("该图片文件夹路径不是文件夹")
    if not os.path.isdir(label_path):
        raise NotADirectoryError("该标签文件夹路径不是文件夹")
    imgs = sorted(os.listdir(img_path))
    labels_without_suffix = [
        os.path.splitext(label)[0] for label in sorted(os.listdir(label_path))
    ]
    for img in imgs:
        if os.path.splitext(img)[0] in labels_without_suffix:
            labels_without_suffix.remove(os.path.splitext(img)[0])
        else:
            os.remove(os.path.join(img_path, img))
    assert len(os.listdir(img_path)) == len(os.listdir(label_path))


def finder(input_file, output_file, idx, isShow=True, limit=100):
    """
    @brief 传统视觉自动阈值二值化提取白色背景下的数据集
    @param input_path: 输入的图片文件
    @param output_path: 输出的标签文件，txt
    @param idx: 目标的标签
    @param isShow: 默认True，即人工审核模式，每次回弹出一张图片带目标框，如果符合，按n即可，如果不符合，按q，会弹出搜索到的边缘，一秒后消失，
    若False，自动标注模式，根据已经处理的数据分布的大小来判断下一张图片检测出的目标框是否合理，若过小，直接判空
    @return
    @note 目前还无法实现图片里多目标的功能，且对透明和白色的物体并不友好
    """
    # with cv2.imread(input_file) as img:
    img = cv2.imread(input_file)
    gray_img = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)

    # th,bin_img= cv2.threshold(gray_img,0,255,cv2.THRESH_BINARY + cv2.THRESH_OTSU)
    bin_img = cv2.adaptiveThreshold(
        gray_img, 255, cv2.ADAPTIVE_THRESH_GAUSSIAN_C, cv2.THRESH_BINARY, 35, 3
    )

    bin_img = cv2.morphologyEx(bin_img, cv2.MORPH_OPEN, (19, 19))
    bin_img = cv2.morphologyEx(bin_img, cv2.MORPH_CLOSE, (19, 19))
    # coutours,hierarchy = cv2.findContours(bin_img,cv2.RETR_EXTERNAL,cv2.CHAIN_APPROX_SIMPLE)
    coutours, hierarchy = cv2.findContours(
        bin_img, cv2.RETR_LIST, cv2.CHAIN_APPROX_NONE
    )

    # bin_img = cv2.cvtColor(bin_img, cv2.COLOR_GRAY2BGR)
    # cv2.imshow('vertifier', cv2.drawContours(bin_img,coutours,-1,(0,255,255),3))
    # while (cv2.waitKey(1) != ord('n')):
    #     pass

    coutour = sorted(coutours, key=lambda x: cv2.contourArea(x), reverse=True)[1]
    area = cv2.contourArea(coutour)
    x, y, w, h = cv2.boundingRect(coutour)
    output_text = f"{str(idx)} {x+w/2} {y+h/2} {w} {h}"
    if isShow:
        cv2.rectangle(img, (int(x), int(y)), (int(x + w), int(y + h)), (0, 0, 255))
        cv2.putText(img, str(idx), (x, y), cv2.FONT_ITALIC, 1, (0, 0, 255))
        cv2.imshow("vertifier", img)
        while True:
            ret = cv2.waitKey(1)
            if ret == ord("n"):
                with open(output_file, "w") as file:
                    file.write(output_text)
                cv2.destroyAllWindows()
                break
            if ret == ord("q"):
                bin_img = cv2.cvtColor(bin_img, cv2.COLOR_GRAY2BGR)
                cv2.imshow(
                    "error", cv2.drawContours(bin_img, coutours, -1, (0, 255, 255), 1)
                )
                cv2.waitKey(1000)
                cv2.destroyAllWindows()
                with open((os.path.dirname(output_file) + "/extra.txt"), "a") as file:
                    file.write(os.path.basename(input_file) + "\n")
                break
    else:
        if area >= limit * 0.25:
            with open(output_file, "w") as file:
                file.write(output_text)
        else:
            with open((os.path.dirname(output_file) + "/extra.txt"), "a") as file:
                file.write(os.path.basename(input_file) + "\n")
    del img
    return area


def finder_of_batch_processing(input_path, output_path, idx, isShow=True):
    """
    @brief 批量处理，传统视觉自动阈值二值化提取白色背景下的数据集
    @param input_path: 输入的图片文件夹
    @param output_path: 输出的标签文件夹，没有将自动创建
    @param idx: 目标的标签
    @param isShow: 默认True，即人工审核模式，每次回弹出一张图片带目标框，如果符合，按n即可，如果不符合，按q，会弹出搜索到的边缘，一秒后消失，
    若False，自动标注模式，根据已经处理的数据分布的大小来判断下一张图片检测出的目标框是否合理，若过小，直接判空
    @note 目前还无法实现图片里多目标的功能，且对透明和白色的物体并不友好
    """
    if not os.path.exists(input_path):
        raise FileNotFoundError("文件夹不存在")
    if not os.path.isdir(input_path):
        raise NotADirectoryError("该路径不是文件夹")
    if not os.path.exists(output_path) or not os.path.isdir(output_path):
        os.makedirs(output_path)
    limit = 100
    for file in os.listdir(input_path):
        input_file = os.path.join(input_path, file)
        output_file = os.path.join(output_path, os.path.splitext(file)[0] + ".txt")
        area = finder(input_file, output_file, idx, isShow=isShow, limit=limit)
        limit = 0.8 * limit + (1 - 0.8) * area


def verifier(img_path, label_path):
    """
    @brief 检测标的数据集是否正确
    @param input_path: 图片文件
    @param output_path: 标签txt文件
    @note 按n下一帧，按q标记该图片（在当前文件夹下生成一个extra.txt并记录其中），注意会重复记录
    """
    img = cv2.imread(img_path)
    with open(label_path, "r") as file:
        items = file.readlines()
    for item in items:
        if item[-2] == "/" and item[-1] == "n":
            item = item.rstrip("/n")
        item = item.split(" ")
        assert len(item) == 5, "数据格式错误!"
        idx, x, y, w, h = item
        x = float(x)
        y = float(y)
        w = float(w)
        h = float(h)
        cv2.rectangle(
            img,
            (int(x - w / 2), int(y - h / 2)),
            (int(x + w / 2), int(y + h / 2)),
            (0, 0, 255),
        )
        cv2.putText(img, str(idx), (int(x), int(y)), cv2.FONT_ITALIC, 1, (0, 0, 255))
    cv2.imshow("vertifier", img)
    while True:
        ret = cv2.waitKey(1)
        if ret == ord("n"):
            cv2.destroyAllWindows()
            break
        if ret == ord("q"):
            with open((os.path.dirname(label_path) + "/extra.txt"), "a") as file:
                file.write(os.path.basename(img_path) + "\n")
            cv2.destroyAllWindows()
            break


def verifier_of_batch_processing(imgs_path, labels_path):
    """
    @brief 检测标的数据集是否正确
    @param imgs_path: 图片文件夹
    @param labels_path: 标签txt文件夹
    @note 按n下一帧，按q标记该图片（在当前文件夹下生成一个extra.txt并记录其中），注意会重复记录
    """
    if not os.path.exists(imgs_path):
        raise FileNotFoundError("图像文件夹不存在")
    if not os.path.isdir(imgs_path):
        raise NotADirectoryError("该图像文件夹路径不是文件夹")
    if not os.path.exists(labels_path):
        raise FileNotFoundError("标签文件夹不存在")
    if not os.path.isdir(labels_path):
        raise NotADirectoryError("该标签文件夹路径不是文件夹")
    for img in os.listdir(imgs_path):
        img_path = os.path.join(imgs_path, img)
        assert os.path.splitext(img)[0] in [
            os.path.splitext(label)[0] for label in os.listdir(labels_path)
        ], "没有找到对应标签！"
        label_path = os.path.join(labels_path, os.path.splitext(img)[0] + ".txt")
        print(os.path.splitext(img)[0])
        verifier(img_path, label_path)


def sorter(output_path, *input_paths):
    """
    @brief 整合零散数据集，并接受后续增加的数据集
    @param output_path: 输出数据集文件夹，路径不存在会自动构建，而且会自动生成底下的imgs和labels
    @param input_paths: 输入数据集文件夹，接受多个参数
    @note 接收增加一整个数据集但不接受一个已经处理了一半的数据集，必须叫img和txt
    """
    if not os.path.exists(output_path):
        os.makedirs(output_path)
    output_imgs = os.path.join(output_path, "images")
    output_labels = os.path.join(output_path, "labels")
    if not "images" in os.listdir(output_path):
        os.makedirs(os.path.join(output_path, "images"))
    if not "labels" in os.listdir(output_path):
        os.makedirs(os.path.join(output_path, "labels"))
    assert len(os.listdir(output_imgs)) == len(
        os.listdir(output_labels)
    ), "输出文件夹已有的图片和标签数不一致！"
    last_sum = len(os.listdir(output_imgs))
    i = 0
    for input_path in input_paths:
        assert "img" in os.listdir(
            input_path
        ), f"{os.path.basename(input_path)}里没有图片文件夹"
        assert "txt" in os.listdir(
            input_path
        ), f"{os.path.basename(input_path)}里没有标签文件夹"
        label_path = os.path.join(input_path, "txt")
        img_path = os.path.join(input_path, "img")
        for input in os.listdir(label_path):
            prefix = os.path.splitext(input)[0]
            assert prefix in [
                os.path.splitext(img)[0] for img in os.listdir(img_path)
            ], f"标签{prefix}找不到对应图片"
            new_name_prefix = str(last_sum + i)
            pre_label_path = os.path.join(label_path, input)
            pre_img_path = os.path.join(img_path, prefix + ".jpg")
            new_label_path = os.path.join(output_labels, new_name_prefix + ".txt")
            new_img_path = os.path.join(output_imgs, new_name_prefix + ".jpg")
            os.rename(pre_label_path, new_label_path)
            os.rename(pre_img_path, new_img_path)
            i += 1


def shuffler(imgs_path, labels_path):
    """
    @brief 将一套imgs和labels打乱
    @param imgs_path: 图片文件夹
    @param labels_path: txt文件夹
    @note 输入的两个文件里只能有形如1.jpg或0.txt的形式的文件才会生效，记得里面的文件要先一一对应！不对应会导致断言失败，会报错
    """
    if not os.path.exists(imgs_path):
        raise FileNotFoundError("文件夹不存在")
    if not os.path.exists(labels_path):
        raise FileNotFoundError("文件夹不存在")
    sum = len(os.listdir(labels_path))
    assert sum == len(os.listdir(imgs_path)), "两个文件夹文件数不匹配！"
    shuffle_id = [i for i in range(len(os.listdir(imgs_path)))]
    random.shuffle(shuffle_id)
    sorted_imgs = sorted(os.listdir(imgs_path))
    sorted_labels = sorted(os.listdir(labels_path))
    for i in range(sum):
        pre_img = sorted_imgs[i]
        pre_label = sorted_labels[i]
        assert (
            os.path.splitext(pre_img)[0] == os.path.splitext(pre_label)[0]
        ), "两个文件夹里的文件不匹配！"
        os.rename(
            os.path.join(imgs_path, pre_img),
            os.path.join(imgs_path, "img" + str(shuffle_id[i]) + ".jpg"),
        )
        os.rename(
            os.path.join(labels_path, pre_label),
            os.path.join(labels_path, "img" + str(shuffle_id[i]) + ".txt"),
        )


def center_to_point_rect(x, y, w, h):
    return [x - w / 2.0, y - h / 2.0], [x + w / 2.0, y + h / 2.0]


def point_to_center_rect(point1, point2):
    return (
        (point1[0] + point2[0]) / 2.0,
        (point1[1] + point2[1]) / 2.0,
        abs(point1[0] - point2[0]),
        abs(point1[1] - point2[1]),
    )


def fixer(img_path, label_path, format="json"):
    """
    @brief 修改标错的数据集
    @param img_path: 输入的图片
    @param label_path: 输入的txt标签
    @note 我愿称之为擦屁股器，一些参数没有导出接口，理由是：太难写接口了，也没必要
    我希望这种事情不要再发生了qwq
    """
    src = cv2.imread(img_path)
    h = src.shape[0]
    w = src.shape[1]
    new_start_x = int(0.25 * w)
    new_end_x = w
    new_start_y = 0
    new_end_y = h
    dst = src[new_start_y:new_end_y, new_start_x:new_end_x]

    # cv2.imshow("fixer",dst)
    # cv2.waitKey(1000)
    # cv2.destroyAllWindows()
    cv2.imwrite(img_path, dst)
    if format == "txt":
        with open(label_path, "r") as label:
            objects = label.readlines()
        first = True
        with open(label_path, "w") as label:
            for object in objects:
                if not first:
                    label.write("\n")
                else:
                    first = False
                object = object.rstrip("\n")
                idx, x, y, w, h = list(map(float, object.split(" ")))
                x -= new_start_x
                y -= new_start_y
                point1, point2 = center_to_point_rect(x, y, w, h)
                point1[0] = point1[0] if point1[0] >= 0 else 0
                point1[1] = point1[1] if point1[1] >= 0 else 0
                x, y, w, h = point_to_center_rect(point1, point2)
                label.write(f"{int(idx)} {x} {y} {w} {h}")
    else:
        with open(label_path, "r") as file:
            data = json.load(file)
        for i in range(len(data["shapes"])):
            corner_points = data["shapes"][i]["points"]
            left_top = corner_points[0]
            right_bottom = corner_points[1]
            left_top[0] = max(left_top[0] - new_start_x, 0)
            left_top[1] = max(left_top[1] - new_start_y, 0)
            right_bottom[0] = max(right_bottom[0] - new_start_x, 0)
            right_bottom[1] = max(right_bottom[1] - new_start_y, 0)
            new_corner_points = [left_top, right_bottom]
            data["shapes"][i]["points"] = new_corner_points
        with open(label_path, "w", encoding="utf-8") as file:
            json.dump(data, file, indent=4, ensure_ascii=False)


def fixer_of_batch_processing(imgs_path, labels_path, format="json"):
    """
    @brief 批量修改标错的数据集
    @param imgs_path: 输入的图片文件夹
    @param labels_path: 输入的txt文件夹
    @note 我愿称之为擦屁股器，一些参数没有导出接口，理由是：太难写接口了，也没必要
    我希望这种事情不要再发生了qwq
    """
    for img in os.listdir(imgs_path):
        prefix = os.path.splitext(img)[0]
        if format == "txt":
            assert prefix + ".txt" in os.listdir(
                labels_path
            ), f"找不到图片{prefix}对应的txt文件"
            fixer(
                os.path.join(imgs_path, img),
                os.path.join(labels_path, prefix + ".txt"),
                format,
            )
        if format == "json":
            assert prefix + ".json" in os.listdir(
                labels_path
            ), f"找不到图片{prefix}对应的json文件"
            fixer(
                os.path.join(imgs_path, img),
                os.path.join(labels_path, prefix + ".json"),
                format,
            )


def yolo_formater(img_path, label_path, new_label_path):
    """
    @brief 将数据转成yolo模式
    @param img_path: 输入的图片文件
    @param label_path: 输入的txt文件
    @param new_label_path: 输出的新txt文件
    """
    img = cv2.imread(img_path)
    h = img.shape[0]
    w = img.shape[1]
    with open(label_path, "r") as file:
        objects = file.readlines()
    first = True
    with open(new_label_path, "w") as label:
        for object in objects:
            if not first:
                label.write("\n")
            else:
                first = False
            temp_line = object.rstrip("\n")
            temp_line = temp_line.split(" ")
            idx = temp_line[0]
            yolo_x = float(temp_line[1]) / w
            yolo_y = float(temp_line[2]) / h
            yolo_w = float(temp_line[3]) / w
            yolo_h = float(temp_line[4]) / h
            label.write(f"{int(idx)} {yolo_x} {yolo_y} {yolo_w} {yolo_h}")


def yolo_formater_of_batch_processing(imgs_path, labels_path, new_labels_path):
    """
    @brief 将数据集转成yolo模式
    @param imgs_path: 输入的图片文件夹
    @param labels_path: 输入的txt文件夹
    @param new_labels_path: 输出的新txt文件夹
    """
    if not os.path.exists(new_labels_path):
        os.makedirs(new_labels_path)
    labels = sorted([os.path.splitext(label)[0] for label in os.listdir(labels_path)])
    imgs = sorted([os.path.splitext(img)[0] for img in os.listdir(imgs_path)])
    assert labels == imgs, "标签和图片不完全匹配！"
    for img in os.listdir(imgs_path):
        label = os.path.splitext(img)[0] + ".txt"
        yolo_formater(
            os.path.join(imgs_path, img),
            os.path.join(labels_path, label),
            os.path.join(new_labels_path, label),
        )


def filter(label_path):
    """
    @brief 过滤掉错误的标签
    @param label_path: 输入的txt文件
    """
    with open(label_path, "r") as file:
        lines = file.readlines()
    new_lines = []
    for line in lines:
        message = line.split(" ")
        if message[0] == "None":
            continue
        if int(message[0]) < 0 or int(message[0]) >= label_num:
            continue
        new_lines.append(line)
    if new_lines:
        with open(label_path, "w") as file:
            file.writelines(new_lines)
    else:
        os.remove(label_path)


def filter_of_batch_processing(labels_path):
    """
    @brief 批量过滤掉错误的标签
    @param labels_path: 输入的txt文件夹
    """
    for label_path in os.listdir(labels_path):
        filter(os.path.join(labels_path, label_path))


def spliter(imgs_path, labels_path, output_path, train_prop=0.9):
    """
    @brief 将数据集分成train集和val集
    @param imgs_path: 输入的图片文件夹
    @param labels_path: 输入的txt文件夹
    @param output_path: 输出的数据集路径，不存在会创建文件夹
    @param train_prop: train集占比，默认0.9
    @note 貌似有bug会出现val集图片不转移的状况，待测试修复
    """
    labels = sorted([os.path.splitext(label)[0] for label in os.listdir(labels_path)])
    imgs = sorted([os.path.splitext(img)[0] for img in os.listdir(imgs_path)])
    assert len(labels) == len(imgs), "标签和图片不完全匹配！"
    sum = len(labels)
    train_num = int(sum * train_prop)
    val_num = sum - train_num

    if not os.path.exists(output_path):
        os.makedirs(output_path)
    output_images_path = os.path.join(output_path, "images")
    if not os.path.exists(output_images_path):
        os.makedirs(output_images_path)
    output_labels_path = os.path.join(output_path, "labels")
    if not os.path.exists(output_labels_path):
        os.makedirs(output_labels_path)
    for path in os.listdir(output_path):
        train_path = os.path.join(output_path, path, "train")
        if not os.path.exists(train_path):
            os.makedirs(train_path)
        val_path = os.path.join(output_path, path, "val")
        if not os.path.exists(val_path):
            os.makedirs(val_path)

    for img in os.listdir(imgs_path)[:train_num]:
        img_path = os.path.join(imgs_path, img)
        label_path = os.path.join(labels_path, os.path.splitext(img)[0] + ".txt")
        if os.path.isdir(img_path):
            continue
        os.rename(img_path, os.path.join(output_path, "images", "train", img))
        os.rename(
            label_path,
            os.path.join(
                output_path, "labels", "train", os.path.splitext(img)[0] + ".txt"
            ),
        )
    for img in os.listdir(imgs_path):
        img_path = os.path.join(imgs_path, img)
        label_path = os.path.join(labels_path, os.path.splitext(img)[0] + ".txt")
        if os.path.isdir(img_path):
            continue
        os.rename(img_path, os.path.join(output_path, "images", "val", img))
        os.rename(
            label_path,
            os.path.join(
                output_path, "labels", "val", os.path.splitext(img)[0] + ".txt"
            ),
        )


# 还未完成
def augmenter(img_path, txt_path):
    raw = cv2.imread(img_path)
    with open(txt_path) as file:
        lines = [line.strip().split() for line in file.readlines()]

    flip_x = cv2.flip(raw, 1)
    flip_x_txt = os.path.join(os.path.dirname(txt_path))
    flip_y = cv2.flip(raw, 0)
    flip_xy = cv2.flip(raw, -1)


def packager(directory_path, dataset_path):
    """
    @brief 将一个全是小包数据集的文件夹打包成大数据集，能直接用于训练
    @param directory_path: 输入的带有小包数据集的文件夹
    @param dataset_path: 输出的数据集路径
    @note 小包数据集必须下为img和label，img里放jpg，label里放labelme标出来的json文件，注意要备份再执行！以免出错
    """
    if not os.path.exists(directory_path):
        raise FileNotFoundError("输入路径不存在")
    if not os.path.exists(dataset_path):
        os.makedirs(dataset_path)
    for dataset in os.listdir(directory_path):
        path = os.path.join(directory_path, dataset)
        img_path = os.path.join(path, "img")
        label_path = os.path.join(path, "label")
        txt_path = os.path.join(path, "txt")
        transformer_of_batch_processing(label_path, txt_path)
        filter_of_batch_processing(txt_path)
        deleter(img_path, txt_path)
        yolo_formater_of_batch_processing(img_path, txt_path, txt_path)
    datasets = [
        os.path.join(directory_path, dataset) for dataset in os.listdir(directory_path)
    ]
    sorter(dataset_path, *datasets)
    imgs_path = os.path.join(dataset_path, "images")
    labels_path = os.path.join(dataset_path, "labels")
    shuffler(imgs_path, labels_path)
    spliter(imgs_path, labels_path, dataset_path)

def sumer(output_path, *input_paths):
    """
    @brief 合并两个大数据集的train集和val集
    @param dataset1_path: 第一个数据集路径
    @param dataset2_path: 第二个数据集路径
    @param output_path: 合并后的输出路径
    @note 记得先备份！！！没有自动备份（理由是有风险爆内存，真爆了就连备份都废了）
            且数据集不能同名
    """

    file_pairs = {"images": [], "labels": []}
    for split in ["images", "labels"]:
        dst_trains = os.path.join(output_path, split, "train")
        dst_vals = os.path.join(output_path, split, "val")
        if not os.path.exists(dst_trains):
            os.makedirs(dst_trains)
        if not os.path.exists(dst_vals):
            os.makedirs(dst_vals)
        sum_num = 0
        for input in input_paths:
            dataset_path = os.path.join(input, split)
            if not os.path.exists(dataset_path):
                raise FileNotFoundError(f"输入路径{dataset_path}不存在")
            if not os.path.isdir(dataset_path):
                raise NotADirectoryError(f"输入路径{dataset_path}不是文件夹")
            trains = os.path.join(dataset_path, "train")
            vals = os.path.join(dataset_path, "val")
            if not os.path.exists(trains):
                raise NotADirectoryError(f"输入路径{trains}不存在")
            if not os.path.exists(vals):
                raise NotADirectoryError(f"输入路径{vals}不存在")
            stamp = os.path.basename(os.path.normpath(input))
            sum_num += len(os.listdir(trains))
            for file in os.listdir(trains):
                src_file = os.path.join(trains, file)
                if os.path.isfile(src_file):
                    dst_file = os.path.join(dst_trains, f"{stamp}_{file}")
                    file_pairs[split].append((src_file, dst_file))
            sum_num += len(os.listdir(vals))
            for file in os.listdir(vals):
                src_file = os.path.join(vals, file)
                if os.path.isfile(src_file):
                    dst_file = os.path.join(dst_vals, f"{stamp}_{file}")
                    file_pairs[split].append((src_file, dst_file))
        assert len(file_pairs[split]) == sum_num, f"{split}文件数不匹配！"
        all_file_pairs = file_pairs["images"] + file_pairs["labels"]
    with Pool(processes=12) as pool:
        pool.starmap(shutil.move, all_file_pairs)

if __name__ == "__main__":
    pass
    # packager("/home/shuo/Desktop/trashbin/trash_classification/ChenShuo/python/dataset/dataset（第七版，加上多采的）",
    #          "/home/shuo/Desktop/trashbin/trash_classification/ChenShuo/python/dataset/dataset6")
    # sumer(
    #     "/home/shuo/Desktop/trashbin/trash_classification/ChenShuo/python/dataset/sum",
    #     "/home/shuo/Desktop/trashbin/trash_classification/ChenShuo/python/dataset/dataset6",
    #     "/home/shuo/Desktop/trashbin/trash_classification/ChenShuo/python/dataset/dataset5",
    #     "/home/shuo/Desktop/trashbin/trash_classification/ChenShuo/python/dataset/dataset7",
    #     "/home/shuo/Desktop/trashbin/trash_classification/ChenShuo/python/dataset/dataset4"
    # )
