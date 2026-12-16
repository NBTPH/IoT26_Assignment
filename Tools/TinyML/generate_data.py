import math
import random
import time
from pathlib import Path


SAMPLE_NUM = 10000


def main():
    gen = random.Random(time.time_ns())
    num_abnormal = 0

    dataset_dir = Path("dataset")
    dataset_dir.mkdir(exist_ok=True)
    dataset_number = 1
    while (dataset_dir / f"dataset_{dataset_number}.csv").exists():
        dataset_number += 1

    with (dataset_dir / f"dataset_{dataset_number}.csv").open("w") as file:
        for i in range(SAMPLE_NUM):
            temp_sample = gen.gauss(27.5, 8.5)
            humi_sample = gen.gauss(75.0, 10.5)

            # Match C++ round(): halfway values round away from zero.
            temp = math.floor(temp_sample + 0.5) if temp_sample >= 0 else math.ceil(temp_sample - 0.5)
            humi = math.floor(humi_sample + 0.5) if humi_sample >= 0 else math.ceil(humi_sample - 0.5)

            # Clamp generated values to the sensor ranges.
            if temp < -40:
                temp = -40
            if temp > 80:
                temp = 80
            if humi < 0:
                humi = 0
            if humi > 100:
                humi = 100

            abnormal = 0
            if temp < 21 or temp > 34 or humi < 60 or humi > 85:
                abnormal = 1
                num_abnormal += 1

            file.write(f"{temp},{humi},{abnormal}")
            if i < SAMPLE_NUM - 1:
                file.write("\n")

        abnormal_proportion = num_abnormal / SAMPLE_NUM
        print(f"Abnormal proportion {abnormal_proportion:.2f}")


if __name__ == "__main__":
    main()
