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

static int Major = 400;
#define  DEVICE_NAME "dlkmdata"

static struct class*  chardevClass  = NULL;
static struct device* chardevDevice = NULL;
#define  CLASS_NAME  "clkmdata"


typedef struct lkm_data {
	unsigned char data[256];
	unsigned long len;
	char type;
} LKM_DATA;
LKM_DATA lkm_data;

//visible with modinfo
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Dr AR");
MODULE_DESCRIPTION("Abertay CMP408 - lkmdata example");
MODULE_VERSION("0.2");


static ssize_t lkmdata_read(struct file *file,
            char *buffer, size_t length, loff_t * offset){
    pr_info("%s %u\n", __func__, length);
    strcpy(lkm_data.data, "This is from LKM");
    	lkm_data.len = 32;
    	lkm_data.type = 'w';
    	copy_to_user(buffer, &lkm_data, sizeof(lkm_data));
    return 0;
}
static ssize_t lkmdata_write(struct file *file,
             const char *buffer, size_t length, loff_t * offset){
    pr_info("%s %u\n", __func__, length);

    /* For simple char array*/
    //char msg[100];
    //copy_from_user(&msg, buffer, length);

    copy_from_user(&lkm_data, buffer, length);

    printk(KERN_INFO "Data from User: %s\n", lkm_data.data);
    return length;
}

struct file_operations lkmdata_fops = {
    .owner = THIS_MODULE,
    .read = lkmdata_read,
    .write = lkmdata_write,
};

static int __init lkmdata_init(void){
	 printk(KERN_INFO "chardev: Initializing the chardev LKM\n");

		   // Dynamically allocate a major number for the device
		   Major = register_chrdev(0, DEVICE_NAME, &lkmdata_fops);
		      if (Major<0){
		         printk(KERN_ALERT "chardev failed to register a major number\n");
		         return Major;
		      }
		   printk(KERN_INFO "chardev: registered correctly with major number %d\n", Major);

		   // Register the device class
		   chardevClass = class_create(THIS_MODULE, CLASS_NAME);
		   if (IS_ERR(chardevClass)){                // Check for error and clean up if there is
		      unregister_chrdev(Major, DEVICE_NAME);
		      printk(KERN_ALERT "Failed to register device class\n");
		      return PTR_ERR(chardevClass);          // Correct way to return an error on a pointer
		   }
		   printk(KERN_INFO "chardev: device class registered correctly\n");

		   // Register the device driver
		   chardevDevice = device_create(chardevClass, NULL, MKDEV(Major, 0), NULL, DEVICE_NAME);
		   if (IS_ERR(chardevDevice)){
		      class_destroy(chardevClass);
		      unregister_chrdev(Major, DEVICE_NAME);
		      printk(KERN_ALERT "Failed to create the device\n");
		      return PTR_ERR(chardevDevice);
		   }
		   printk(KERN_INFO "chardev: device class created correctly\n"); // Made it! device was initialized

   return 0;
}

static void __exit lkmdata_exit(void){
	   device_destroy(chardevClass, MKDEV(Major, 0)); // remove the device
	   class_unregister(chardevClass);  // unregister the device class
	   class_destroy(chardevClass);     // remove the device class
	   unregister_chrdev(Major, DEVICE_NAME);   // unregister the major number
	   printk(KERN_INFO "CMP408: Module removed\n");
}

module_init(lkmdata_init);
module_exit(lkmdata_exit);

/*
::How to create new LKM and compile for RPi.::
1 - Create new C Make project
2 - Add source and Make files to project
3 - Add custom make command
4 - Build
make KERNEL=/home/cmp408/rpisrc/linux CROSS=/home/cmp408/tools/arm-bcm2708/arm-linux-gnueabihf/bin/arm-linux-gnueabihf-
*/