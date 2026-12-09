# Guide Used: https://jsonl.rest/tutorial/

import json
import os
from config import OFFLINE_TAPS_PATH

# Add one tap to the end of the file
def save_tap(tap_message):
    with open(OFFLINE_TAPS_PATH, "a") as f:
        f.write(json.dumps(tap_message) + "\n")

# Return every saved tap or an empty list if there is none
def load_taps():
    if not os.path.exists(OFFLINE_TAPS_PATH):
        return []

    with open(OFFLINE_TAPS_PATH, "r") as f:
        return [json.loads(line) for line in f if line.strip()]

# Replace the saved taps with this list, deletes the file if its empty
def replace_taps(taps):
    if not taps:
        if os.path.exists(OFFLINE_TAPS_PATH):
            os.remove(OFFLINE_TAPS_PATH)
        return

    with open(OFFLINE_TAPS_PATH, "r") as f:
        for tap in taps:
            f.write(json.dumps(tap) + "\n")

# Returns true if there are any taps waiting to be sent to AWS
def has_saved_taps():
    return os.path.exists(OFFLINE_TAPS_PATH)