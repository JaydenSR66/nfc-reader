# Guide Used: https://www.raspberrypi-spy.co.uk/2012/09/getting-your-raspberry-pi-serial-number-using-python/

def get_reader_id():
    try:
        f = open('/proc/cpuinfo','r')
    except OSError:
        raise RuntimeError("Could not read cpuinfo")

    try:
        for line in f:
            if line[0:6] == 'Serial':
                serial = line[10:26]
                return f"reader-{serial}"
    finally:
        # Always run even after the return above, so the file is always closed
        f.close()

    # Only reached if the loop finished without finding a serial line
    raise RuntimeError("Could not retrieve reader id, no serial number found")