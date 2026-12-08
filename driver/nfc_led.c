/*
 ============================================================================
 Name        : nfc_led.c
 Author      : JR
 Version     : 0.1
 Copyright   : See Abertay copyright notice
 Description : Traffic light LED driver for NFC tap reader
 ============================================================================
 Guides Used :
 https://gist.github.com/gnitnaw/b116f358fa688897fe00
 https://kernel.org/doc/html/v5.12/driver-api/gpio/legacy.html
 https://gist.github.com/wendlers/b02c5479c6f647d28a25

 */

#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/gpio.h>
#include <linux/ioctl.h>

#define DEVICE_NAME "nfc_led"
#define CLASS_NAME  "nfc_led_class"

// GPIO pins the lights are connected too
#define LED_RED 17
#define LED_YELLOW 27
#define LED_GREEN 22

// ioctl commands sent from the Python program to pick which LED to show
#define NFC_LED_MAGIC 'n'
#define NFC_LED_OFF _IO(NFC_LED_MAGIC, 0)
#define NFC_LED_RED _IO(NFC_LED_MAGIC, 1)
#define NFC_LED_YELLOW _IO(NFC_LED_MAGIC, 2)
#define NFC_LED_GREEN _IO(NFC_LED_MAGIC, 3)

//visible with modinfo
MODULE_LICENSE("GPL");

MODULE_AUTHOR("Jayden Robertson");

MODULE_DESCRIPTION("Traffic light LED driver for NFC tap reader");

MODULE_VERSION("0.1");

static int Major = 0; // Assigned automatically later by register_chrdev()
static struct class *nfcLedClass = NULL;
static struct device *nfcLedDevice = NULL;

// Grouped all leds into one array so all three pins can be claimed from the kernel together rather than requesting each pin separately
static struct gpio leds[] = {
    {LED_RED, GPIOF_OUT_INIT_LOW, "nfc_led_red"},
    {LED_YELLOW, GPIOF_OUT_INIT_LOW, "nfc_led_yellow"},
    {LED_GREEN, GPIOF_OUT_INIT_LOW, "nfc_led_green"},
};

// St each LED on (1) or off (0)
static void nfc_led_set(int red, int yellow, int green) {
    gpio_set_value(LED_RED, red);
    gpio_set_value(LED_YELLOW, yellow);
    gpio_set_value(LED_GREEN, green);
}

static long nfc_led_ioctl(struct file *file, unsigned int cmd, unsigned long arg) {
    switch (cmd) {
        case NFC_LED_OFF:
            nfc_led_set(0, 0, 0);
            break;
        case NFC_LED_RED:
            nfc_led_set(1, 0, 0);
            break;
        case NFC_LED_YELLOW:
            nfc_led_set(0, 1, 0);
            break;
        case NFC_LED_GREEN:
            nfc_led_set(0, 0, 1);
            break;
        default:
            return -ENOTTY;
    }
    return 0;
}

static struct file_operations nfc_led_fops = {
    .owner = THIS_MODULE,
    .unlocked_ioctl = nfc_led_ioctl, // Run nfc_led_ioctl when the Python program sends an ioctl command
};

static int __init nfc_led_init(void) {
    // Attempt to claim the LED pins from the kernel and set them as outputs
    int ret = gpio_request_array(leds, ARRAY_SIZE(leds));
    if (ret) {
        printk(KERN_ALERT "gpio_request_array failed\n");
        return ret;
    }

    printk(KERN_INFO "nfc_led: Initializing the nfc_led LKM\n");

    // Dynamically allocate a major number for the device
    Major = register_chrdev(0, DEVICE_NAME, &nfc_led_fops);
    if (Major < 0) {
        printk(KERN_ALERT "nfc_led failed to register a major number\n");
        gpio_free_array(leds, ARRAY_SIZE(leds)); // Release the pins claimed earlier
        return Major;
    }
    printk(KERN_INFO "nfc_led: registered correctly with major number %d\n", Major);

    // Register the device class
    nfcLedClass = class_create(THIS_MODULE, CLASS_NAME);
    if (IS_ERR(nfcLedClass)) {
        // Check for error and clean up if there is
        unregister_chrdev(Major, DEVICE_NAME);
        printk(KERN_ALERT "Failed to register device class\n");
        gpio_free_array(leds, ARRAY_SIZE(leds)); // Release the pins claimed earlier
        return PTR_ERR(nfcLedClass); // Correct way to return an error on a pointer
    }
    printk(KERN_INFO "nfc_led: device class registered correctly\n");

    // Register the device driver
    nfcLedDevice = device_create(nfcLedClass, NULL, MKDEV(Major, 0), NULL, DEVICE_NAME);
    if (IS_ERR(nfcLedDevice)) {
        class_destroy(nfcLedClass);
        unregister_chrdev(Major, DEVICE_NAME);
        printk(KERN_ALERT "Failed to create the device\n");
        gpio_free_array(leds, ARRAY_SIZE(leds)); // Release the pins claimed earlier
        return PTR_ERR(nfcLedDevice);
    }
    printk(KERN_INFO "nfc_led: device class created correctly\n"); // Device was initialized

    return 0;
}

static void __exit nfc_led_exit(void) {
    int i;
    device_destroy(nfcLedClass, MKDEV(Major, 0)); // remove the device
    class_unregister(nfcLedClass); // unregister the device class
    class_destroy(nfcLedClass); // remove the device class
    unregister_chrdev(Major, DEVICE_NAME); // unregister the major number

    // Loop through each LED in the array
    for (i = 0; i < ARRAY_SIZE(leds); i++) {
        gpio_set_value(leds[i].gpio, 0); // Turn the LED off so none are left on
    }

    gpio_free_array(leds, ARRAY_SIZE(leds)); // Release all three GPIO pins
    printk(KERN_INFO "nfc_led: Module removed\n");
}

module_init(nfc_led_init);

module_exit(nfc_led_exit);
