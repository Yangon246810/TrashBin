from ultralytics import YOLO
import cv2
import onnx
from onnxsim import simplify

# model = YOLO(model="/home/shuo/Desktop/test/trash_classification/ChenShuo/python原代码（包括训练代码）/train/model.yaml")
# model.load('/home/shuo/Desktop/test/trash_classification/ChenShuo/python原代码（包括训练代码）/train/runs2/train/exp/weights/last.pt')
# model.train(data=r'/home/shuo/Desktop/test/trash_classification/ChenShuo/python原代码（包括训练代码）/train/data.yaml',
#             imgsz=640,
#             epochs=100,
#             batch=16,
#             workers=14,
#             device='cuda',
#             optimizer='SGD',
#             close_mosaic=3,
#             resume=True,
#             project='runs4/train',
#             name='exp',
#             single_cls=False,
#             cache=True,
#             exist_ok = True,
#             lr0 = 0.001,
#             lrf = 0.001,
#             cls=3,
#             augment=True,
#             pretrained=True,
#             amp=True
# )

# model.val(data=r'/home/shuo/Desktop/test/trash_classification/ChenShuo/python原代码（包括训练代码）/train/data.yaml',device="cuda")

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

# # 将模型导出为 ONNX 格式
# path = model.export(format="onnx")  # 返回导出模型的路径

# 加载模型
model = onnx.load("model.onnx")

# 简化模型
model_simp, check = simplify(model)

# 检查模型是否有效
assert check, "Simplified ONNX model could not be validated"

# 保存简化后的模型
onnx.save(model_simp, "model.onnx")