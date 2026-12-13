# NFC Tap Reader
NFC tap logger built on a Raspberry Pi Zero W. When an NFC tag is tapped on the reader, 
the tap is sent to AWS IoT Core over MQTT and stored in DynamoDB. A custom Linux kernel module
controls a traffic light LED module to show the result of each tap. If the reader is offline,
taps are saved on the Pi and uploaded once the connection returns.

### Light 
| Light | Meaning |
|---|---|
| Yellow (solid) | Idle, ready for a tap |
| Yellow flashing, then green | Tap sent to AWS |
| Green straight away (no flash) | Offline tap saved on the Pi |
| Yellow flashing (no tap) | Back online uploading saved taps |
| Red | Tap ignored (cooldown) or something went wrong |

### Wiring
**PN532 NFC module**

| PN532 | Pi pin |
|---|---|
| VCC | 1 |
| SDA | 3 |
| SCL | 5 |
| GND | 6 |

**Traffic light LED module**

| Traffic light | Pi pin |
|---|---|
| GND | 9 |
| R | 11 (GPIO 17) |
| Y | 13 (GPIO 27) |
| G | 15 (GPIO 22) |

<img src="https://github.com/user-attachments/assets/62f82c02-94b6-49e3-8a4a-c0fae573b0b5" alt="Wiring of the Raspberry Pi Zero W, PN532 NFC module and Traffic Light LED module" width="600">

## Setup

### 1: Enable I2C
Enable I2C with `sudo raspi-config` (Interface Options → I2C), check the PN532 (NFC Reader) is found at
address `24`:
```
i2cdetect -y 1
```

### 2: Install the Python dependencies
```
cd reader
bash setup.sh
```

### 3: Build and install the LED driver
```
cd driver
make
sudo mkdir -p /lib/modules/$(uname -r)/extra
sudo cp nfc_led.ko /lib/modules/$(uname -r)/extra/
sudo depmod
echo nfc_led | sudo tee /etc/modules-load.d/nfc_led.conf
```

### 4: Restrict access to the LED driver
Only members of the `nfcreader` group can use `/dev/nfc_led`, so the Python reader app does not need root:
```
sudo groupadd nfcreader
sudo usermod -aG nfcreader pi
sudo cp driver/99-nfc-led.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
sudo modprobe nfc_led
```
Restart the Raspberry Pi so the group change takes effect.

### 5: Set up AWS IoT Core
1. Create a Thing named after the reader ID: `reader-` followed by the Pi's serial number, which you can find with `grep Serial /proc/cpuinfo`.
2. Auto-generate a certificate and download the device certificate, private key and Amazon Root CA 1 into `certs/` as `device.pem.crt`, `private.pem.key` and `AmazonRootCA1.pem`.
3. Attach a least-privilege policy that only lets each reader connect as itself and publish to its own topic.
4. Create a DynamoDB table `nfc-taps` with partition key `readerId` and sort key `tappedAt`.
5. Create an IoT rule with `SELECT * FROM 'nfc-taps/#'` and a DynamoDBv2 action writing to `nfc-taps`.
6. Put your IoT endpoint in `reader/config.py` as `AWS_ENDPOINT`.

<img src="https://github.com/user-attachments/assets/77680ade-1733-45da-8fb0-36c300e858c2" alt="Flow of tap data from the reader to DynamoDB" width="600">

Restrict the private key so only the reader's user can read it:
```
chmod 600 certs/private.pem.key
```

### 6: Run the reader at startup
```
sudo cp reader/nfc-reader.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now nfc-reader
```
The yellow LED on the traffic light should now be on, showing that the reader is idle and 
ready for an NFC tap.
