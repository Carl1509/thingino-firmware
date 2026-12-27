/*
 * aic_gate_keepalive - feed the AIC8800 cmd6 power-gate check-in.
 *
 * On Vstarcam-family T23 cameras (BW4/CB54) the AIC8800 power gate
 * cuts SoC power ~80 s after the last cmd6 check-in frame. Stock
 * vp_project sends them continuously; Thingino never does, hence
 * the ~82 s POR-anchored reset. This daemon replicates the exact
 * stock send path (RE'd from vp_project + aic8800_netdrv.ko):
 *
 *   socket(AF_INET, SOCK_DGRAM, 0)
 *   ioctl(fd, 0x89f2, &ifreq)   ifr_name="vnet0"
 *   ifreq.ifr_data -> struct { void *ptr; u32 len; u32 cap; }
 *   *ptr -> { u16 cmd=6; u16 len=1; u8 payload={0x00}; }
 *
 * Driver: rwnx_do_ioctl -> mcu_cust_msg copies the 12-byte header,
 * then len bytes from *ptr, then handle_custom_msg().
 *
 * Usage: aic_gate_keepalive [interval_ms]   (default 10000)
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
#define AIC_FRAME_CAP 1536

struct aic_hdr {
	void *ptr;
	unsigned int len;
	unsigned int cap;
};

struct aic_frame {
	unsigned short cmd;
	unsigned short len;
	unsigned char payload[1];
};

static int send_cmd6(int fd, struct ifreq *ifr, void *buf,
		     struct aic_hdr *hdr)
{
	struct aic_frame *f = buf;

	memset(buf, 0, AIC_FRAME_CAP);
	f->cmd = 6;
	f->len = 1;
	f->payload[0] = 0x00;

	hdr->ptr = buf;
	hdr->len = sizeof(*f);
	hdr->cap = AIC_FRAME_CAP;
	ifr->ifr_data = (void *)hdr;

	return ioctl(fd, AIC_IOCTL_CMD, ifr);
}

int main(int argc, char **argv)
{
	int interval_ms = 10000;
	int fd, n = 0, fails = 0;
	struct ifreq ifr;
	static unsigned char buf[AIC_FRAME_CAP];
	static struct aic_hdr hdr;

	if (argc > 1)
		interval_ms = atoi(argv[1]);
	if (interval_ms <= 0)
		interval_ms = 10000;

	for (;;) {
		fd = socket(AF_INET, SOCK_DGRAM, 0);
		if (fd < 0) {
			perror("socket");
			usleep(1000000);
			continue;
		}
		memset(&ifr, 0, sizeof(ifr));
		strncpy(ifr.ifr_name, "vnet0", IFNAMSIZ - 1);

		for (;;) {
			if (send_cmd6(fd, &ifr, buf, &hdr) < 0) {
				if (++fails <= 3 || fails % 20 == 0)
					fprintf(stderr,
						"aic_gate: ioctl failed (%d): %s\n",
						fails, strerror(errno));
				break;	/* reopen socket, re-setup */
			}
			fails = 0;
			if (++n % 40 == 0)
				fprintf(stderr, "aic_gate: %d frames sent\n", n);
			usleep(interval_ms * 1000);
		}
		close(fd);
		usleep(1000000);
	}
	return 0;
}
