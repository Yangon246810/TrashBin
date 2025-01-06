import os
import json

def transformer(input_path,output_path):
    try:
        if not os.path.exists(input_path):
            raise FileNotFoundError("文件夹不存在")
        if not os.path.isdir(input_path):
            raise NotADirectoryError("该路径不是文件夹")
        if not os.path.exists(output_path):
            os.makedirs(output_path)
        input_files = os.listdir(input_path)
    except (FileNotFoundError,NotADirectoryError) as e:
        print(e)
    else:
        for input_file in input_files:
            suffix = input_file.split(".")[1]
            if suffix != "json":
                continue
            if input_path[-1] != '/':
                input_path+='/'
            if output_path[-1] != '/':
                output_path+='/'
            output_file = output_path + input_file.split(".")[0] + '.txt'
            with open(input_path + input_file,'r') as file:
                data = json.load(file)
            with open(output_file,'w+') as file:
                try:
                    for shape in data["shapes"]:
                        idx = shape["label"]
                        corner_points = shape["points"]
                        left_top = corner_points[0]
                        right_bottom = corner_points[1]
                        center_x = round((left_top[0] + right_bottom[0])/2.0,6)
                        center_y = round((left_top[1] + right_bottom[1])/2.0,6)
                        w = round(abs(left_top[0] - right_bottom[0]),6)
                        h = round(abs(left_top[1] - right_bottom[1]),6)
                        input_text = f"{idx} {center_x} {center_y} {w} {h}\n"
                        file.write(input_text)
                except:
                    print("转换过程出错！大概率是数据格式不对——检查一下输入的是不是正确格式，只有多个矩形和对应多个标签！")

if __name__ == "__main__":
    transformer("/home/shuo/Desktop/test/trash_classification/dataset/能用的（直接对标比赛）/白萝卜和胡萝卜/label","/home/shuo/Desktop/test/trash_classification/dataset/能用的（直接对标比赛）/白萝卜和胡萝卜/test_output")