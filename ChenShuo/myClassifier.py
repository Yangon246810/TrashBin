import time
import serial
from collections import Counter

# 待机模式
standby = True
# 待机函数判断位
standby_num = 0
# 存放视频流的每一帧的检测结果，是一个[[{}]]类型的数据结构，诸如[[{x:100,y:200,c:1},{x:200,y:200,c:2}],[{x:100,y:200,c:1},{x:200,y:200,c:2}]]
results = []
# 存放没有滤波过的每一个检测结果的数据，是一个{[{}]}类型的数据类型，诸如{0:[{"c":2,"x":200,"y":100},{"c":2,"x":205,"y":110}]}
raw_datas = {}
# 存放已经处理的数据，串口发送成功一次指针前移一次
processed_datas = []
# 正在处理的（还没滚下桶中）垃圾序号，每处理完递增一次
processing_id = 0
# 运行标志
run = True
# 信号对应解码
# 错误
error = 'e'
# 警报
warning = 'w'
# 垃圾入桶
finish = 'f'
# 关机
stop = 's'
# 垃圾种类
harmful = 1
kitchen = 2
other = 3
recyclable = 4


# 给线程跑的过滤函数
def filter(min_num,pro_limit,unconfidence_limit):
    unconfidence = 0
    raw_data_num = 0
    while run:
        # 越界判断 比如只有2个数据，但raw_data_num也是2，直接continue，如果raw_datas多了一项，变成3个，就可以跳出这个循环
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
        c,n = (counter.most_common(1))[0]
        if n/float(len(processing)) <= pro_limit:
            # 不可信度++
            unconfidence+=1
            # 一直不可信：直接放弃滤波赶紧处理出去
            if unconfidence >= unconfidence_limit:
                processed_datas[raw_data_num] = c
                raw_data_num+=1
            else:
                continue
        else:
            processed_datas[raw_data_num] = c
            raw_data_num+=1

def run_model():
    result = [{}]
    # result是一个字典数组
    return result

# 给线程跑的提供raw_datas的函数
def get_raw_datas():
    global standby_num, standby
    # 目前已检测到的垃圾数
    data_num = 0
    while run:
        # result是一个字典数组
        result = run_model()
        # 如果检测到了垃圾
        if len(result) != 0:
            # 取消待机模式
            standby = False
            # 待机模式计数清零
            standby_num = 0
            # 给这一帧的所有结果重排序
            result.sort(reverse=False,key = lambda object:object.y)
            # 添加这一帧的结果到results里
            results.append(result)
            # 刚开始处理的时候，之前的垃圾数为0
            if data_num == 0:
                # 对于每个object字典
                for object in result:
                    raw_datas[data_num] = [object]
                    data_num+=1
            else:
                # last_result是上一帧的检测的结果
                last_result = results[-1]
                for object in result:
                    # 以上一帧的结果里面的最后一个的y坐标最小一个来和这一帧的所有检测到的垃圾比较，
                    # 作为判断是否为新垃圾的条件，未过滤数据里面存一组新的数据作为新垃圾
                    if last_result[-1].y > object.y:
                        data_num+=1
                        raw_datas[data_num] = []
                # 把本帧的垃圾检测结果添加到raw_datas里
                for i in range(len(result)):
                    # 比如有四个？-4 0，-3 1，-2 2，-1 3
                    raw_datas[-len(result)+i].append(result[i])
        else:
            standby_num+=1
            if standby_num >= 1000:
                standby = True

def serial_init(port,baudrate,timeout):
    ser = serial.Serial(port,baudrate)
    ser.timeout = timeout
    if ser.is_open:
        print("打开串口成功。")
        return ser
    else:
        print("串口打开失败")
        exit()

def send_error(ser, timeout=100):
    time1 = time.time()
    while True:
        back = ser.read(1)
        ser.write(error.encode('ascii'))
        time2 = time.time()
        if back.decode('ascii') == error:
            break
        elif (time2 - time1) >= timeout:
            break

def send_warning(ser, timeout=1500):
    time1 = time.time()
    while True:
        back = ser.read(1)
        ser.write(error.encode('ascii'))
        time2 = time.time()
        if back.decode('ascii') == warning:
            break
        elif (time2 - time1) >= timeout:
            break

# 给线程跑的串口函数
def send_data(port, baudrate, timeout):
    # 初始化一个串口
    ser = serial_init(port, baudrate, timeout)
    # 正在发送串口的垃圾数
    processed_data_num = 0
    last_warning_flag = False
    global processing_id,run
    while run:
        # 延时

        # 如果收到一个stop信号
        if ser.read(1).decode("ascii") == stop:
            run = False
            break
        # 如果收到一个finish信号
        if ser.read(1).decode("ascii") == finish:
            processing_id+=1
        # 越界判断，是否已经把发送列表的数据全部发送，如果是的话，直接continue
        if len(processed_datas) <= processed_data_num:
            continue
        data = processed_datas[processed_data_num]
        ser.write(str(data).encode('ascii'))
        back = ser.read(1)
        back = back.decode('ascii')
        if back == '':
            continue
        elif back != data:
            send_error(ser)
            continue
        elif back == data:
            processed_data_num+=1
        # 如果上一帧是只有一个垃圾，下一帧出现了多个垃圾，才会触发warning警报
        warning_flag = True if len(results[-1]) > 1 else False
        if last_warning_flag == False and warning_flag == True:
            send_warning(ser)
        last_warning_flag = warning_flag
