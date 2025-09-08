import cv2
import numpy as np
import os

def create_video_from_pixels(
    input_file_path: str, 
    output_file_path: str, 
    width: int, 
    height: int, 
    fps: int = 60
):
    """
    Reads a text file of pixel data and generates an MP4 video.

    Args:
        input_file_path (str): The path to the text file with pixel data.
        output_file_path (str): The path to save the output MP4 file.
        width (int): The width of each video frame.
        height (int): The height of each video frame.
        fps (int, optional): The frames per second for the output video. Defaults to 60.
    """
    
    # Define the video codec and create a VideoWriter object.
    # 'mp4v' is a common codec that works well for MP4 files.
    fourcc = cv2.VideoWriter_fourcc(*'mp4v')
    out = cv2.VideoWriter(output_file_path, fourcc, fps, (width, height))

    if not out.isOpened():
        print(f"Error: Could not open video writer for {output_file_path}")
        return

    print(f"Starting video generation...")
    print(f"Reading from: {input_file_path}")
    
    # Read the pixel data line by line (each line is a new frame)
    with open(input_file_path, 'r') as f:
        for i, line in enumerate(f):
            try:
                # Assuming pixel values are space-separated integers
                pixel_values = list(map(int, line.strip().split()))
                
                # Check if the number of pixels matches the expected dimensions for an RGB image
                if len(pixel_values) != width * height * 3:
                    print(f"Warning: Skipping frame {i} due to incorrect pixel count.")
                    continue
                
                # Convert the list of integers into a NumPy array
                frame_data = np.array(pixel_values, dtype=np.uint8)[::-1]
                
                # Reshape the 1D array into a 3D image format (Height, Width, Color Channels)
                # OpenCV expects BGR, but since our data is RGB, we don't need to change anything
                # unless we want to convert it to BGR. The video will still be correct.
                frame = frame_data.reshape((height, width, 3))

                # Write the frame to the video file
                out.write(frame)

                # Optional: Print progress
                if (i + 1) % 100 == 0:
                    print(f"Processed {i + 1} frames.")
            
            except Exception as e:
                print(f"Error processing line {i}: {e}")
                continue

    # Release the video writer to save the file
    out.release()
    print(f"Video saved successfully to {os.path.abspath(output_file_path)}")

# --- Configuration ---
# NOTE: Update these values to match your pixel data
FRAME_WIDTH = 800
FRAME_HEIGHT = 600
FRAME_RATE = 7
INPUT_FILE = "test.txt"  # Your input text file
OUTPUT_FILE = "blackhole.mp4" # The name for your new video file

# --- Run the function ---
if __name__ == "__main__":
    create_video_from_pixels(INPUT_FILE, OUTPUT_FILE, FRAME_WIDTH, FRAME_HEIGHT, FRAME_RATE)
