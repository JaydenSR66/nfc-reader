import time
from nfc_reader import NFCReader
from config import TAP_COOLDOWN_SECONDS
from device import get_reader_id
from tap_message import build_tap_message
from uploader import TapUploader

# Get the Raspberry Pi serial number for the unique reader id
reader_id = get_reader_id()
uploader = TapUploader(reader_id)
reader = NFCReader()

# Store the last accepted UID and its timestamp
last_uid = None
last_tap_time = 0
nfc_tag_present = False # Check whether an NFC tag is currently being held on the reader

while True:
    uid = reader.read_uid()

    if uid is None:
        # No NFC tag is detected
        nfc_tag_present = False

    elif not nfc_tag_present:
        # Get the current time, using monotonic as time can jump suddenly when it syncs after booting
        current_time = time.monotonic()

        if uid == last_uid and (current_time - last_tap_time) < TAP_COOLDOWN_SECONDS:
            print("Tap ignored: cooldown active")

        else:
            # Build the tap message and print it
            tap_message = build_tap_message(reader_id, uid)
            print(f"Tap detected: {tap_message}")

            uploader.send_tap(tap_message)

            last_uid = uid
            last_tap_time = current_time

        # Mark the NFC tag is as currently present, even if its tap was rejected by cooldown
        nfc_tag_present = True