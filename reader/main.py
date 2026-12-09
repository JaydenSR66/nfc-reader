# Guide Used: https://realpython.com/python-enumerate/

import time
from nfc_reader import NFCReader
from config import TAP_COOLDOWN_SECONDS, LED_RESULT_SECONDS, LED_MIN_FLASH_SECONDS
from device import get_reader_id
from tap_message import build_tap_message
from uploader import TapUploader
from feedback import NfcLedFeedback
from local_taps import save_tap, load_taps, replace_taps, has_saved_taps

# Set up the LEDs first so the lights display even if AWS fails later as taps can be saved locally
leds = NfcLedFeedback()

# Get the Raspberry Pi serial number for the unique reader id
reader_id = get_reader_id()
reader = NFCReader()
uploader = TapUploader(reader_id) # Connects to AWS in the background so won't crash if no internet connection

leds.yellow() # Idle ready for tap

# Store the last accepted UID and its timestamp
last_uid = None
last_tap_time = 0
nfc_tag_present = False # Check whether an NFC tag is currently being held on the reader

def wait_for_min_flash(flash_started):
    # Keep flashing until the minimum time has passed
    elapsed = time.monotonic() - flash_started
    if elapsed < LED_MIN_FLASH_SECONDS:
        time.sleep(LED_MIN_FLASH_SECONDS - elapsed)


def upload_saved_taps():
    taps = load_taps()
    print(f"Uploading {len(taps)} saved taps")
    leds.flash_yellow()
    flash_started = time.monotonic()

    for i, tap in enumerate(taps):
        try:
            uploader.send_tap(tap)
        except RuntimeError:
            # Connection lost again, keep this tap and any tap after it for next time
            replace_taps(taps[i:])
            print("Failed: To send tap to AWS, saving tap locally")
            wait_for_min_flash(flash_started)
            leds.yellow()
            return

    replace_taps([])  # All taps sent to AWS successfully so delete the file
    print("All saved taps uploaded")
    wait_for_min_flash(flash_started)
    leds.yellow()  # Back to idle

while True:
    uid = reader.read_uid()

    if uid is None:
        # No NFC tag is detected
        nfc_tag_present = False

        # While idle upload any taps saved while offline once AWS connection is back online
        if uploader.is_connected() and has_saved_taps():
            upload_saved_taps()

    elif not nfc_tag_present:
        # Get the current time, using monotonic as time can jump suddenly when it syncs after booting
        current_time = time.monotonic()

        if uid == last_uid and (current_time - last_tap_time) < TAP_COOLDOWN_SECONDS:
            print("Tap ignored: cooldown active")
            leds.red() # Show red for error
            time.sleep(LED_RESULT_SECONDS)
            leds.yellow() # Show yellow for idle

        else:
            # Build the tap message and print it
            tap_message = build_tap_message(reader_id, uid)
            print(f"Tap detected: {tap_message}")

            if uploader.is_connected():
                leds.flash_yellow()  # AWS is online, flash yellow while the tap message is being sent
                flash_started = time.monotonic()

                try:
                    uploader.send_tap(tap_message)
                    sent = True
                except RuntimeError:
                        sent = False
                        print("Failed: To send tap to AWS, saving tap locally")

                        try:
                            save_tap(tap_message)
                        except OSError:
                            print("Failed: Could not save tap locally")

                # Keep flashing until the minimum time has passed
                wait_for_min_flash(flash_started)

            else:
                try:
                    save_tap(tap_message)
                    print("Offline: Tap saved locally")
                    sent = True
                except OSError:
                    print("Failed: Could not save tap locally")
                    sent = False


            if sent:
                leds.green() # Display green for AWS successful confirmation or saved locally
            else:
                leds.red() # Display red for error sending the tap

            time.sleep(LED_RESULT_SECONDS)
            leds.yellow() # Back to idle

            last_uid = uid
            last_tap_time = current_time

        # Mark the NFC tag as currently present, even if its tap was rejected by cooldown
        nfc_tag_present = True