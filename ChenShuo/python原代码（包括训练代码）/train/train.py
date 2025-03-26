from ultralytics import YOLO
import cv2
import onnx
from onnxsim import simplify

# 训练

# model = YOLO('/home/shuo/Desktop/test/trash_classification/ChenShuo/python原代码（包括训练代码）/train/runs5/train/exp/weights/last.pt')
# model.train(data=r'/home/shuo/Desktop/test/trash_classification/ChenShuo/python原代码（包括训练代码）/train/data.yaml',
#             imgsz=640,
#             epochs=100,
#             batch=12,
#             workers=14,
#             device='cuda',
#             optimizer='SGD',
#             close_mosaic=3,
#             # mixup = 0.0,
#             # mosaic = 0.1,
#             # degrees = 15,
#             # scale = 0.2,
#             # flipud = 0.5,
#             # resume=True,
#             project='runs6/train',
#             name='exp',
#             single_cls=False,
#             cache=True,
#             exist_ok = True,
#             lr0 = 0.0005,
#             lrf = 0.001,
#             cls=3,
#             augment=True,
#             pretrained=True,
#             amp=True
# )

# 验证

# model.val(data=r'/home/shuo/Desktop/test/trash_classification/ChenShuo/python原代码（包括训练代码）/train/data.yaml',device="cuda")

# 非常粗糙且很容易让电脑爆炸的视频检测（？我记得是）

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

# 图片检测

# frame = cv2.imread("/home/shuo/Desktop/test/trash_classification/ChenShuo/c++代码/classifier/test/test.png")
# result = model(frame)
# result[0].show()

# 导出

# # 将模型导出为 ONNX 格式
# model = YOLO('/home/shuo/Desktop/test/trash_classification/ChenShuo/python原代码（包括训练代码）/train/runs6/train/exp/weights/best.pt')
# path = model.export(format="onnx")  # 返回导出模型的路径

# # 剪枝

# model = onnx.load("/home/shuo/Desktop/test/trash_classification/ChenShuo/python原代码（包括训练代码）/train/runs6/train/exp/weights/best_run6.onnx")
# model_simp, check = simplify(model)
# assert check, "Simplified ONNX model could not be validated"
# onnx.save(model_simp, "simplified.onnx")