from sympy.core.random import shuffle
from ultralytics import YOLO

model = YOLO(model="/home/shuo/Desktop/test/trash_classification/ChenShuo/train/model.yaml")
model.load('/home/shuo/Desktop/test/trash_classification/ChenShuo/train/runs/train/exp/weights/best.pt') # 加载预训练权重,改进或者做对比实验时候不建议打开，因为用预训练模型整体精度没有很明显的提升
model.train(data=r'data.yaml',
            imgsz=640,
            epochs=20,
            batch=8,
            workers=13,
            device='cuda',
            optimizer='SGD',
            close_mosaic=10,
            resume=True,
            project='runs/train',
            name='exp',
            single_cls=False,
            cache=False,
            exist_ok = True,
            lr0 = 0.01,
            lrf = 0.01,
            cls=2,
)

# # 将模型导出为 ONNX 格式
# path = model.export(format="onnx")  # 返回导出模型的路径