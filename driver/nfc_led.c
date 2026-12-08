/*
 ============================================================================
 Name        : lkmdata.c
 Author      : AR
 Version     : 0.2
 Copyright   : See Abertay copyright notice
 Description : LKM with read and write functions - lab03
 ============================================================================
 */

#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>

#define  DEVICE_NAME "nfc_led"
#define  CLASS_NAME  "nfc_led_class"

//visible with modinfo
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jayden Robertson");
MODULE_DESCRIPTION("Traffic light LED driver for NFC tap reader");
MODULE_VERSION("0.1");

static int Major = 0; // Assigned automatically later by register_chrdev()
static struct class*  nfcLedClass  = NULL;
static struct device* nfcLedDevice = NULL;

static struct file_operations nfc_led_fops = {
    .owner = THIS_MODULE,
};

static int __init nfc_led_init(void){
	 printk(KERN_INFO "chardev: Initializing the chardev LKM\n");

		   // Dynamically allocate a major number for the device
		   Major = register_chrdev(0, DEVICE_NAME, &nfc_led_fops);
		      if (Major<0){
		         printk(KERN_ALERT "chardev failed to register a major number\n");
		         return Major;
		      }
		   printk(KERN_INFO "chardev: registered correctly with major number %d\n", Major);

		   // Register the device class
		   nfcLedClass = class_create(THIS_MODULE, CLASS_NAME);
		   if (IS_ERR(nfcLedClass)){                // Check for error and clean up if there is
		      unregister_chrdev(Major, DEVICE_NAME);
		      printk(KERN_ALERT "Failed to register device class\n");
		      return PTR_ERR(nfcLedClass);          // Correct way to return an error on a pointer
		   }
		   printk(KERN_INFO "chardev: device class registered correctly\n");

		   // Register the device driver
		   nfcLedDevice = device_create(nfcLedClass, NULL, MKDEV(Major, 0), NULL, DEVICE_NAME);
		   if (IS_ERR(nfcLedDevice)){
		      class_destroy(nfcLedClass);
		      unregister_chrdev(Major, DEVICE_NAME);
		      printk(KERN_ALERT "Failed to create the device\n");
		      return PTR_ERR(nfcLedDevice);
		   }
		   printk(KERN_INFO "chardev: device class created correctly\n"); // Made it! device was initialized

   return 0;
}

static void __exit nfc_led_exit(void){
	   device_destroy(nfcLedClass, MKDEV(Major, 0)); // remove the device
	   class_unregister(nfcLedClass);  // unregister the device class
	   class_destroy(nfcLedClass);     // remove the device class
	   unregister_chrdev(Major, DEVICE_NAME);   // unregister the major number
	   printk(KERN_INFO "CMP408: Module removed\n");
}

module_init(nfc_led_init);
module_exit(nfc_led_exit);