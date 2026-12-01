from datetime import datetime, timezone

def build_tap_message(reader_id, uid):
    # Get the time the nfc tag was tapped against the reader
    tapped_at = datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")

    # Build the tap message
    tap_message = {
        "readerId": reader_id,
        "tagUid": uid,
        "tappedAt": tapped_at,
    }

    return tap_message