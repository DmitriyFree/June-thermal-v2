import dxcam
import numpy as np
import cv2
import io
import PIL
from PIL import Image, ImageEnhance
import time
from array import array
import websockets
from websocket import create_connection
width = 240
height = 135
camera = dxcam.create()
camera.start((100, 170, 1350, 870))#1280 720
while 1:
    try:
        ws = create_connection("ws://192.168.3.50:8888")
       
    except:
        continue
    
    while 1:
        start = time.time()
        tmp = camera.get_latest_frame();
        if tmp is not None:
            img = tmp
            img = cv2.resize(img, dsize=(width, height))
            #Image.fromarray(img).show();
            
            
            img = Image.fromarray(img).convert("P", palette=Image.ADAPTIVE, colors=256).convert("RGB")
            for i in [60,50,40,30,20,10,5,1]:
                bytes_io = io.BytesIO()
                res = img.save(bytes_io, format="JPEG", quality=i)
                if bytes_io.getbuffer().nbytes<6000:
                    break
            #print(f"{i}:{bytes_io.getbuffer().nbytes}")
            try:
                ws.send_binary( bytes_io.getbuffer() )
                ws.settimeout(0.2)
                ws.recv()
            except:
                print("woops");
                ws.close()
                break;
        elapsed_time = (time.time() - start)
        if elapsed_time>0.3 :
            print("slow")
        #print(elapsed_time);
ws.close()
camera.stop()