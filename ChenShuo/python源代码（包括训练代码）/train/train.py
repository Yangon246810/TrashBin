from sympy import false
from torchgen.api.python import argument
from ultralytics import YOLO
import cv2

model = YOLO(model="/home/shuo/Desktop/test/trash_classification/ChenShuo/python源代码（包括训练代码）/train/model.yaml")
model.load('/home/shuo/Desktop/test/trash_classification/ChenShuo/python源代码（包括训练代码）/train/runs1/train/exp/weights/best.pt')
# model.train(data=r'/home/shuo/Desktop/test/trash_classification/ChenShuo/python源代码（包括训练代码）/train/data.yaml',
#             imgsz=640,
#             epochs=10,
#             batch=32,
#             workers=14,
#             device='cuda',
#             optimizer='Adam',
#             close_mosaic=3,
#             resume=True,
#             project='runs2/train',
#             name='exp',
#             single_cls=False,
#             cache=True,
#             exist_ok = True,
#             lr0 = 0.001,
#             lrf = 0.01,
#             cls=2,
#             augment=False,
#             pretrained=True,
#             amp=True
# )

# video = cv2.VideoCapture("/home/shuo/Desktop/test/trash_classification/ChenShuo/train/2.mp4")
# fps = video.get(cv2.CAP_PROP_FPS)
# if not video.isOpened():
#     print("打开视频失败。")
#     exit()
# else:
#     while True:
#         ret, frame = video.read()
#         if not ret:
#             print("读取帧失败，本轮视频播放结束。")
#             break
#         frame = cv2.resize(frame, (640, 640))
#         result = model(frame)
#         result[0].show()

# frame = cv2.imread("/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/classifier/test/test.png")
# result = model(frame)
# result[0].show()

# 将模型导出为 ONNX 格式
path = model.export(format="onnx")  # 返回导出模型的路径
