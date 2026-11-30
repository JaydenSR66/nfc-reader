import board
import busio
from adafruit_pn532.i2c import PN532_I2C

class NFCReader:
    def __init__(self):
        # Create the I2C connection
        i2c = busio.I2C(board.SCL, board.SDA)

        self.pn532 = PN532_I2C(i2c)

        self.pn532.SAM_configuration()

        print("PN532 initialised successfully")
        print("Waiting for NFC tag:")

    def read_uid(self):
        # Check for an NFC tag, waiting up to 0.5 seconds before returning None if no tag is detected
        uid = self.pn532.read_passive_target(timeout=0.5)

        if uid is None:
            return None

        # Convert the UID which is currently in bytes into a hexadecimal string
        uid_string =  uid.hex()

        return uid_string