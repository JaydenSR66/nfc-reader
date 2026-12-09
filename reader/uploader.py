# Guides used:
# https://aws.amazon.com/blogs/iot/use-aws-iot-core-mqtt-broker-with-standard-mqtt-libraries
# https://repost.aws/knowledge-center/iot-core-publish-mqtt-messages-python
# https://eclipse.dev/paho/files/paho.mqtt.python/html/migrations.html

import json
import paho.mqtt.client as mqtt
from config import (AWS_ENDPOINT, AWS_TOPIC, AWS_PORT, CERT_PATH, KEY_PATH, ROOT_CA_PATH)

class TapUploader:
    def __init__(self, reader_id):
        # Each reader can publish to its own topic
        self.topic = f"{AWS_TOPIC}/{reader_id}"

        # Creat the MQTT client, client ID must match the Thing name in AWS IoT policy
        self.client = mqtt.Client(
            mqtt.CallbackAPIVersion.VERSION2,
            client_id=reader_id
        )

        # Register the connection callback
        self.client.on_connect = self.on_connect

        # Configure the TLS certificates
        self.client.tls_set(
            ca_certs=ROOT_CA_PATH,
            certfile=CERT_PATH,
            keyfile=KEY_PATH,
        )

        # Connect to the AWS IoT endpoint on a secure MQTT port
        self.client.connect_async(AWS_ENDPOINT, AWS_PORT)

        # Start the background network loop so the main loop can keep reading NFC taps
        self.client.loop_start()

    def on_connect(self, client, userdata, flags, reason_code, properties):
        if reason_code.is_failure:
            print(f"MQTT Error: {reason_code}")
        else:
            print("Connected to AWS successfully")

    def send_tap(self, tap_message):
        # Convert the tap dictionary into JSON format
        payload = json.dumps(tap_message)

        # Publish the message using QoS 1 AWS must acknowlege the request, so no messages are silently lost
        result = self.client.publish(self.topic, payload, qos=1,)

        # Check that the message was queued to be sent
        if result.rc != mqtt.MQTT_ERR_SUCCESS:
            raise RuntimeError("Failed to publish tap message")

        # Wait 5 seconds for AWS to confirm it received the tap
        result.wait_for_publish(timeout=5)

        if not result.is_published:
            raise RuntimeError("AWS did not receive tap message")

        print("Published tap message successfully")

    # Return true if the Pi is currently connected to AWS IoT Core
    def is_connected(self):
        return self.client.is_connected()