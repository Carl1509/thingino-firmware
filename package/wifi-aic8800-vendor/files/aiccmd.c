/*
 * aiccmd - send a binary command to the AIC8800 vendor FullMAC driver.
 *
 * The vendor driver implements a private ioctl (SIOCDEVPRIVATE + 2) on
 * vnet0.  The command buffer is 100 bytes; the driver writes its reply
 * back into the same buffer at offset 4.
 *
 * Usage: aiccmd <cmd> [args]
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <net/if.h>

#define AIC_IOCTL_CMD 0x89f2	/* SIOCDEVPRIVATE + 2 */
#define AIC_IFNAME "vnet0"
#define AIC_CMD_LEN 100
#define AIC_REPLY_CAP 1536

struct aic_hdr {
	void *ptr;
	unsigned int len;
	unsigned int cap;
};

static void usage(void)
{
	fprintf(stderr,
		"usage: aiccmd <cmd> [args]\n"
		" 0          get mac\n"
		" 1          get ip\n"
		" 6          hw status\n"
		" 8 <ssid> <pw> <2.4G|5G>   start AP\n"
		" 9          stop AP\n"
		" 10         start STA\n"
		" 11         stop STA\n"
		" 12         scan\n"
		" 14 <ssid> <pw>            connect STA\n"
		" 15         disconnect\n"
		" 16         get wifi status\n");
}

int main(int argc, char **argv)
{
	struct {
		unsigned short cmd;
		unsigned char data[AIC_CMD_LEN - sizeof(unsigned short)];
	} buf;
	struct aic_hdr hdr;
	struct ifreq ifr;
	int fd, cmd;

	if (argc < 2) {
		usage();
		return 1;
	}

	cmd = atoi(argv[1]);
	memset(&buf, 0, sizeof(buf));
	buf.cmd = cmd;

	/* Commands that carry SSID and passphrase. */
	if (cmd == 8 || cmd == 14) {
		if (argc < 4) {
			fprintf(stderr, "need ssid pw\n");
			return 1;
		}
		strncpy((char *)&buf.data[2], argv[2], 31);
		strncpy((char *)&buf.data[34], argv[3], 63);
	}

	fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0) {
		perror("socket");
		return 1;
	}

	memset(&ifr, 0, sizeof(ifr));
	strncpy(ifr.ifr_name, AIC_IFNAME, IFNAMSIZ - 1);
	if (ioctl(fd, SIOCGIFFLAGS, &ifr) < 0) {
		perror("SIOCGIFFLAGS");
		close(fd);
		return 1;
	}
	if (!(ifr.ifr_flags & IFF_UP)) {
		fprintf(stderr, "%s is not up! run: ip link set %s up\n",
			AIC_IFNAME, AIC_IFNAME);
		close(fd);
		return 1;
	}

	hdr.ptr = &buf;
	hdr.len = sizeof(buf);
	hdr.cap = AIC_REPLY_CAP;
	ifr.ifr_data = (void *)&hdr;
	if (ioctl(fd, AIC_IOCTL_CMD, &ifr) < 0) {
		perror("SIOCDEVPRIVATE+2");
		close(fd);
		return 1;
	}

	printf("resp: %.200s\n", (char *)&buf.data[2]);
	close(fd);
	return 0;
}
