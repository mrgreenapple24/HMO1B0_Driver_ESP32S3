import matplotlib.pyplot as plt
import numpy as np
import serial

# Change this to match your ESP32-S3's COM port
SERIAL_PORT = "COM3"
BAUD_RATE = 2000000
WIDTH = 320
HEIGHT = 240


def read_frame():
    try:
        with serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=5) as ser:
            print("Waiting for frame...")
            while True:
                if ser.read(7) == b"*FRAME*":
                    print("Header found, downloading frame...")

                    raw_data = ser.read(WIDTH * HEIGHT)

                    if len(raw_data) == WIDTH * HEIGHT:
                        print("Frame captured successfully!")
                        img_array = np.frombuffer(raw_data, dtype=np.uint8).reshape(
                            (HEIGHT, WIDTH)
                        )

                        # Display the image
                        plt.imshow(img_array, cmap="gray")
                        plt.title("HM01B0 Test Frame")
                        plt.axis("off")
                        plt.show()
                        break
                    else:
                        print(f"Incomplete frame. Received {len(raw_data)} bytes.")
    except Exception as e:
        print(f"Error: {e}")


if __name__ == "__main__":
    read_frame()
