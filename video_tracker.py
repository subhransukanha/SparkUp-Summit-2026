import cv2
import numpy as np
import math
import serial  
import time
import os

# ==========================================
# 1. SETUP HARDWARE CONNECTION
# ==========================================
SERIAL_PORT = 'COM10' 

try:
    esp32 = serial.Serial(SERIAL_PORT, 115200, timeout=0.1)
    time.sleep(2) 
    print(f"✅ Connected to ESP32-S3 Robotic Arm on {SERIAL_PORT}!")
except Exception as e:
    print(f"⚠️ WARNING: Could not connect to ESP32-S3. Running in Video-Only mode.")
    esp32 = None 

def map_range(value, in_min, in_max, out_min, out_max):
    mapped = (value - in_min) * (out_max - out_min) / (in_max - in_min) + out_min
    return int(max(min(mapped, max(out_min, out_max)), min(out_min, out_max)))

# ==========================================
# 2. SETUP VIDEO SOURCE 
# ==========================================
script_directory = os.path.dirname(os.path.abspath(__file__))
VIDEO_FILE = os.path.join(script_directory, "cockroach.mp4")

cap = cv2.VideoCapture(VIDEO_FILE)

if not cap.isOpened():
    print(f"❌ ERROR: Could not open {VIDEO_FILE}.")
    exit()

# ==========================================
# 🚀 THE NOISE-CANCELLING TRACKING ENGINE
# ==========================================
# FIX 1: Raised varThreshold from 50 to 150. This tells the AI to ignore tiny lighting flickers!
bg_subtractor = cv2.createBackgroundSubtractorMOG2(history=500, varThreshold=150, detectShadows=False)

# FIX 2: Created a small kernel to erase dust, and a big one to glue the bug together
kernel_small = np.ones((5, 5), np.uint8)   # The Eraser
kernel_large = np.ones((15, 15), np.uint8) # The Inflator

# --- TRACKING MEMORY ---
prev_x, prev_y = 320, 240
smooth_x, smooth_y = 320, 240 
smooth_speed = 0
smooth_angle = 90 

# --- SMOOTHING LIMITS ---
alpha = 0.20      
DEADBAND = 3      
MAX_JUMP = 500    
AMPLIFIER = 2.0   

last_sent_base = 90
last_sent_shoulder = 90
last_sent_elbow = 90
last_sent_wrist = 90 

print("🎥 BIO-NODE Clean Engine Online! Press 'q' to quit.")

# ==========================================
# 3. MAIN TRACKING LOOP
# ==========================================
while True:
    ret, frame = cap.read()
    
    if not ret:
        cap.set(cv2.CAP_PROP_POS_FRAMES, 0)
        bg_subtractor = cv2.createBackgroundSubtractorMOG2(history=500, varThreshold=150, detectShadows=False)
        continue

    frame = cv2.resize(frame, (640, 480))
    
    # Get the raw movement
    fg_mask = bg_subtractor.apply(frame)
    
    # 🧹 FIX 3: THE TWO-STEP FILTER 🧹
    # Step 1: Use MORPH_OPEN with the small kernel to ERASE all the static/snow
    mask = cv2.morphologyEx(fg_mask, cv2.MORPH_OPEN, kernel_small)
    
    # Step 2: Use MORPH_CLOSE with the big kernel to fill in the holes on the actual bug
    mask = cv2.morphologyEx(mask, cv2.MORPH_CLOSE, kernel_large)
    
    # Final cleanup to make it pure black and white
    _, mask = cv2.threshold(mask, 200, 255, cv2.THRESH_BINARY) 

    contours, _ = cv2.findContours(mask, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)

    if contours:
        biggest_blob = max(contours, key=cv2.contourArea)
        
        if 200 < cv2.contourArea(biggest_blob) < 50000: 
            
            x, y, w, h = cv2.boundingRect(biggest_blob)
            center_x = x + (w // 2)
            center_y = y + (h // 2)
            
            if len(biggest_blob) >= 5:
                ellipse = cv2.fitEllipse(biggest_blob)
                raw_angle = ellipse[2]
            else:
                raw_angle = smooth_angle
            
            distance_jumped = math.sqrt((center_x - prev_x)**2 + (center_y - prev_y)**2)
            
            if distance_jumped > MAX_JUMP and prev_x != 320:
                center_x, center_y = prev_x, prev_y
                cv2.putText(frame, "GLITCH BLOCKED", (400, 30), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 0, 255), 2)
            
            raw_speed = distance_jumped
            
            smooth_x = (alpha * center_x) + ((1.0 - alpha) * smooth_x)
            smooth_y = (alpha * center_y) + ((1.0 - alpha) * smooth_y)
            smooth_speed = (alpha * raw_speed) + ((1.0 - alpha) * smooth_speed)
            smooth_angle = (alpha * raw_angle) + ((1.0 - alpha) * smooth_angle) 
            
            amp_x = 320 + ((smooth_x - 320) * AMPLIFIER)
            amp_y = 240 + ((smooth_y - 240) * AMPLIFIER)
            
            # --- TIGHT MOTOR SAFETY CAGE ---
            val_base = map_range(smooth_speed, 0, 50, 80, 150)     
            val_shoulder = map_range(amp_x, 0, 640, 70, 150)       
            val_elbow = map_range(amp_y, 0, 480, 80, 150)          
            val_wrist = map_range(smooth_angle, 0, 180, 70, 150)   
            
            # --- DEADBAND FILTER & TRANSMISSION ---
            if (abs(val_base - last_sent_base) >= DEADBAND or
                abs(val_shoulder - last_sent_shoulder) >= DEADBAND or
                abs(val_elbow - last_sent_elbow) >= DEADBAND or
                abs(val_wrist - last_sent_wrist) >= DEADBAND): 
                
                command = f"{val_base},{val_shoulder},{val_elbow},{val_wrist}\n"
                
                if esp32:
                    esp32.write(command.encode()) 

                last_sent_base = val_base
                last_sent_shoulder = val_shoulder
                last_sent_elbow = val_elbow
                last_sent_wrist = val_wrist 
                
                cv2.putText(frame, f"Sent: {command.strip()}", (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 0), 2)

            # --- ON-SCREEN DASHBOARD ---
            cv2.rectangle(frame, (480, 360), (630, 470), (0, 0, 0), -1)
            cv2.putText(frame, f"Speed->Base:  {val_base}", (490, 385), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 255), 2)
            cv2.putText(frame, f"X -> Shldr: {val_shoulder}", (490, 410), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 255), 2)
            cv2.putText(frame, f"Y -> Elbow: {val_elbow}", (490, 435), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 255), 2)
            cv2.putText(frame, f"Dir->Wrist: {val_wrist}", (490, 460), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 255), 2)

            cv2.rectangle(frame, (x, y), (x+w, y+h), (0, 255, 0), 2)
            cv2.circle(frame, (int(smooth_x), int(smooth_y)), 5, (0, 0, 255), -1) 
            
            if 0 <= amp_x <= 640 and 0 <= amp_y <= 480:
                cv2.circle(frame, (int(amp_x), int(amp_y)), 8, (255, 0, 255), -1) 

            prev_x, prev_y = center_x, center_y

    cv2.imshow('BIO-NODE: Live Tracking (Clean)', frame)
    cv2.imshow('BIO-NODE: X-Ray Vision (MOG2 Debug)', mask) 
    
    if cv2.waitKey(30) & 0xFF == ord('q'): break

cap.release()
if esp32:
    esp32.close() 
cv2.destroyAllWindows()