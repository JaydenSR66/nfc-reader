# Guide Used: https://docs.python.org/3.7/library/fcntl.html

import fcntl
import time
from config import LED_DEVICE

# ioctl command numbers,
NFC_LED_OFF = 0x6E00
NFC_LED_GREEN = 0x6E03
NFC_LED_YELLOW = 0x6E02
NFC_LED_RED = 0x6E01
NFC_LED_FLASH_YELLOW = 0x6E04

class NfcLedFeedback:
    def __init__(self):
        self.device = open(LED_DEVICE, "wb", buffering=0)

    def _send(self, command):
        # Send ioctl command to the driver
        fcntl.ioctl(self.device, command)

    def off(self):
        self._send(NFC_LED_OFF)

    def green(self):
        self._send(NFC_LED_GREEN)

    def yellow(self):
        self._send(NFC_LED_YELLOW)

    def red(self):
        self._send(NFC_LED_RED)

    def flash_yellow(self):
        self._send(NFC_LED_FLASH_YELLOW)