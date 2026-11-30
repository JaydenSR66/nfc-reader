import time
from nfc_reader import NFCReader

reader = NFCReader()

while True:
    uid = reader.read_uid()

    if uid is not None:
        print(f"Tag detected: {uid}")