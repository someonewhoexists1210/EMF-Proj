import asyncio
import os
import websockets
import pandas
import sys
import time

timeout = 10

folder = "C:/Users/darsh/OneDrive/Desktop/Coding/EMF/EMF-Proj/data/raw/"
cols = ["time_epoch", "adc_value", "adc_channel"]
df = pandas.DataFrame(columns=cols)


async def handle_client():
    url = "ws://localhost:8000/ws"

    async with websockets.connect(url) as ws:
        start = asyncio.get_event_loop().time()
        while asyncio.get_event_loop().time() - start < timeout:
            try:
                message = await asyncio.wait_for(ws.recv(), timeout)
                

                print(f"Received value: {message}")
            except TimeoutError:
                print(f"No message received in the last {timeout} seconds")

            await asyncio.sleep(1)
        df.to_csv(output, index=False)


if __name__ == "__main__":
    if len(sys.argv) == 0:
        print("Usage: python main.py <file_name> [timeout]")
        sys.exit(1)
    file_name = sys.argv[1]
    output = folder + file_name
    if os.path.exists(output) and not pandas.read_csv(output).empty:
        df = pandas.read_csv(output)

    if len(sys.argv) > 2:
        timeout = int(sys.argv[2])

    asyncio.run(handle_client())