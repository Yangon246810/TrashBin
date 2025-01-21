# 多线程
from threading import Timer,Thread
# 多进程
import multiprocessing
# 图像处理
import cv2
# 操作系统和文件处理
import os
# 时间戳
import time
# 串口
import serial
# c类型数据，创建共享数据的时候要传就是了
import ctypes
# 收集器，计列表频数可用
from collections import Counter
import onnxruntime
import numpy as np

# 串口通信的信号对应解码
# 错误
error = 'e'
# 警报
warning = 'w'
# 垃圾入桶
finish = 'f'
# 满载
fully_loaded = 'm'
# 解除满载
unloaded = 'u'
# 关机
stop = 's'
# 垃圾种类
harmful = 1
kitchen = 2
other = 3
recyclable = 4

# 此起是跑模型和处理检测结果获得raw_datas的子函数
def run_model(frame,fps,threshold=0.45):
    """
    .   @brief 帧的目标检测
    .   @param 模型
    .   @param 图片
    .   @return 检测结果，一个形如[{}]的数据结构，诸如[{x:100,y:200,c:1},{x:200,y:200,c:2}]
    """
    # result是一个字典数组[{}]
    result = []
    ort_session = onnxruntime.InferenceSession('/home/shuo/Desktop/test/trash_classification/ChenShuo/train/model.onnx')
    input_name = ort_session.get_inputs()[0].name
    output_name = ort_session.get_outputs()[0].name
    outputs = ort_session.run([output_name], {input_name: cv2.dnn.blobFromImage(frame, 1 / 255.0, (640, 640), swapRB = True,crop=True)})
    for output in outputs[0][0].T:
        x, y, w, h, confidence, *class_probs = output
        if confidence >= threshold:
            y = y + h / 2.0
            c = np.argmax(class_probs)
            f_c = 0
            if c == 0 | c == 1 | c == 11 | c == 12:
                f_c = 1
            elif c == 4 | c == 5 | c == 6:
                f_c = 2
            elif c == 7 | c == 8 | c == 10:
                f_c = 3
            elif c == 2 | c == 3 | c == 9:
                f_c = 4
            result.append({"x":x,"y":y,"c":f_c})
            print(f"confidence:{confidence} x:{x},y:{y},c:{f_c}")
            cv2.rectangle(frame,(int(x-w/2.0),int(y-h/2.0)),(int(x+w/2.0),int(y+h/2.0)),(255,255,255),2)
            cv2.putText(frame,str(c),(int(x-w/2.0),int(y-h/2.0)),cv2.FONT_HERSHEY_SIMPLEX,1,(255,255,255))
    cv2.imshow("classification", frame)
    cv2.waitKey(int(1000.0/fps))
    return result

def get_raw_datas():
    """
    .   @brief 处理帧的检测结果，增加results，处理得出的数据至raw_datas
    """
    # 待机模式判断位，计次，检测不到数据检测结果就置1
    standby_num = 0
    # 目前已检测到的垃圾数
    data_num = 0
    while run.value:
        cap = cv2.VideoCapture(0)
        fps = cap.get(cv2.CAP_PROP_FPS)
        while cap.isOpened():
            ret, frame = cap.read()
            if not ret:
                print("读取帧失败，摄像头异常。")
                continue
            # result是一个字典数组
            result = run_model(frame,fps,0.1)
            # 如果检测到了垃圾
            if len(result) != 0:
                # 取消待机模式
                standby.value = 0
                # 待机模式计数清零
                standby_num = 0
                # 给这一帧的所有结果重排序
                result.sort(reverse=False,key = lambda trash:trash["y"])
                # 添加这一帧的结果到results里
                with results_lock:
                    results.append(result)
                # 刚开始处理的时候，之前的垃圾数为0
                if data_num == 0:
                    # 对于每个object字典
                    for trash in result:
                        with raw_datas_lock:
                            # raw_datas {0:[{"c":2,"x":200,"y":100},{"c":2,"x":205,"y":110}]}
                            raw_datas[data_num] = [trash]
                        data_num+=1
                else:
                    # last_result是上一帧的检测的结果
                    with results_lock:
                        last_result = results[-2]
                    for trash in result:
                        # 以上一帧的结果里面的最后一个的y坐标最小一个来和这一帧的所有检测到的垃圾比较，
                        # 作为判断是否为新垃圾的条件，未过滤数据里面存一组新的数据作为新垃圾
                        if last_result[-1]["y"] > trash["y"]:
                            data_num+=1
                            with raw_datas_lock:
                                raw_datas[data_num] = []
                    # 把本帧的垃圾检测结果添加到raw_datas里
                    for i in range(len(result)):
                        # 比如有四个？-4 0，-3 1，-2 2，-1 3
                        with raw_datas_lock:
                            raw_datas[-len(result)+i].append(result[i])
            # 没检测到垃圾
            else:
                # 待机模式计数+1
                standby_num+=1
                # 超过一定的值就置待机模式
                if standby_num >= 1000:
                    standby.value = 1


# 此起是处理raw_datas获得processed_datas的过滤器函数，放进一个进程跑

def filter_raw_datas(min_num=5, pro_limit=0.4, unconfidence_limit=5):
    """
    .   @brief 滤波器，处理raw_datas转换成processed_datas
    .   @param 能够滤波的最小数目，如果取消这一限制直接设0就好
    .   @param 占比的限制，如果这一次的滤波结果小于这个值会导致不可信度增加
    .   @param 不可信度的最大值，需要大于min_num
    """
    # 不可信度
    unconfidence = 0
    # 正在处理的raw_data的索引
    raw_data_num = 0
    while run.value:
        # 越界判断 比如只有2个数据，但raw_data_num也是2，直接continue，如果raw_datas多了一项，变成3个，就可以跳出这个循环
        with raw_datas_lock:
            if len(raw_datas) <= raw_data_num:
                continue
            # processing是一个形如[{"c":2,"x":200,"y":100},{"c":2,"x":205,"y":110}]的字典列表
            processing = raw_datas[raw_data_num]
        # 样本数太低，不好滤波，直接continue
        if len(processing) < min_num:
            continue
        # 纯粹的类别列表
        classes = [p["c"] for p in processing]
        counter = Counter(classes)
        # c是类别，n是出现次数
        c,n = counter.most_common(1)[0]
        if n/float(len(processing)) <= pro_limit:
            # 不可信度++
            unconfidence+=1
            # 一直不可信：直接放弃滤波赶紧处理出去
            if unconfidence >= unconfidence_limit:
                with processed_datas_lock:
                    processed_datas[raw_data_num] = c
                raw_data_num+=1
            else:
                continue
        else:
            with processed_datas_lock:
                processed_datas[raw_data_num] = c
            raw_data_num+=1

# 此起是跑串口收发的函数及其子函数，放进一个进程跑

def serial_init(port,baudrate,timeout):
    """
    .   @brief 串口初始化
    .   @param 端口号
    .   @param 波特率
    .   @param 超时时间
    .   @return 可用的串口
    """
    try:
        ser = serial.Serial(port,baudrate)
    except serial.SerialException:
        print("找不到串口或串口无权限")
        exit()
    ser.timeout = timeout
    if ser.is_open:
        print("打开串口成功。")
        return ser
    else:
        print("串口打开失败")
        exit()

def send_warning_or_error(signal,ser,timeout=1.5):
    """
    .   @brief 发送报警或错误信号
    .   @param 要发送的信号，在上面的通信里面选一个变量填
    .   @param 串口
    .   @param 超时时间
    .   @return 可用的串口
    """
    time1 = time.time()
    while True:
        back = ser.read(1)
        ser.write(signal.encode('ascii'))
        time2 = time.time()
        decode_back = back.decode('ascii')
        # 测试输出
        print(decode_back)
        if decode_back == signal:
            return True
        elif (time2 - time1) >= timeout:
            return False

# TODO：记得添加一个自动检索串口和自动更改权限的函数
def send_data(port, baudrate, timeout):
    """
    .   @brief 整个流程的串口收发
    .   @param 端口号
    .   @param 波特率
    .   @param 超时时间
    """
    # 初始化一个串口
    ser = serial_init(port, baudrate, timeout)
    # 正在发送串口的垃圾数
    processed_data_num = 0
    last_warning_flag = False
    while run.value == 1:
        # print(f"serial run == {run.value}")
        # 延时
        time.sleep(0.01)
        # 如果收到一个stop信号
        if ser.read(1).decode("ascii") == stop:
            print("receive stop")
            run.value = 0
            # print(f"video run == {run.value}")
            break
        # 如果收到一个finish信号
        if ser.read(1).decode("ascii") == finish:
            processing_id.value+=1
        # 如果收到一个fully_loaded信号
        if ser.read(1).decode("ascii") == fully_loaded:
            is_fully_loaded.value = 1
        if ser.read(1).decode("ascii") == unloaded:
            is_fully_loaded.value = 0
        # 越界判断，是否已经把发送列表的数据全部发送，如果是的话，直接continue
        with processed_datas_lock:
            if len(processed_datas) <= processed_data_num:
                continue
            data = processed_datas[processed_data_num]
        ser.write(str(data).encode('ascii'))
        back = ser.read(1)
        back = back.decode('ascii')
        if back == '':
            continue
        elif back != data:
            send_warning_or_error(error,ser)
            continue
        elif back == data:
            processed_data_num+=1
        # 如果上一帧是只有一个垃圾，下一帧出现了多个垃圾，才会触发warning警报
        with results_lock:
            warning_flag = True if len(results[-1]) > 1 else False
        if last_warning_flag == False and warning_flag == True:
            send_warning_or_error(warning,ser)
        last_warning_flag = warning_flag

# 此起是跑显示的函数及其相关类，放进一个进程跑

# 窗口模块，存储显示的窗口的大小
class Window:
    def __init__(self,x,y,w,h):
        self.x = x
        self.y = y
        self.w = w
        self.h = h

# 显示模块，处理延迟显示来用的
class Displayer:
    def __init__(self,interval=500):
        self.show_id = 0
        self.interval = interval
        self.num = 1
        self.last_processing_id = 0
        self.class_map = {1:"有害垃圾",2:"厨余垃圾",3:"其他垃圾",4:"可回收垃圾"}
        self.state = "处理中"
        self.loaded = False

    # 回调函数，在一定时间后执行得到延缓显示的效果
    def callback(self):
        self.show_id += 1
        self.state = "处理中"

    # 更新，存入这一帧运行时的处理成功索引，如果有变需要延缓显示
    def search_update(self,this_processing_id):
        self.loaded = is_fully_loaded.value
        if this_processing_id != self.last_processing_id:
            self.state = "成功"
            t = Timer(self.interval,self.callback)
            t.start()
        self.last_processing_id = this_processing_id

    # 显示
    def get_text(self,frame):
        # 满载显示
        if self.loaded:
            frame = cv2.putText(frame,
                                f"已满载，处理中",
                                (0, 100), cv2.FONT_HERSHEY_SIMPLEX, 0.75,
                                (0, 0, 255), 2)
        # 如果已经所有都处理完毕，可以直接跳过判断，不显示
        with processed_datas_lock:
            if self.show_id < len(processed_datas):
                if self.state == "成功":
                    frame = cv2.putText(frame, f"{self.show_id} {self.class_map[processed_datas[self.show_id]]} {self.num} {self.state}", (0,0), cv2.FONT_HERSHEY_SIMPLEX, 0.75,
                                (0, 0, 255), 2)
        return frame


def show_vidio(window, cap_num,video_path):
    """
    .   @brief 循环显示视频，待机模式下显示垃圾分类宣传片，工作模式下显示分类状态
    .   @param 窗口对象
    .   @param 摄像头编号
    .   @param 视频文件地址
    """
    cv2.namedWindow("video",cv2.WINDOW_NORMAL)
    cv2.moveWindow('video', window.x, window.y)
    cv2.resizeWindow("video",window.w,window.h)
    # print(f"video run == {run.value}")
    while run.value == 1:
        if standby.value == 1:
            video = cv2.VideoCapture(video_path)
            fps = video.get(cv2.CAP_PROP_FPS)
            if not video.isOpened():
                print("打开视频失败。")
                exit()
            else:
                while True:
                    ret,frame = video.read()
                    frame = cv2.resize(frame,(window.w,window.h))
                    if not ret:
                        print("读取帧失败，本轮视频播放结束。")
                        break
                    cv2.imshow("video",frame)
                    wait = int(1000/fps)
                    # print(f"video run == {run.value}")
                    cv2.waitKey(wait)
                    if run.value == 0:
                        video.release()
                        break
                    # 按q暂停，方便电脑调试使用，实际项目不需要此
                    # if cv2.waitKey(wait) == ord("q"):
                    #     video.release()
                    #     run = False
                    #     break
                    if standby.value == 0:
                        video.release()
                        break
        else:
            video = cv2.VideoCapture(cap_num)
            fps = video.get(cv2.CAP_PROP_FPS)
            displayer = Displayer()
            if not video.isOpened():
                print("打开视频失败。")
                exit()
            else:
                while True:
                    ret, frame = video.read()
                    if not ret:
                        print("读取帧失败，摄像头异常。")
                        break
                    frame = cv2.resize(frame, (window.w, window.h))
                    displayer.search_update(processing_id.value)
                    displayer.get_text(frame)
                    cv2.imshow("video", frame)
                    wait = int(1 / fps * 1000)
                    cv2.waitKey(wait)
                    if run.value == 0:
                        video.release()
                        break
                    # 同上
                    # if cv2.waitKey(wait) == ord("q"):
                    #     video.release()
                    #     run = False
                    #     break
                    if standby.value == 1:
                        video.release()
                        break
    cv2.destroyAllWindows()

if __name__ == "__main__":
    # 创建窗口
    # win = Window(0,0,1920,1080)
    win = Window(0,0,960,540)

    # 相对路径填相对于这个main.py文件的路径，不要填相对根路径
    # thread_show_video_and_result = Thread(target=show_vidio,args=(win,0,"video.mp4"))
    # thread_serial = Thread(target=send_data,args=("/dev/ttyUSB0", 115200, 0.5))
    # thread_show_video_and_result.start()
    # thread_serial.start()
    # thread_show_video_and_result.join()
    # thread_serial.join()

    # 运行标志，如果置False就全部程序暂停
    # 只有一个进程send_data在写值，不需要锁
    run = multiprocessing.Value(ctypes.c_int, 1, lock=False)
    # 待机模式，如果置True则播垃圾分类视频，如果置False则播摄像头的内容和检测结果
    # 只有一个进程get_raw_datas在写值，不需要锁
    standby = multiprocessing.Value(ctypes.c_int, 1, lock=False)
    with multiprocessing.Manager() as manager:
        # 存放视频流的每一帧的检测结果，是一个[[{}]]类型的数据结构，诸如[[{x:100,y:200,c:1},{x:200,y:200,c:2}],[{x:100,y:200,c:1},{x:200,y:200,c:2}]]
        # 只有一个进程get_raw_datas在写值，不需要锁
        results = manager.list()
        results_lock = multiprocessing.Lock()
        # 存放没有滤波过的每一个检测结果的数据，是一个{[{}]}类型的数据类型，诸如{0:[{"c":2,"x":200,"y":100},{"c":2,"x":205,"y":110}]}
        # 只有一个进程get_raw_datas在写值，不需要锁
        raw_datas = manager.dict()
        raw_datas_lock = multiprocessing.Lock()
        # 存放已经处理的数据，作为串口发送的列表，串口发送成功一次索引前移一位
        # 只有一个进程filt_raw_datas在写值，不需要锁
        processed_datas = manager.list()
        processed_datas_lock = multiprocessing.Lock()
        # 正在处理的（还没滚下桶中）垃圾序号，每处理完（收到一个‘f’）递增一次
        # 只有一个进程send_data在写值，不需要锁
        processing_id = multiprocessing.Value(ctypes.c_int, 0, lock=True)
        # 满载信号，根据收到的'm'和'u'来切换
        is_fully_loaded = multiprocessing.Value(ctypes.c_int, 0, lock=True)

        process_get_raw_datas = multiprocessing.Process(target=get_raw_datas,args=())
        process_filter_raw_datas = multiprocessing.Process(target=filter_raw_datas, args=())
        # # 相对路径填相对于这个main.py文件的路径，不要填相对根路径
        # process_serial = multiprocessing.Process(target=send_data, args=("/dev/ttyUSB0", 115200, 0.5))
        # process_show_video_and_result = multiprocessing.Process(target=show_vidio, args=(win, 0, "video.mp4"))

        process_get_raw_datas.start()
        process_filter_raw_datas.start()
        # process_show_video_and_result.start()
        # process_serial.start()

        process_get_raw_datas.join()
        process_filter_raw_datas.join()
        # process_show_video_and_result.join()
        # process_serial.join()

    # TODO 开机自启脚本、自动关机脚本、自检初始化脚本
    # TODO 写一个后处理的异常检测，防止把药包装和药片混一起


